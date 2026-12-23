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

static b32 pam_hspace(u8 c) {
  return c == ' ' || c == '\t' || c == '\r' || c == '\v' || c == '\f';
}

//
//
//

static b32 pam_next_line(const u8 *bytes, u64 size, u64 *pos, const u8 **line,
                         u64 *len) {
  u64 start = *pos;
  u64 end = start;
  while (end < size && bytes[end] != '\n')
    end++;
  if (end >= size)
    return false;

  *line = bytes + start;
  *len = end - start;
  *pos = end + 1u;
  return true;
}

//
//
//

static b32 pam_tok_is(const u8 *tok, u64 len, const cstr *literal) {
  u64 literal_len = strlen(literal);
  return len == literal_len && memcmp(tok, literal, literal_len) == 0;
}

//
//
//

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

static b32 pam_tuple_is(const pam_header_t *hdr, const cstr *name) {
  u64 name_len = strlen(name);
  return hdr->tupltype_len == name_len &&
         memcmp(hdr->tupltype, name, name_len) == 0;
}

//
//
//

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
    if (pam_tuple_is(hdr, "BLACKANDWHITE")) {
      if (hdr->depth != 1 || hdr->maxval != 1) {
        mozzarella_error_set(err, "invalid PAM tuple type");
        return false;
      }
    } else if (pam_tuple_is(hdr, "BLACKANDWHITE_ALPHA")) {
      if (hdr->depth != 2 || hdr->maxval != 1) {
        mozzarella_error_set(err, "invalid PAM tuple type");
        return false;
      }
    } else if (pam_tuple_is(hdr, "GRAYSCALE")) {
      if (hdr->depth != 1) {
        mozzarella_error_set(err, "invalid PAM tuple type");
        return false;
      }
    } else if (pam_tuple_is(hdr, "GRAYSCALE_ALPHA")) {
      if (hdr->depth != 2) {
        mozzarella_error_set(err, "invalid PAM tuple type");
        return false;
      }
    } else if (pam_tuple_is(hdr, "RGB")) {
      if (hdr->depth != 3) {
        mozzarella_error_set(err, "invalid PAM tuple type");
        return false;
      }
    } else if (pam_tuple_is(hdr, "RGB_ALPHA")) {
      if (hdr->depth != 4) {
        mozzarella_error_set(err, "invalid PAM tuple type");
        return false;
      }
    } else {
      mozzarella_error_set(err, "unsupported PAM tuple type");
      return false;
    }
  }

  return true;
}

//
//
//

static u8 pam_scale(u32 sample, u32 maxval) {
  return (u8)(((u64)sample * 255u + (u64)maxval / 2u) / (u64)maxval);
}

//
//
//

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
