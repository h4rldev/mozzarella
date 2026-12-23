/***********************************/

#include <htils/arena.h>
#include <htils/basictypes.h>
#include <htils/string.h>

#include <mozzarella/codecs/ico.h>
#include <mozzarella/codecs/wuffs.h>
#include <mozzarella/error.h>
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

static u16 ico_rd16(const u8 *bytes) {
  return (u16)bytes[0] | (u16)((u16)bytes[1] << 8);
}

//
//
//

static u32 ico_rd32(const u8 *bytes) {
  return (u32)bytes[0] | ((u32)bytes[1] << 8) | ((u32)bytes[2] << 16) |
         ((u32)bytes[3] << 24);
}

//
//
//

static b32 ico_parse(const u8 *bytes, u64 size, ico_entry_t *out, string *err) {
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

    u64 area = (u64)width * (u64)height;
    if (!have || area > best_area) {
      have = true;
      best_area = area;
      out->width = width;
      out->height = height;
      out->offset = offset;
      out->size = entry_size;
    }
  }

  if (!have) {
    mozzarella_error_set(err, "empty ICO directory");
    return false;
  }

  return true;
}

//
//
//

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

static u8 ico_mask_bit(const u8 *row, u32 x) {
  return (u8)((row[x / 8u] >> (7u - (x % 8u))) & 1u);
}

//
//
//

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

  if (compression != 0 ||
      (bpp != 1 && bpp != 4 && bpp != 8 && bpp != 24 && bpp != 32)) {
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

  for (u32 y = 0; y < height; y++) {
    u32 src_y = top_down ? y : height - 1u - y;
    const u8 *xor_row = bytes + data_offset + (u64)src_y * xor_stride;
    const u8 *mask_row = bytes + mask_offset + (u64)src_y * mask_stride;
    u8 *dst = out->pixels + (u64)y * (u64)width * 4u;

    for (u32 x = 0; x < width; x++) {
      u8 r = 0;
      u8 g = 0;
      u8 b = 0;
      u8 a = 0;

      if (bpp == 32) {
        // shortcut: trust 32bpp alpha and ignore the AND mask, upgrade if
        // legacy zero-alpha icons need mask fallback.
        b = xor_row[(u64)x * 4u];
        g = xor_row[(u64)x * 4u + 1u];
        r = xor_row[(u64)x * 4u + 2u];
        a = xor_row[(u64)x * 4u + 3u];
      } else if (ico_mask_bit(mask_row, x)) {
        // Transparent pixels stay zero-valued.
      } else if (bpp == 24) {
        b = xor_row[(u64)x * 3u];
        g = xor_row[(u64)x * 3u + 1u];
        r = xor_row[(u64)x * 3u + 2u];
        a = 255;
      } else {
        u32 index = 0;
        if (bpp == 8)
          index = xor_row[x];
        else if (bpp == 4)
          index = (xor_row[x / 2u] >> ((x & 1u) ? 0u : 4u)) & 0x0fu;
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
        a = 255;
      }

      dst[(u64)x * 4u] = r;
      dst[(u64)x * 4u + 1u] = g;
      dst[(u64)x * 4u + 2u] = b;
      dst[(u64)x * 4u + 3u] = a;
    }
  }

  return true;
}

//
//
//

b32 mozzarella_codec_ico_decode(arena_t *arena, const u8 *bytes, u64 size,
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
  if (!ico_parse(bytes, size, &entry, err))
    return false;

  const u8 *payload = bytes + entry.offset;

  if (entry.size >= 8 && payload[0] == 0x89 && payload[1] == 0x50 &&
      payload[2] == 0x4e && payload[3] == 0x47 && payload[4] == 0x0d &&
      payload[5] == 0x0a && payload[6] == 0x1a && payload[7] == 0x0a)
    return ico_png_decode(arena, &entry, payload, out, err);

  return ico_bmp_decode(arena, &entry, payload, (u64)entry.size, out, err);
}
