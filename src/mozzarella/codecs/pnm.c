/***********************************/

#include <htils/arena.h>
#include <htils/basictypes.h>
#include <htils/string.h>

#include <mozzarella/codecs/pnm.h>
#include <mozzarella/error.h>
#include <mozzarella/limits.h>
#include <mozzarella/types.h>

/***********************************/

/**
 * @brief Check for PNM whitespace.
 *
 * @param c The byte to classify.
 *
 * @return True for space, tab, carriage return, newline, vertical tab, or form
 * feed.
 */
static b32 pnm_space(u8 c) {
  return c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '\v' ||
         c == '\f';
}

//
//
//

/**
 * @brief Skip PNM whitespace and comments.
 *
 * @details Treats a hash byte through the end of the line as a comment.
 *
 * @param bytes The PNM bytes.
 * @param size The size of @p bytes in bytes.
 * @param pos Current offset, updated past skipped content.
 */
static void pnm_skip(const u8 *bytes, u64 size, u64 *pos) {
  while (*pos < size) {
    if (pnm_space(bytes[*pos])) {
      (*pos)++;
      continue;
    }

    if (bytes[*pos] == '#') {
      while (*pos < size && bytes[*pos] != '\n' && bytes[*pos] != '\r')
        (*pos)++;

      continue;
    }

    break;
  }
}

//
//
//

/**
 * @brief Read an unsigned decimal PNM header integer.
 *
 * @details Skips leading whitespace and comments, rejects overflow, and
 * requires a delimiter after the digits.
 *
 * @param bytes The PNM bytes.
 * @param size The size of @p bytes in bytes.
 * @param pos Current offset, updated past the number.
 * @param out Receives the parsed value.
 *
 * @return True on success, false on invalid or overflowing input.
 */
static b32 pnm_rd_u32(const u8 *bytes, u64 size, u64 *pos, u32 *out) {
  pnm_skip(bytes, size, pos);
  if (*pos >= size || bytes[*pos] < '0' || bytes[*pos] > '9')
    return false;

  u64 value = 0;
  while (*pos < size && bytes[*pos] >= '0' && bytes[*pos] <= '9') {
    value = value * 10u + (u64)(bytes[*pos] - '0');
    if (value > (u64)UINT32_MAX)
      return false;

    (*pos)++;
  }

  if (*pos < size && !pnm_space(bytes[*pos]) && bytes[*pos] != '#')
    return false;

  *out = (u32)value;
  return true;
}

//
//
//

/**
 * @brief Consume the whitespace delimiter before PNM binary raster data.
 *
 * @details Consumes one whitespace byte and a following newline after a
 * carriage return, when present.
 *
 * @param bytes The PNM bytes.
 * @param size The size of @p bytes in bytes.
 * @param pos Current offset, updated past the delimiter.
 *
 * @return True when a valid delimiter was present, false otherwise.
 */
static b32 pnm_binary_start(const u8 *bytes, u64 size, u64 *pos) {
  if (*pos >= size || !pnm_space(bytes[*pos]))
    return false;

  u8 first = bytes[*pos];
  (*pos)++;

  if (first == '\r' && *pos < size && bytes[*pos] == '\n')
    (*pos)++;

  return true;
}

//
//
//

/**
 * @brief Scale a PNM sample from its maxval to 0 through 255.
 *
 * @param sample The raw sample value.
 * @param maxval The declared maximum sample value.
 *
 * @return The rounded 8-bit value.
 */
static u8 pnm_scale(u32 sample, u32 maxval) {
  return (u8)(((u64)sample * 255u + (u64)maxval / 2u) / (u64)maxval);
}

//
//
//

/**
 * @brief Read one binary PNM sample.
 *
 * @details Reads one byte when maxval is at most 255, otherwise two big-endian
 * bytes.
 *
 * @param bytes The PNM bytes.
 * @param src Current raster offset, updated past the sample.
 * @param maxval The declared maximum sample value.
 *
 * @return The raw sample value.
 */
static u32 pnm_bin_sample(const u8 *bytes, u64 *src, u32 maxval) {
  if (maxval <= 255)
    return bytes[(*src)++];

  u32 value = ((u32)bytes[*src] << 8) | (u32)bytes[*src + 1u];
  *src += 2u;
  return value;
}

//
//
//

b32 mozzarella_codec_pnm_decode(arena_t *arena, const u8 *bytes, u64 size,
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

  if (size < 3) {
    mozzarella_error_set(err, "truncated PNM header");
    return false;
  }

  if (bytes[0] != 'P' || bytes[1] < '1' || bytes[1] > '6' ||
      (!pnm_space(bytes[2]) && bytes[2] != '#')) {
    mozzarella_error_set(err, "invalid PNM magic");
    return false;
  }

  u8 kind = bytes[1];
  u64 pos = 2;
  u32 width = 0;
  u32 height = 0;
  if (!pnm_rd_u32(bytes, size, &pos, &width) ||
      !pnm_rd_u32(bytes, size, &pos, &height)) {
    mozzarella_error_set(err, "invalid PNM header");
    return false;
  }

  u32 maxval = 1;
  if (kind != '1' && kind != '4' &&
      (!pnm_rd_u32(bytes, size, &pos, &maxval) || maxval == 0 ||
       maxval > 65535u)) {
    mozzarella_error_set(err, "invalid PNM maxval");
    return false;
  }

  if (width == 0 || height == 0) {
    mozzarella_error_set(err, "invalid PNM dimensions");
    return false;
  }

  u64 pixels = (u64)width * (u64)height;
  if (pixels > (u64)MOZZARELLA_MAX_PIXELS) {
    mozzarella_error_set(err, "image exceeds pixel limit");
    return false;
  }

  if (kind == '4' || kind == '5' || kind == '6') {
    if (!pnm_binary_start(bytes, size, &pos)) {
      mozzarella_error_set(err, "missing PNM binary delimiter");
      return false;
    }

    u64 required = 0;
    if (kind == '4') {
      u64 row_bytes = ((u64)width + 7u) / 8u;
      required = row_bytes * (u64)height;
    } else {
      u64 samples = pixels * (kind == '6' ? 3u : 1u);
      u64 sample_bytes = maxval > 255 ? 2u : 1u;
      required = samples * sample_bytes;
    }

    if (required > size - pos) {
      mozzarella_error_set(err, "truncated PNM data");
      return false;
    }
  }

  if (!mozzarella_image_prepare(arena, width, height, out, err))
    return false;

  u8 *dst = out->pixels;

  if (kind == '1') {
    for (u64 i = 0; i < pixels; i++) {
      pnm_skip(bytes, size, &pos);
      if (pos >= size || (bytes[pos] != '0' && bytes[pos] != '1')) {
        mozzarella_error_set(err, "invalid PNM bitmap data");
        goto fail;
      }

      u8 value = bytes[pos++] == '1' ? 0u : 255u;
      dst[0] = value;
      dst[1] = value;
      dst[2] = value;
      dst[3] = 255;
      dst += 4;
    }

    return true;
  }

  if (kind == '2' || kind == '3') {
    u32 channels = kind == '3' ? 3u : 1u;
    for (u64 i = 0; i < pixels; i++) {
      u8 gray = 0;
      for (u32 c = 0; c < channels; c++) {
        u32 sample = 0;
        if (!pnm_rd_u32(bytes, size, &pos, &sample)) {
          mozzarella_error_set(err, "truncated PNM data");
          goto fail;
        }

        if (sample > maxval) {
          mozzarella_error_set(err, "PNM sample exceeds maxval");
          goto fail;
        }

        if (channels == 1)
          gray = pnm_scale(sample, maxval);
        else
          dst[c] = pnm_scale(sample, maxval);
      }

      if (channels == 1) {
        dst[0] = gray;
        dst[1] = gray;
        dst[2] = gray;
      }

      dst[3] = 255;
      dst += 4;
    }

    return true;
  }

  if (kind == '4') {
    u64 row_bytes = ((u64)width + 7u) / 8u;
    const u8 *src = bytes + pos;
    for (u32 y = 0; y < height; y++) {
      const u8 *row = src + (u64)y * row_bytes;
      for (u32 x = 0; x < width; x++) {
        u8 bit = (u8)((row[x / 8u] >> (7u - (x & 7u))) & 1u);
        u8 value = bit ? 0u : 255u;

        dst[0] = value;
        dst[1] = value;
        dst[2] = value;
        dst[3] = 255;
        dst += 4;
      }
    }

    return true;
  }

  u64 src = pos;
  u32 channels = kind == '6' ? 3u : 1u;
  for (u64 i = 0; i < pixels; i++) {
    u8 gray = 0;
    for (u32 c = 0; c < channels; c++) {
      u32 sample = pnm_bin_sample(bytes, &src, maxval);
      if (sample > maxval) {
        mozzarella_error_set(err, "PNM sample exceeds maxval");
        goto fail;
      }

      if (channels == 1)
        gray = pnm_scale(sample, maxval);
      else
        dst[c] = pnm_scale(sample, maxval);
    }

    if (channels == 1) {
      dst[0] = gray;
      dst[1] = gray;
      dst[2] = gray;
    }

    dst[3] = 255;
    dst += 4;
  }

  return true;

fail:
  *out = (mozzarella_image_t){0};
  return false;
}

b32 mozzarella_codec_pnm_probe(const u8 *bytes, u64 size,
                               mozzarella_metadata_t *out, string *err) {
  if (!bytes) {
    mozzarella_error_set(err, "input bytes are null");
    return false;
  }

  if (size == 0) {
    mozzarella_error_set(err, "input is empty");
    return false;
  }

  if (size < 3) {
    mozzarella_error_set(err, "truncated PNM header");
    return false;
  }

  if (bytes[0] != 'P' || bytes[1] < '1' || bytes[1] > '6' ||
      (!pnm_space(bytes[2]) && bytes[2] != '#')) {
    mozzarella_error_set(err, "invalid PNM magic");
    return false;
  }

  u8 kind = bytes[1];
  u64 pos = 2;
  u32 width = 0;
  u32 height = 0;
  if (!pnm_rd_u32(bytes, size, &pos, &width) ||
      !pnm_rd_u32(bytes, size, &pos, &height)) {
    mozzarella_error_set(err, "invalid PNM header");
    return false;
  }

  u32 maxval = 1;
  if (kind != '1' && kind != '4' &&
      (!pnm_rd_u32(bytes, size, &pos, &maxval) || maxval == 0 ||
       maxval > 65535u)) {
    mozzarella_error_set(err, "invalid PNM maxval");
    return false;
  }

  if (width == 0 || height == 0) {
    mozzarella_error_set(err, "invalid PNM dimensions");
    return false;
  }

  out->width = width;
  out->height = height;
  out->frame_count = 1;
  out->loop_count = 1;
  return true;
}
