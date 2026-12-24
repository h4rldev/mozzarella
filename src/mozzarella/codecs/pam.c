/***********************************/

#include <string.h>

#include <htils/arena.h>
#include <htils/basictypes.h>
#include <htils/string.h>

#include <mozzarella/codecs/pam.h>
#include <mozzarella/error.h>
#include <mozzarella/limits.h>
#include <mozzarella/types.h>

/***********************************/

typedef struct pam_header {
  b32 have_width;
  b32 have_height;
  b32 have_depth;
  b32 have_maxval;
  b32 have_tupltype;
  b32 have_end;
  u32 width;
  u32 height;
  u32 depth;
  u32 maxval;
  const u8 *tupltype;
  u64 tupltype_len;
} pam_header_t;

//
//
//

/**
 * @brief Check for PAM horizontal whitespace.
 *
 * @param c The byte to classify.
 *
 * @return True for space, tab, carriage return, vertical tab, or form feed.
 */
static b32 pam_hspace(u8 c) {
  return c == ' ' || c == '\t' || c == '\r' || c == '\v' || c == '\f';
}

//
//
//

/**
 * @brief Read the next newline-terminated PAM header line.
 *
 * @details Strips one trailing carriage return and returns false when no
 * newline terminates the line.
 *
 * @param bytes The PAM bytes.
 * @param size The size of @p bytes in bytes.
 * @param pos Current offset, updated past the newline.
 * @param line Receives the line start.
 * @param len Receives the line length without a trailing carriage return.
 *
 * @return True when a line was read, false at end of input.
 */
static b32 pam_next_line(const u8 *bytes, u64 size, u64 *pos, const u8 **line,
                         u64 *len) {
  u64 start = *pos;
  u64 end = start;
  while (end < size && bytes[end] != '\n')
    end++;
  if (end >= size)
    return false;

  u64 line_end = end;
  if (line_end > start && bytes[line_end - 1u] == '\r')
    line_end--;

  *line = bytes + start;
  *len = line_end - start;
  *pos = end + 1u;
  return true;
}

//
//
//

/**
 * @brief Compare a PAM header token with a literal.
 *
 * @param tok The token bytes.
 * @param len The token length in bytes.
 * @param literal The null-terminated literal to compare.
 *
 * @return True when the token equals @p literal.
 */
static b32 pam_tok_is(const u8 *tok, u64 len, const cstr *literal) {
  u64 literal_len = strlen(literal);
  return len == literal_len && memcmp(tok, literal, literal_len) == 0;
}

//
//
//

/**
 * @brief Parse an unsigned decimal value at the end of a PAM header line.
 *
 * @details Allows trailing horizontal whitespace only.
 *
 * @param line The header line bytes.
 * @param len The line length in bytes.
 * @param start Offset where the number may start.
 * @param out Receives the parsed value.
 *
 * @return True on a valid value with only trailing horizontal whitespace.
 */
static b32 pam_line_u32(const u8 *line, u64 len, u64 start, u32 *out) {
  if (start >= len || line[start] < '0' || line[start] > '9')
    return false;

  u64 value = 0;
  u64 pos = start;
  while (pos < len && line[pos] >= '0' && line[pos] <= '9') {
    value = value * 10u + (u64)(line[pos] - '0');
    if (value > (u64)UINT32_MAX)
      return false;

    pos++;
  }

  while (pos < len && pam_hspace(line[pos]))
    pos++;

  if (pos != len)
    return false;

  *out = (u32)value;
  return true;
}

//
//
//

/**
 * @brief Parse PAM header lines through ENDHDR.
 *
 * @details Skips blank and comment lines, rejects duplicate or unknown fields,
 * and stops after ENDHDR.
 *
 * @param bytes The PAM bytes.
 * @param size The size of @p bytes in bytes.
 * @param raster_pos Receives the raster data offset.
 * @param hdr Receives parsed header fields.
 * @param err Optional error string, or null.
 *
 * @return True on success, false on invalid or truncated headers.
 */
static b32 pam_parse_header(const u8 *bytes, u64 size, u64 *raster_pos,
                            pam_header_t *hdr, string *err) {
  if (size < 3) {
    mozzarella_error_set(err, "truncated PAM header");
    return false;
  }

  u64 pos = 0;
  const u8 *line = null;
  u64 line_len = 0;
  if (!pam_next_line(bytes, size, &pos, &line, &line_len)) {
    mozzarella_error_set(err, "truncated PAM header");
    return false;
  }

  if (line_len != 2 || line[0] != 'P' || line[1] != '7') {
    mozzarella_error_set(err, "invalid PAM magic");
    return false;
  }

  while (!hdr->have_end) {
    if (!pam_next_line(bytes, size, &pos, &line, &line_len)) {
      mozzarella_error_set(err, "truncated PAM header");
      return false;
    }

    u64 i = 0;
    while (i < line_len && pam_hspace(line[i]))
      i++;

    if (i == line_len || line[i] == '#')
      continue;

    u64 tok_start = i;
    while (i < line_len && !pam_hspace(line[i]))
      i++;

    u64 tok_len = i - tok_start;
    const u8 *tok = line + tok_start;

    while (i < line_len && pam_hspace(line[i]))
      i++;

    if (pam_tok_is(tok, tok_len, "WIDTH")) {
      if (hdr->have_width || !pam_line_u32(line, line_len, i, &hdr->width)) {
        mozzarella_error_set(err, "invalid PAM width");
        return false;
      }

      hdr->have_width = true;
    } else if (pam_tok_is(tok, tok_len, "HEIGHT")) {
      if (hdr->have_height || !pam_line_u32(line, line_len, i, &hdr->height)) {
        mozzarella_error_set(err, "invalid PAM height");
        return false;
      }

      hdr->have_height = true;
    } else if (pam_tok_is(tok, tok_len, "DEPTH")) {
      if (hdr->have_depth || !pam_line_u32(line, line_len, i, &hdr->depth)) {
        mozzarella_error_set(err, "invalid PAM depth");
        return false;
      }

      hdr->have_depth = true;
    } else if (pam_tok_is(tok, tok_len, "MAXVAL")) {
      if (hdr->have_maxval || !pam_line_u32(line, line_len, i, &hdr->maxval)) {
        mozzarella_error_set(err, "invalid PAM maxval");
        return false;
      }

      hdr->have_maxval = true;
    } else if (pam_tok_is(tok, tok_len, "TUPLTYPE")) {
      if (hdr->have_tupltype) {
        mozzarella_error_set(err, "unsupported PAM tuple type");
        return false;
      }

      u64 start = i;
      u64 end = line_len;
      while (end > start && pam_hspace(line[end - 1u]))
        end--;
      if (start == end) {
        mozzarella_error_set(err, "empty PAM tuple type");
        return false;
      }

      hdr->tupltype = line + start;
      hdr->tupltype_len = end - start;
      hdr->have_tupltype = true;
    } else if (pam_tok_is(tok, tok_len, "ENDHDR")) {
      if (i != line_len) {
        mozzarella_error_set(err, "invalid PAM ENDHDR");
        return false;
      }

      hdr->have_end = true;
    } else {
      mozzarella_error_set(err, "unknown PAM header token");
      return false;
    }
  }

  *raster_pos = pos;
  return true;
}

//
//
//

/**
 * @brief Compare the PAM TUPLTYPE value with a literal.
 *
 * @param hdr The parsed PAM header.
 * @param name The null-terminated tuple type name.
 *
 * @return True when the header tuple type equals @p name.
 */
static b32 pam_tuple_is(const pam_header_t *hdr, const cstr *name) {
  u64 name_len = strlen(name);
  return hdr->tupltype_len == name_len &&
         memcmp(hdr->tupltype, name, name_len) == 0;
}

//
//
//

/**
 * @brief Validate required PAM header fields and format constraints.
 *
 * @details Checks dimensions, depth, maxval, pixel limit, and tuple type
 * compatibility.
 *
 * @param hdr The parsed PAM header.
 * @param err Optional error string, or null.
 *
 * @return True when the header describes a supported PAM image.
 */
static b32 pam_validate_header(const pam_header_t *hdr, string *err) {
  if (!hdr->have_width || !hdr->have_height || !hdr->have_depth ||
      !hdr->have_maxval) {
    mozzarella_error_set(err, "incomplete PAM header");
    return false;
  }

  if (hdr->width == 0 || hdr->height == 0) {
    mozzarella_error_set(err, "invalid PAM dimensions");
    return false;
  }

  if (hdr->depth < 1 || hdr->depth > 4) {
    mozzarella_error_set(err, "unsupported PAM depth");
    return false;
  }

  if (hdr->maxval == 0 || hdr->maxval > 65535u) {
    mozzarella_error_set(err, "invalid PAM maxval");
    return false;
  }

  if ((u64)hdr->width * (u64)hdr->height > (u64)MOZZARELLA_MAX_PIXELS) {
    mozzarella_error_set(err, "image exceeds pixel limit");
    return false;
  }

  if (hdr->have_tupltype) {
    u32 expected_depth = 0;
    b32 maxval_one = false;

    if (pam_tuple_is(hdr, "BLACKANDWHITE")) {
      expected_depth = 1;
      maxval_one = true;
    } else if (pam_tuple_is(hdr, "BLACKANDWHITE_ALPHA")) {
      expected_depth = 2;
      maxval_one = true;
    } else if (pam_tuple_is(hdr, "GRAYSCALE"))
      expected_depth = 1;
    else if (pam_tuple_is(hdr, "GRAYSCALE_ALPHA"))
      expected_depth = 2;
    else if (pam_tuple_is(hdr, "RGB"))
      expected_depth = 3;
    else if (pam_tuple_is(hdr, "RGB_ALPHA"))
      expected_depth = 4;

    if (expected_depth == 0) {
      mozzarella_error_set(err, "unsupported PAM tuple type");
      return false;
    }

    if (hdr->depth != expected_depth || (maxval_one && hdr->maxval != 1)) {
      mozzarella_error_set(err, "invalid PAM tuple type");
      return false;
    }
  }

  return true;
}

//
//
//

/**
 * @brief Scale a PAM sample from its maxval to 0 through 255.
 *
 * @param sample The raw sample value.
 * @param maxval The declared maximum sample value.
 *
 * @return The rounded 8-bit value.
 */
static u8 pam_scale(u32 sample, u32 maxval) {
  return (u8)(((u64)sample * 255u + (u64)maxval / 2u) / (u64)maxval);
}

//
//
//

/**
 * @brief Read and scale one PAM raster sample.
 *
 * @details Reads one byte when maxval is at most 255, otherwise two big-endian
 * bytes.
 *
 * @param src Input pointer, advanced past the sample.
 * @param maxval The declared maximum sample value.
 * @param out Receives the scaled 8-bit sample.
 * @param err Optional error string, or null.
 *
 * @return True on success, false when the sample exceeds maxval.
 */
static b32 pam_read_sample(const u8 **src, u32 maxval, u8 *out, string *err) {
  u32 sample = 0;
  if (maxval <= 255) {
    sample = (*src)[0];
    *src += 1;
  } else {
    sample = ((u32)(*src)[0] << 8) | (u32)(*src)[1];
    *src += 2;
  }

  if (sample > maxval) {
    mozzarella_error_set(err, "PAM sample exceeds maxval");
    return false;
  }

  *out = pam_scale(sample, maxval);
  return true;
}

//
//
//

b32 mozzarella_codec_pam_decode(arena_t *arena, const u8 *bytes, u64 size,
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

  if (size == 0) {
    mozzarella_error_set(err, "truncated PAM header");
    return false;
  }

  pam_header_t hdr = {0};
  u64 pos = 0;
  if (!pam_parse_header(bytes, size, &pos, &hdr, err))
    return false;

  if (!pam_validate_header(&hdr, err))
    return false;

  u64 pixels = (u64)hdr.width * (u64)hdr.height;
  u64 sample_bytes = hdr.maxval > 255 ? 2u : 1u;
  u64 required = pixels * (u64)hdr.depth * sample_bytes;
  if (required > size - pos) {
    mozzarella_error_set(err, "truncated PAM data");
    return false;
  }

  if (!mozzarella_image_prepare(arena, hdr.width, hdr.height, out, err))
    return false;

  const u8 *src = bytes + pos;
  u8 *dst = out->pixels;

  for (u64 i = 0; i < pixels; i++) {
    u8 c0 = 0;
    u8 c1 = 0;
    u8 c2 = 0;
    u8 c3 = 255;

    if (hdr.depth == 1) {
      if (!pam_read_sample(&src, hdr.maxval, &c0, err))
        goto fail;

      c1 = c0;
      c2 = c0;
    } else if (hdr.depth == 2) {
      if (!pam_read_sample(&src, hdr.maxval, &c0, err) ||
          !pam_read_sample(&src, hdr.maxval, &c3, err))
        goto fail;

      c1 = c0;
      c2 = c0;
    } else if (hdr.depth == 3) {
      if (!pam_read_sample(&src, hdr.maxval, &c0, err) ||
          !pam_read_sample(&src, hdr.maxval, &c1, err) ||
          !pam_read_sample(&src, hdr.maxval, &c2, err))
        goto fail;
    } else {
      if (!pam_read_sample(&src, hdr.maxval, &c0, err) ||
          !pam_read_sample(&src, hdr.maxval, &c1, err) ||
          !pam_read_sample(&src, hdr.maxval, &c2, err) ||
          !pam_read_sample(&src, hdr.maxval, &c3, err))
        goto fail;
    }

    dst[0] = c0;
    dst[1] = c1;
    dst[2] = c2;
    dst[3] = c3;
    dst += 4;
  }

  return true;

fail:
  *out = (mozzarella_image_t){0};
  return false;
}

b32 mozzarella_codec_pam_probe(const u8 *bytes, u64 size,
                               mozzarella_metadata_t *out, string *err) {
  if (!bytes) {
    mozzarella_error_set(err, "input bytes are null");
    return false;
  }

  if (size == 0) {
    mozzarella_error_set(err, "truncated PAM header");
    return false;
  }

  pam_header_t hdr = {0};
  u64 pos = 0;
  if (!pam_parse_header(bytes, size, &pos, &hdr, err))
    return false;

  if (!pam_validate_header(&hdr, err))
    return false;

  out->width = hdr.width;
  out->height = hdr.height;
  out->frame_count = 1;
  out->loop_count = 1;
  return true;
}
