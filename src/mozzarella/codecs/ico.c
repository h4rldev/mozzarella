/***********************************/

#include <htils/arena.h>
#include <htils/basictypes.h>
#include <htils/string.h>

#include <mozzarella/codecs/ico.h>
#include <mozzarella/codecs/wuffs.h>
#include <mozzarella/error.h>
#include <mozzarella/ico.h>
#include <mozzarella/limits.h>
#include <mozzarella/types.h>

/***********************************/

typedef struct ico_entry {
  u32 width;
  u32 height;
  u32 offset;
  u32 size;
} ico_entry_t;

//
//
//

typedef enum ico_select_mode {
  ICO_SELECT_LARGEST = 0,
  ICO_SELECT_INDEX,
  ICO_SELECT_SIZE,
} ico_select_mode_t;

//
//
//

typedef struct ico_select {
  ico_select_mode_t mode;
  u32 index;
  u32 width;
  u32 height;
} ico_select_t;

//
//
//

/**
 * @brief Read a little-endian 16-bit integer.
 *
 * @param bytes The two input bytes.
 *
 * @return The decoded value.
 */
static u16 ico_rd16(const u8 *bytes) {
  return (u16)bytes[0] | (u16)((u16)bytes[1] << 8);
}

//
//
//

/**
 * @brief Read a little-endian 32-bit integer.
 *
 * @param bytes The four input bytes.
 *
 * @return The decoded value.
 */
static u32 ico_rd32(const u8 *bytes) {
  return (u32)bytes[0] | ((u32)bytes[1] << 8) | ((u32)bytes[2] << 16) |
         ((u32)bytes[3] << 24);
}

//
//
//

/**
 * @brief Check for the PNG signature.
 *
 * @param bytes The candidate payload bytes.
 * @param size The payload size in bytes.
 *
 * @return True when @p bytes starts with the PNG signature.
 */
static b32 ico_png_magic(const u8 *bytes, u32 size) {
  return size >= 8u && bytes[0] == 0x89 && bytes[1] == 0x50 &&
         bytes[2] == 0x4e && bytes[3] == 0x47 && bytes[4] == 0x0d &&
         bytes[5] == 0x0a && bytes[6] == 0x1a && bytes[7] == 0x0a;
}

//
//
//

/**
 * @brief Validate an ICO or CUR directory and optionally list or select
 * entries.
 *
 * @details Validates every directory entry and payload range before selection.
 * Largest mode keeps the earliest entry on ties, and @p list may be null.
 *
 * @param bytes The encoded ICO or CUR bytes.
 * @param size The size of @p bytes in bytes.
 * @param select Optional selection criteria, or null.
 * @param selected Optional selected entry, or null when @p select is null.
 * @param list Optional output array, or null.
 * @param capacity Capacity of @p list in entries.
 * @param out_count Optional output directory entry count.
 * @param err Optional error string, or null.
 *
 * @return True on success, false on invalid directory or selection failure.
 */
static b32 ico_scan(const u8 *bytes, u64 size, const ico_select_t *select,
                    ico_entry_t *selected, mozzarella_ico_entry_t *list,
                    u32 capacity, u32 *out_count, string *err) {
  if (size < 6) {
    mozzarella_error_set(err, "truncated ICO header");
    return false;
  }

  u16 reserved = ico_rd16(bytes);
  u16 type = ico_rd16(bytes + 2);
  u32 count = ico_rd16(bytes + 4);

  if (reserved != 0 || (type != 1 && type != 2) || count == 0) {
    mozzarella_error_set(err, "invalid ICO header");
    return false;
  }

  u64 dir_size = 6u + (u64)count * 16u;
  if (dir_size > size) {
    mozzarella_error_set(err, "truncated ICO directory");
    return false;
  }

  if (list && capacity < count) {
    mozzarella_error_set(err, "ICO entry buffer is too small");
    return false;
  }

  b32 have = false;
  u64 best_area = 0;

  for (u32 i = 0; i < count; i++) {
    const u8 *entry = bytes + 6u + (u64)i * 16u;
    u32 width = entry[0] ? (u32)entry[0] : 256u;
    u32 height = entry[1] ? (u32)entry[1] : 256u;
    u32 entry_size = ico_rd32(entry + 8);
    u32 offset = ico_rd32(entry + 12);

    if (entry_size == 0 || (u64)offset < dir_size || (u64)offset > size ||
        (u64)entry_size > size - (u64)offset) {
      mozzarella_error_set(err, "invalid ICO directory entry");
      return false;
    }

    if (list)
      list[i] = (mozzarella_ico_entry_t){
          .width = width,
          .height = height,
          .format = ico_png_magic(bytes + offset, entry_size)
                        ? MOZZARELLA_ICO_FORMAT_PNG
                        : MOZZARELLA_ICO_FORMAT_BMP,
      };

    if (select) {
      u64 area = (u64)width * (u64)height;
      b32 take = false;
      if (select->mode == ICO_SELECT_LARGEST)
        take = !have || area > best_area;
      else if (select->mode == ICO_SELECT_INDEX)
        take = !have && i == select->index;
      else if (select->mode == ICO_SELECT_SIZE)
        take = !have && width == select->width && height == select->height;

      if (take) {
        have = true;
        best_area = area;
        selected->width = width;
        selected->height = height;
        selected->offset = offset;
        selected->size = entry_size;
      }
    }
  }

  if (select && !have) {
    if (select->mode == ICO_SELECT_INDEX)
      mozzarella_error_set(err, "ICO entry index is out of range");
    else if (select->mode == ICO_SELECT_SIZE)
      mozzarella_error_set(err, "ICO entry size was not found");
    else
      mozzarella_error_set(err, "empty ICO directory");

    return false;
  }

  if (out_count)
    *out_count = count;

  return true;
}

//
//
//

/**
 * @brief Select the largest entry from an ICO or CUR directory.
 *
 * @details Largest mode keeps the earliest entry on ties.
 *
 * @param bytes The encoded ICO or CUR bytes.
 * @param size The size of @p bytes in bytes.
 * @param out Receives the selected entry.
 * @param err Optional error string, or null.
 *
 * @return True on success, false on invalid directory.
 */
static b32 ico_parse(const u8 *bytes, u64 size, ico_entry_t *out, string *err) {
  const ico_select_t select = {.mode = ICO_SELECT_LARGEST};
  return ico_scan(bytes, size, &select, out, null, 0, null, err);
}

//
//
//

/**
 * @brief Decode a PNG-compressed ICO entry and verify its dimensions.
 *
 * @details Rejects entries whose decoded dimensions differ from the directory
 * dimensions and zeroes @p out.
 *
 * @param arena The arena that owns the returned pixels.
 * @param entry The selected directory entry.
 * @param bytes The entry payload bytes.
 * @param out Receives the decoded image.
 * @param err Optional error string, or null.
 *
 * @return True on success, false on decode failure or dimension mismatch.
 */
static b32 ico_png_decode(arena_t *arena, const ico_entry_t *entry,
                          const u8 *bytes, mozzarella_image_t *out,
                          string *err) {
  if (!mozzarella_codec_png_decode(arena, bytes, entry->size, out, err))
    return false;

  if (out->width != entry->width || out->height != entry->height) {
    mozzarella_error_set(err, "ICO entry dimensions do not match");
    *out = (mozzarella_image_t){0};
    return false;
  }

  return true;
}

//
//
//

/**
 * @brief Read one bit from an ICO transparency mask row.
 *
 * @param row The packed mask row.
 * @param x Zero-based pixel column.
 *
 * @return The mask bit, 0 or 1.
 */
static u8 ico_mask_bit(const u8 *row, u32 x) {
  return (u8)((row[x / 8u] >> (7u - (x % 8u))) & 1u);
}

//
//
//

/**
 * @brief Decode a DIB-compressed ICO or CUR entry into RGBA8.
 *
 * @details Handles bottom-up and top-down rows, palettes, and the one-bit
 * transparency mask.
 *
 * @param arena The arena that owns the returned pixels.
 * @param entry The selected directory entry.
 * @param bytes The entry payload bytes.
 * @param size The payload size in bytes.
 * @param out Receives the decoded image.
 * @param err Optional error string, or null.
 *
 * @return True on success, false on invalid, truncated, or unsupported data.
 */
static b32 ico_bmp_decode(arena_t *arena, const ico_entry_t *entry,
                          const u8 *bytes, u64 size, mozzarella_image_t *out,
                          string *err) {
  if (size < 40) {
    mozzarella_error_set(err, "truncated ICO bitmap");
    return false;
  }

  u32 dib_size = ico_rd32(bytes);
  i32 raw_width = (i32)ico_rd32(bytes + 4);
  i32 raw_height = (i32)ico_rd32(bytes + 8);
  u16 bpp = ico_rd16(bytes + 14);
  u32 compression = ico_rd32(bytes + 16);

  if (dib_size < 40 || (u64)dib_size > size || raw_width <= 0 ||
      raw_height == 0) {
    mozzarella_error_set(err, "invalid ICO bitmap header");
    return false;
  }

  b32 top_down = raw_height < 0;
  u64 abs_height = top_down ? (u64)(-(i64)raw_height) : (u64)raw_height;
  if ((abs_height & 1u) != 0) {
    mozzarella_error_set(err, "invalid ICO bitmap height");
    return false;
  }

  u32 width = (u32)raw_width;
  u32 height = (u32)(abs_height / 2u);
  if (width != entry->width || height != entry->height) {
    mozzarella_error_set(err, "ICO entry dimensions do not match");
    return false;
  }

  if (compression != 0 || (bpp != 1 && bpp != 2 && bpp != 4 && bpp != 8 &&
                           bpp != 16 && bpp != 24 && bpp != 32)) {
    mozzarella_error_set(err, "unsupported ICO bitmap format");
    return false;
  }

  u32 palette_count = 0;
  if (bpp <= 8) {
    palette_count = ico_rd32(bytes + 32);
    if (palette_count == 0)
      palette_count = 1u << bpp;
    if (palette_count > 256) {
      mozzarella_error_set(err, "invalid ICO palette size");
      return false;
    }
  }

  u64 palette_offset = (u64)dib_size;
  u64 data_offset = palette_offset + (u64)palette_count * 4u;
  if (data_offset > size) {
    mozzarella_error_set(err, "truncated ICO palette");
    return false;
  }

  u64 xor_stride = (((u64)width * (u64)bpp + 31u) / 32u) * 4u;
  u64 xor_bytes = xor_stride * (u64)height;
  if (xor_bytes > size - data_offset) {
    mozzarella_error_set(err, "truncated ICO bitmap data");
    return false;
  }

  u64 mask_offset = data_offset + xor_bytes;
  u64 mask_stride = (((u64)width + 31u) / 32u) * 4u;
  u64 mask_bytes = mask_stride * (u64)height;
  if (mask_bytes > size - mask_offset) {
    mozzarella_error_set(err, "truncated ICO transparency mask");
    return false;
  }

  if (!mozzarella_image_prepare(arena, width, height, out, err))
    return false;

  b32 alpha_present = false;
  if (bpp == 32) {
    for (u32 y = 0; y < height && !alpha_present; y++) {
      const u8 *xor_row = bytes + data_offset + (u64)y * xor_stride;
      for (u32 x = 0; x < width; x++) {
        if (xor_row[(u64)x * 4u + 3u] != 0u) {
          alpha_present = true;
          break;
        }
      }
    }
  }

  b32 use_mask = bpp != 32u || !alpha_present;
  for (u32 y = 0; y < height; y++) {
    u32 src_y = top_down ? y : height - 1u - y;
    const u8 *xor_row = bytes + data_offset + (u64)src_y * xor_stride;
    const u8 *mask_row = bytes + mask_offset + (u64)src_y * mask_stride;
    u8 *dst = out->pixels + (u64)y * (u64)width * 4u;

    for (u32 x = 0; x < width; x++) {
      u8 *pixel = dst + (u64)x * 4u;
      if (use_mask && ico_mask_bit(mask_row, x)) {
        pixel[0] = 0;
        pixel[1] = 0;
        pixel[2] = 0;
        pixel[3] = 0;
        continue;
      }

      u8 r = 0;
      u8 g = 0;
      u8 b = 0;
      u8 a = 255;
      if (bpp == 32) {
        b = xor_row[(u64)x * 4u];
        g = xor_row[(u64)x * 4u + 1u];
        r = xor_row[(u64)x * 4u + 2u];
        a = alpha_present ? xor_row[(u64)x * 4u + 3u] : 255u;
      } else if (bpp == 24) {
        b = xor_row[(u64)x * 3u];
        g = xor_row[(u64)x * 3u + 1u];
        r = xor_row[(u64)x * 3u + 2u];
      } else if (bpp == 16) {
        u32 value =
            (u32)xor_row[(u64)x * 2u] | ((u32)xor_row[(u64)x * 2u + 1u] << 8);
        u32 r5 = (value >> 10) & 0x1fu;
        u32 g5 = (value >> 5) & 0x1fu;
        u32 b5 = value & 0x1fu;

        r = (u8)((r5 * 255u + 15u) / 31u);
        g = (u8)((g5 * 255u + 15u) / 31u);
        b = (u8)((b5 * 255u + 15u) / 31u);
      } else {
        u32 index = 0;
        if (bpp == 8)
          index = xor_row[x];
        else if (bpp == 4)
          index = (xor_row[x / 2u] >> ((x & 1u) ? 0u : 4u)) & 0x0fu;
        else if (bpp == 2)
          index = (xor_row[x / 4u] >> (6u - (x & 3u) * 2u)) & 0x03u;
        else
          index = ico_mask_bit(xor_row, x);

        if (index >= palette_count) {
          mozzarella_error_set(err, "invalid ICO palette index");
          *out = (mozzarella_image_t){0};
          return false;
        }

        const u8 *palette = bytes + palette_offset + (u64)index * 4u;
        b = palette[0];
        g = palette[1];
        r = palette[2];
      }

      pixel[0] = r;
      pixel[1] = g;
      pixel[2] = b;
      pixel[3] = a;
    }
  }

  return true;
}

//
//
//

/**
 * @brief Decode the ICO or CUR entry chosen by selection criteria.
 *
 * @details Dispatches PNG payloads to the PNG decoder and all other payloads to
 * the DIB decoder.
 *
 * @param arena The arena that owns the returned pixels.
 * @param bytes The encoded ICO or CUR bytes.
 * @param size The size of @p bytes in bytes.
 * @param select The entry selection criteria.
 * @param out Receives the decoded image.
 * @param err Optional error string, or null.
 *
 * @return True on success, false on invalid, missing, or unsupported input.
 */
static b32 ico_decode_selected(arena_t *arena, const u8 *bytes, u64 size,
                               const ico_select_t *select,
                               mozzarella_image_t *out, string *err) {
  if (!out) {
    mozzarella_error_set(err, "output image is null");
    return false;
  }

  *out = (mozzarella_image_t){0};

  if (!arena) {
    mozzarella_error_set(err, "arena is null");
    return false;
  }

  if (!bytes) {
    mozzarella_error_set(err, "input bytes are null");
    return false;
  }

  if (size < 6) {
    mozzarella_error_set(err, "input is too short for ICO");
    return false;
  }

  ico_entry_t entry = {0};
  if (!ico_scan(bytes, size, select, &entry, null, 0, null, err))
    return false;

  const u8 *payload = bytes + entry.offset;

  if (ico_png_magic(payload, entry.size))
    return ico_png_decode(arena, &entry, payload, out, err);

  return ico_bmp_decode(arena, &entry, payload, (u64)entry.size, out, err);
}

//
//
//

b32 mozzarella_codec_ico_decode(arena_t *arena, const u8 *bytes, u64 size,
                                mozzarella_image_t *out, string *err) {
  const ico_select_t select = {.mode = ICO_SELECT_LARGEST};
  return ico_decode_selected(arena, bytes, size, &select, out, err);
}

b32 mozzarella_codec_ico_decode_index(arena_t *arena, const u8 *bytes, u64 size,
                                      u32 index, mozzarella_image_t *out,
                                      string *err) {
  const ico_select_t select = {.mode = ICO_SELECT_INDEX, .index = index};
  return ico_decode_selected(arena, bytes, size, &select, out, err);
}

b32 mozzarella_codec_ico_decode_size(arena_t *arena, const u8 *bytes, u64 size,
                                     u32 width, u32 height,
                                     mozzarella_image_t *out, string *err) {
  const ico_select_t select = {
      .mode = ICO_SELECT_SIZE, .width = width, .height = height};
  return ico_decode_selected(arena, bytes, size, &select, out, err);
}

b32 mozzarella_codec_ico_probe(const u8 *bytes, u64 size,
                               mozzarella_metadata_t *out, string *err) {
  if (!bytes) {
    mozzarella_error_set(err, "input bytes are null");
    return false;
  }

  if (size == 0) {
    mozzarella_error_set(err, "input is empty");
    return false;
  }

  if (size < 6) {
    mozzarella_error_set(err, "input is too short for ICO");
    return false;
  }

  ico_entry_t entry = {0};
  if (!ico_parse(bytes, size, &entry, err))
    return false;

  out->width = entry.width;
  out->height = entry.height;
  out->frame_count = 1;
  out->loop_count = 1;
  return true;
}

b32 mozzarella_codec_ico_list(const u8 *bytes, u64 size,
                              mozzarella_ico_entry_t *entries, u32 capacity,
                              u32 *entry_count, string *err) {
  return ico_scan(bytes, size, null, null, entries, capacity, entry_count, err);
}
