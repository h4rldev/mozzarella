/***********************************/

#include <htils/arena.h>
#include <htils/basictypes.h>
#include <htils/string.h>

#include <mozzarella/codecs/qoi.h>
#include <mozzarella/error.h>
#include <mozzarella/limits.h>
#include <mozzarella/types.h>

/***********************************/

/**
 * @brief Read a big-endian 32-bit integer.
 *
 * @param bytes The four input bytes.
 *
 * @return The decoded value.
 */
static u32 qoi_rd32(const u8 *bytes) {
  return ((u32)bytes[0] << 24) | ((u32)bytes[1] << 16) | ((u32)bytes[2] << 8) |
         (u32)bytes[3];
}

//
//
//

/**
 * @brief Update the QOI color index and write an RGBA8 pixel.
 *
 * @param index The 64-entry QOI color index.
 * @param dst Destination RGBA8 pixel.
 * @param r Red channel value.
 * @param g Green channel value.
 * @param b Blue channel value.
 * @param a Alpha channel value.
 */
static void qoi_emit(u8 index[64][4], u8 *dst, u8 r, u8 g, u8 b, u8 a) {
  u32 slot = ((u32)r * 3u + (u32)g * 5u + (u32)b * 7u + (u32)a * 11u) & 63u;
  index[slot][0] = r;
  index[slot][1] = g;
  index[slot][2] = b;
  index[slot][3] = a;

  dst[0] = r;
  dst[1] = g;
  dst[2] = b;
  dst[3] = a;
}

//
//
//

b32 mozzarella_codec_qoi_decode(arena_t *arena, const u8 *bytes, u64 size,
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

  if (size < 14) {
    mozzarella_error_set(err, "truncated QOI header");
    return false;
  }

  if (bytes[0] != 'q' || bytes[1] != 'o' || bytes[2] != 'i' ||
      bytes[3] != 'f') {
    mozzarella_error_set(err, "invalid QOI magic");
    return false;
  }

  u32 width = qoi_rd32(bytes + 4);
  u32 height = qoi_rd32(bytes + 8);
  u8 channels = bytes[12];
  u8 colorspace = bytes[13];

  if (width == 0 || height == 0) {
    mozzarella_error_set(err, "invalid QOI dimensions");
    return false;
  }

  if (channels != 3 && channels != 4) {
    mozzarella_error_set(err, "invalid QOI channel count");
    return false;
  }

  if (colorspace > 1) {
    mozzarella_error_set(err, "invalid QOI colorspace");
    return false;
  }

  if (!mozzarella_image_prepare(arena, width, height, out, err))
    return false;

  u8 index[64][4] = {{0}};
  u8 r = 0;
  u8 g = 0;
  u8 b = 0;
  u8 a = 255;
  u64 pos = 14;
  u64 pixel = 0;
  u64 total = (u64)width * (u64)height;

  while (pixel < total) {
    if (pos >= size) {
      mozzarella_error_set(err, "truncated QOI data");
      goto fail;
    }

    u8 op = bytes[pos++];
    if (op == 0xfe) {
      if (size - pos < 3) {
        mozzarella_error_set(err, "truncated QOI RGB op");
        goto fail;
      }

      r = bytes[pos++];
      g = bytes[pos++];
      b = bytes[pos++];
    } else if (op == 0xff) {
      if (size - pos < 4) {
        mozzarella_error_set(err, "truncated QOI RGBA op");
        goto fail;
      }

      r = bytes[pos++];
      g = bytes[pos++];
      b = bytes[pos++];
      a = bytes[pos++];
    } else {
      switch (op & 0xc0) {
      case 0x00: {
        u8 slot = op & 0x3f;
        r = index[slot][0];
        g = index[slot][1];
        b = index[slot][2];
        a = index[slot][3];
        break;
      }

      case 0x40:
        r = (u8)(r + (int)((op >> 4) & 3) - 2);
        g = (u8)(g + (int)((op >> 2) & 3) - 2);
        b = (u8)(b + (int)(op & 3) - 2);
        break;

      case 0x80: {
        if (pos >= size) {
          mozzarella_error_set(err, "truncated QOI LUMA op");
          goto fail;
        }

        u8 op2 = bytes[pos++];
        int dg = (int)(op & 0x3f) - 32;
        r = (u8)(r + dg + (int)(op2 >> 4) - 8);
        g = (u8)(g + dg);
        b = (u8)(b + dg + (int)(op2 & 0x0f) - 8);
        break;
      }

      case 0xc0: {
        u64 run = (u64)(op & 0x3f) + 1u;
        if (run > total - pixel) {
          mozzarella_error_set(err, "QOI run overflows image");
          goto fail;
        }

        if (channels == 3)
          a = 255;
        for (u64 i = 0; i < run; i++)
          qoi_emit(index, out->pixels + pixel++ * 4u, r, g, b, a);

        continue;
      }
      }
    }

    if (channels == 3)
      a = 255;

    qoi_emit(index, out->pixels + pixel * 4u, r, g, b, a);
    pixel++;
  }

  return true;

fail:
  *out = (mozzarella_image_t){0};
  return false;
}

b32 mozzarella_codec_qoi_probe(const u8 *bytes, u64 size,
                               mozzarella_metadata_t *out, string *err) {
  if (!bytes) {
    mozzarella_error_set(err, "input bytes are null");
    return false;
  }

  if (size == 0) {
    mozzarella_error_set(err, "input is empty");
    return false;
  }

  if (size < 14) {
    mozzarella_error_set(err, "truncated QOI header");
    return false;
  }

  if (bytes[0] != 'q' || bytes[1] != 'o' || bytes[2] != 'i' ||
      bytes[3] != 'f') {
    mozzarella_error_set(err, "invalid QOI magic");
    return false;
  }

  u32 width = qoi_rd32(bytes + 4);
  u32 height = qoi_rd32(bytes + 8);
  if (width == 0 || height == 0) {
    mozzarella_error_set(err, "invalid QOI dimensions");
    return false;
  }

  if (bytes[12] != 3 && bytes[12] != 4) {
    mozzarella_error_set(err, "invalid QOI channel count");
    return false;
  }

  if (bytes[13] > 1) {
    mozzarella_error_set(err, "invalid QOI colorspace");
    return false;
  }

  out->width = width;
  out->height = height;
  out->frame_count = 1;
  out->loop_count = 1;
  return true;
}
