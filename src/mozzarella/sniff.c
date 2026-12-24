/***********************************/

#include <string.h>

#include <htils/basictypes.h>

#include <mozzarella/codecs.h>
#include <mozzarella/limits.h>
#include <mozzarella/sniff.h>
#include <mozzarella/types.h>

/***********************************/

static const u8 png_magic[8] = {0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a};
static const u8 gif87a_magic[6] = {0x47, 0x49, 0x46, 0x38, 0x37, 0x61};
static const u8 gif89a_magic[6] = {0x47, 0x49, 0x46, 0x38, 0x39, 0x61};
static const u8 bmp_magic[2] = {0x42, 0x4d};
static const u8 jpeg_magic[3] = {0xff, 0xd8, 0xff};
static const u8 tiff_le_magic[4] = {0x49, 0x49, 0x2a, 0x00};
static const u8 tiff_be_magic[4] = {0x4d, 0x4d, 0x00, 0x2a};
static const u8 webp_riff_magic[4] = {0x52, 0x49, 0x46, 0x46};
static const u8 webp_tag_magic[4] = {0x57, 0x45, 0x42, 0x50};
static const u8 nie_magic[4] = {0x6e, 0xc3, 0xaf, 0x45};
static const u8 qoi_magic[4] = {0x71, 0x6f, 0x69, 0x66};
static const u8 jxl_magic[2] = {0xff, 0x0a};
static const u8 jxl_container_magic[12] = {
    0x00, 0x00, 0x00, 0x0c, 0x4a, 0x58, 0x4c, 0x20, 0x0d, 0x0a, 0x87, 0x0a,
};
static const u8 tga_footer_magic[18] = {
    0x54, 0x52, 0x55, 0x45, 0x56, 0x49, 0x53, 0x49, 0x4f,
    0x4e, 0x2d, 0x58, 0x46, 0x49, 0x4c, 0x45, 0x2e, 0x00,
};

static const mozzarella_codec_t png_codec = {
    .name = "png",
    .decode = mozzarella_codec_png_decode,
};

static const mozzarella_codec_t avif_codec = {
    .name = "avif",
    .decode = mozzarella_codec_avif_decode,
};

static const mozzarella_codec_t heif_codec = {
    .name = "heif",
    .decode = mozzarella_codec_heif_decode,
};

static const mozzarella_codec_t jxl_codec = {
    .name = "jxl",
    .decode = mozzarella_codec_jxl_decode,
};

static const mozzarella_codec_t gif_codec = {
    .name = "gif",
    .decode = mozzarella_codec_gif_decode,
};

static const mozzarella_codec_t bmp_codec = {
    .name = "bmp",
    .decode = mozzarella_codec_bmp_decode,
};

static const mozzarella_codec_t jpeg_codec = {
    .name = "jpeg",
    .decode = mozzarella_codec_jpeg_decode,
};

static const mozzarella_codec_t webp_codec = {
    .name = "webp",
    .decode = mozzarella_codec_webp_decode,
};

static const mozzarella_codec_t nie_codec = {
    .name = "nie",
    .decode = mozzarella_codec_nie_decode,
};

static const mozzarella_codec_t qoi_codec = {
    .name = "qoi",
    .decode = mozzarella_codec_qoi_decode,
};

static const mozzarella_codec_t wbmp_codec = {
    .name = "wbmp",
    .decode = mozzarella_codec_wbmp_decode,
};

static const mozzarella_codec_t tga_codec = {
    .name = "tga",
    .decode = mozzarella_codec_tga_decode,
};

static const mozzarella_codec_t svg_codec = {
    .name = "svg",
    .decode = mozzarella_codec_svg_decode,
};

static const mozzarella_codec_t ico_codec = {
    .name = "ico",
    .decode = mozzarella_codec_ico_decode,
};

static const mozzarella_codec_t cur_codec = {
    .name = "cur",
    .decode = mozzarella_codec_ico_decode,
};

static const mozzarella_codec_t pnm_codec = {
    .name = "pnm",
    .decode = mozzarella_codec_pnm_decode,
};

static const mozzarella_codec_t tiff_codec = {
    .name = "tiff",
    .decode = mozzarella_codec_tiff_decode,
};

static const mozzarella_codec_t pam_codec = {
    .name = "pam",
    .decode = mozzarella_codec_pam_decode,
};

//
//
//

/**
 * @brief Recognize a PAM magic line.
 *
 * @param bytes The candidate bytes.
 * @param size The available byte count.
 *
 * @return True when the input begins with P7 and LF or CRLF.
 */
static b32 pam_sniff_ok(const u8 *bytes, u64 size) {
  if (size < 3 || bytes[0] != 'P' || bytes[1] != '7')
    return false;

  if (bytes[2] == '\n')
    return true;

  return size >= 4 && bytes[2] == '\r' && bytes[3] == '\n';
}

//
//
//

/**
 * @brief Check for PNM whitespace.
 *
 * @param c The byte to classify.
 *
 * @return True for space, tab, carriage return, newline, vertical tab, or form
 * feed.
 */
static b32 pnm_sniff_space(u8 c) {
  return c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '\v' ||
         c == '\f';
}

//
//
//

/**
 * @brief Skip PNM whitespace and comments during sniffing.
 *
 * @details Treats a hash byte through the end of the line as a comment.
 *
 * @param bytes The candidate bytes.
 * @param size The available byte count.
 * @param pos Current offset, updated past skipped content.
 */
static void pnm_sniff_skip(const u8 *bytes, u64 size, u64 *pos) {
  while (*pos < size) {
    if (pnm_sniff_space(bytes[*pos])) {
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
 * @brief Read an unsigned decimal PNM header integer during sniffing.
 *
 * @param bytes The candidate bytes.
 * @param size The available byte count.
 * @param pos Current offset, updated past the number.
 * @param out Receives the parsed value.
 *
 * @return True on success, false on invalid or overflowing input.
 */
static b32 pnm_sniff_rd_u32(const u8 *bytes, u64 size, u64 *pos, u32 *out) {
  pnm_sniff_skip(bytes, size, pos);
  if (*pos >= size || bytes[*pos] < '0' || bytes[*pos] > '9')
    return false;

  u64 value = 0;
  while (*pos < size && bytes[*pos] >= '0' && bytes[*pos] <= '9') {
    value = value * 10u + (u64)(bytes[*pos] - '0');
    if (value > (u64)UINT32_MAX)
      return false;

    (*pos)++;
  }

  if (*pos < size && !pnm_sniff_space(bytes[*pos]) && bytes[*pos] != '#')
    return false;

  *out = (u32)value;
  return true;
}

//
//
//

/**
 * @brief Validate a PNM header for sniffing.
 *
 * @details Rejects invalid magic, dimensions, maxval, and images above the
 * pixel limit.
 *
 * @param bytes The candidate bytes.
 * @param size The available byte count.
 *
 * @return True when magic, dimensions, maxval, and pixel limit are valid.
 */
static b32 pnm_sniff_ok(const u8 *bytes, u64 size) {
  if (size < 3 || bytes[0] != 'P' || bytes[1] < '1' || bytes[1] > '6' ||
      (!pnm_sniff_space(bytes[2]) && bytes[2] != '#'))
    return false;

  u64 pos = 2;
  u32 width = 0;
  u32 height = 0;
  u32 maxval = 1;
  if (!pnm_sniff_rd_u32(bytes, size, &pos, &width) ||
      !pnm_sniff_rd_u32(bytes, size, &pos, &height))
    return false;

  if (bytes[1] != '1' && bytes[1] != '4')
    if (!pnm_sniff_rd_u32(bytes, size, &pos, &maxval) || maxval == 0 ||
        maxval > 65535u)
      return false;

  return width != 0 && height != 0 &&
         (u64)width * (u64)height <= (u64)MOZZARELLA_MAX_PIXELS;
}

//
//
//

/**
 * @brief Validate a QOI header for sniffing.
 *
 * @details Requires a complete header, valid dimensions and channels, and an
 * image within the pixel limit.
 *
 * @param bytes The candidate bytes.
 * @param size The available byte count.
 *
 * @return True when magic, dimensions, channels, and colorspace are valid.
 */
static b32 qoi_sniff_ok(const u8 *bytes, u64 size) {
  if (size < 14 || memcmp(bytes, qoi_magic, sizeof(qoi_magic)) != 0)
    return false;

  u32 width = ((u32)bytes[4] << 24) | ((u32)bytes[5] << 16) |
              ((u32)bytes[6] << 8) | (u32)bytes[7];
  u32 height = ((u32)bytes[8] << 24) | ((u32)bytes[9] << 16) |
               ((u32)bytes[10] << 8) | (u32)bytes[11];
  if (width == 0 || height == 0 ||
      (u64)width * (u64)height > (u64)MOZZARELLA_MAX_PIXELS)
    return false;

  if (bytes[12] != 3 && bytes[12] != 4)
    return false;

  return bytes[13] <= 1;
}

//
//
//

/**
 * @brief Validate an ICO or CUR directory for sniffing.
 *
 * @details Checks the header, directory bounds, and every entry payload range.
 *
 * @param bytes The candidate bytes.
 * @param size The available byte count.
 *
 * @return True when the header and every entry payload range are valid.
 */
static b32 ico_sniff_ok(const u8 *bytes, u64 size) {
  if (size < 22 || bytes[0] != 0 || bytes[1] != 0 || bytes[3] != 0 ||
      (bytes[2] != 1 && bytes[2] != 2))
    return false;

  u64 count = (u64)bytes[4] | ((u64)bytes[5] << 8);
  u64 dir_size = 6u + count * 16u;
  if (count == 0 || dir_size > size)
    return false;

  for (u64 i = 0; i < count; i++) {
    const u8 *entry = bytes + 6u + i * 16u;
    u32 entry_size = (u32)entry[8] | ((u32)entry[9] << 8) |
                     ((u32)entry[10] << 16) | ((u32)entry[11] << 24);
    u32 offset = (u32)entry[12] | ((u32)entry[13] << 8) |
                 ((u32)entry[14] << 16) | ((u32)entry[15] << 24);
    if (entry_size == 0 || (u64)offset < dir_size || (u64)offset > size ||
        (u64)entry_size > size - (u64)offset)
      return false;
  }

  return true;
}

//
//
//

/**
 * @brief Check for XML layout whitespace.
 *
 * @param c The byte to classify.
 *
 * @return True for space, tab, carriage return, or newline.
 */
static b32 svg_space(u8 c) {
  return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

//
//
//

/**
 * @brief Check whether a byte is accepted in an SVG tag name scan.
 *
 * @param c The byte to classify.
 *
 * @return True for ASCII letters, digits, colon, hyphen, and underscore.
 */
static b32 svg_name_char(u8 c) {
  return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
         (c >= '0' && c <= '9') || c == ':' || c == '-' || c == '_';
}

//
//
//

/**
 * @brief Match the local part of a qualified SVG name against a literal.
 *
 * @param name The qualified name bytes.
 * @param len The name length in bytes.
 * @param literal The null-terminated local name to match.
 *
 * @return True when the name after the last colon equals @p literal.
 */
static b32 svg_local_is(const u8 *name, u64 len, const cstr *literal) {
  u64 start = 0;
  for (u64 i = 0; i < len; i++) {
    if (name[i] == ':')
      start = i + 1;
  }

  u64 literal_len = strlen(literal);
  return len - start == literal_len &&
         memcmp(name + start, literal, literal_len) == 0;
}

//
//
//

/**
 * @brief Recognize an SVG document from its root element.
 *
 * @details Skips a UTF-8 byte order mark, XML processing instructions,
 * comments, and doctype declarations before inspecting the root tag.
 *
 * @param bytes The candidate bytes.
 * @param size The available byte count.
 *
 * @return True when the first element is a local svg element.
 */
static b32 svg_sniff_ok(const u8 *bytes, u64 size) {
  u64 pos = 0;
  if (size >= 3 && bytes[0] == 0xef && bytes[1] == 0xbb && bytes[2] == 0xbf)
    pos = 3;

  while (true) {
    while (pos < size && svg_space(bytes[pos]))
      pos++;
    if (pos + 1 >= size || bytes[pos] != '<')
      return false;

    u8 next = bytes[pos + 1];
    if (next == '?') {
      pos += 2;
      while (pos + 2 <= size && memcmp(bytes + pos, "?>", 2) != 0)
        pos++;

      if (pos + 2 > size)
        return false;

      pos += 2;
      continue;
    }

    if (next == '!') {
      if (pos + 4 <= size && memcmp(bytes + pos, "<!--", 4) == 0) {
        pos += 4;
        while (pos + 3 <= size && memcmp(bytes + pos, "-->", 3) != 0)
          pos++;

        if (pos + 3 > size)
          return false;

        pos += 3;
        continue;
      }
      if (pos + 9 <= size && memcmp(bytes + pos, "<!DOCTYPE", 9) == 0) {
        pos += 9;
        while (pos < size && bytes[pos] != '>')
          pos++;

        if (pos >= size)
          return false;

        pos++;
        continue;
      }

      return false;
    }

    break;
  }

  pos++;
  if (pos >= size || bytes[pos] == '/')
    return false;

  u64 start = pos;
  while (pos < size && svg_name_char(bytes[pos]))
    pos++;

  if (!svg_local_is(bytes + start, pos - start, "svg"))
    return false;

  if (pos < size &&
      !(svg_space(bytes[pos]) || bytes[pos] == '>' || bytes[pos] == '/'))
    return false;

  return true;
}

//
//
//

/**
 * @brief Validate a WBMP header and payload size.
 *
 * @details Parses both multi-byte fields, checks the pixel limit, and verifies
 * the payload length.
 *
 * @param bytes The candidate bytes.
 * @param size The available byte count.
 *
 * @return True when header type, dimensions, pixel limit, and payload fit.
 */
static b32 wbmp_header_ok(const u8 *bytes, u64 size) {
  if (size < 4 || bytes[0] != 0 || bytes[1] != 0)
    return false;

  u64 pos = 2;
  u32 fields[2] = {0, 0};
  for (int i = 0; i < 2; i++) {
    u64 value = 0;

    u32 count = 0;
    while (true) {
      if (pos >= size || count >= 5)
        return false;

      u8 byte = bytes[pos++];
      count++;
      value = (value << 7) | (u64)(byte & 0x7f);
      if (value > (u64)MOZZARELLA_MAX_PIXELS)
        return false;

      if ((byte & 0x80) == 0)
        break;
    }

    if (value == 0)
      return false;

    fields[i] = (u32)value;
  }

  if ((u64)fields[0] * (u64)fields[1] > (u64)MOZZARELLA_MAX_PIXELS)
    return false;

  u64 row_bytes = ((u64)fields[0] + 7u) / 8u;
  u64 payload = row_bytes * (u64)fields[1];
  return payload <= size - pos;
}

//
//
//

/**
 * @brief Check for a TGA footer at an exact position.
 *
 * @param bytes The candidate bytes.
 * @param size The available byte count.
 * @param pos The expected footer offset.
 *
 * @return True when a full TGA version 2 footer with magic starts at @p pos.
 */
static b32 tga_footer_at(const u8 *bytes, u64 size, u64 pos) {
  return size >= 26 && pos + 26 == size &&
         memcmp(bytes + pos + 8, tga_footer_magic, sizeof(tga_footer_magic)) ==
             0;
}

//
//
//

/**
 * @brief Check whether TGA payload data ends at an accepted boundary.
 *
 * @param bytes The candidate bytes.
 * @param size The available byte count.
 * @param pos The payload end offset.
 *
 * @return True at end of input or at a valid TGA footer.
 */
static b32 tga_payload_end_ok(const u8 *bytes, u64 size, u64 pos) {
  return pos == size || tga_footer_at(bytes, size, pos);
}

//
//
//

/**
 * @brief Validate a TGA colormap descriptor.
 *
 * @param bytes The first eighteen TGA header bytes.
 *
 * @return True when the colormap descriptor is consistent with the image type.
 */
static b32 tga_colormap_ok(const u8 *bytes) {
  u8 type = bytes[1];
  u16 first = (u16)bytes[3] | (u16)((u16)bytes[4] << 8);
  u16 length = (u16)bytes[5] | (u16)((u16)bytes[6] << 8);
  u8 bits = bytes[7];

  if (type == 0)
    return first == 0 && length == 0 && bits == 0;

  if (type != 1 || first != 0 || length == 0 || length > 256)
    return false;

  return bits == 15 || bits == 16 || bits == 24 || bits == 32;
}

//
//
//

/**
 * @brief Map a TGA image type and pixel depth to bytes per pixel.
 *
 * @param bytes The first eighteen TGA header bytes.
 * @param out Receives bytes per pixel.
 *
 * @return True for a supported depth, false otherwise.
 */
static b32 tga_bytes_per_pixel(const u8 *bytes, u32 *out) {
  u8 type = bytes[2];
  u8 depth = bytes[16];

  if ((type & 7u) == 1u || (type & 7u) == 3u) {
    if (depth != 8)
      return false;

    *out = 1;
    return true;
  }

  if (depth == 15 || depth == 16)
    *out = 2;
  else if (depth == 24)
    *out = 3;
  else if (depth == 32)
    *out = 4;
  else
    return false;

  return true;
}

//
//
//

/**
 * @brief Validate a TGA header and locate the payload end.
 *
 * @details Validates the image type, colormap, dimensions, and raster payload
 * bounds, including run-length packets.
 *
 * @param bytes The candidate bytes.
 * @param size The available byte count.
 *
 * @return True when the header, colormap, dimensions, and payload are valid.
 */
static b32 tga_header_ok(const u8 *bytes, u64 size) {
  if (size < 18)
    return false;

  u8 type = bytes[2];
  if (type != 1 && type != 2 && type != 3 && type != 9 && type != 10 &&
      type != 11)
    return false;

  if (!tga_colormap_ok(bytes))
    return false;

  u32 bpp = 0;
  if (!tga_bytes_per_pixel(bytes, &bpp))
    return false;

  u32 width = (u32)bytes[12] | ((u32)bytes[13] << 8);
  u32 height = (u32)bytes[14] | ((u32)bytes[15] << 8);
  if (width == 0 || height == 0 ||
      (u64)width * (u64)height > (u64)MOZZARELLA_MAX_PIXELS)
    return false;

  u32 cmap_entries = 0;
  if (bytes[1] == 1)
    cmap_entries = (u32)bytes[5] | ((u32)bytes[6] << 8);

  u64 cmap_bytes = (u64)cmap_entries * ((u64)bytes[7] + 7u) / 8u;
  u64 pos = 18u + (u64)bytes[0] + cmap_bytes;
  if (pos > size)
    return false;

  u64 pixels = (u64)width * (u64)height;
  if (type == 9 || type == 10 || type == 11) {
    u64 seen = 0;
    while (seen < pixels) {
      if (pos >= size)
        return false;

      u8 header = bytes[pos++];
      u64 count = (u64)(header & 0x7fu) + 1u;
      if (count > pixels - seen)
        return false;

      u64 need = (header & 0x80u) ? (u64)bpp : count * (u64)bpp;
      if (need > size - pos)
        return false;

      pos += need;
      seen += count;
    }

    return tga_payload_end_ok(bytes, size, pos);
  }

  u64 payload = pixels * (u64)bpp;
  if (payload > size - pos)
    return false;

  return tga_payload_end_ok(bytes, size, pos + payload);
}

//
//
//

/**
 * @brief Recognize a TGA image by footer or strict header.
 *
 * @param bytes The candidate bytes.
 * @param size The available byte count.
 *
 * @return True when a TGA footer or valid TGA header is present.
 */
static b32 tga_sniff_ok(const u8 *bytes, u64 size) {
  if (size >= 26 && tga_footer_at(bytes, size, size - 26))
    return true;

  return tga_header_ok(bytes, size);
}

//
//
//

/**
 * @brief Recognize a still AVIF ftyp box.
 *
 * @param bytes The candidate bytes.
 * @param size The available byte count.
 *
 * @return True for an avif major brand or an mif1 box compatible with avif,
 * excluding avis sequences.
 */
static b32 avif_sniff_ok(const u8 *bytes, u64 size) {
  if (size < 16u || memcmp(bytes + 4u, "ftyp", 4u) != 0)
    return false;

  u32 box_size = ((u32)bytes[0] << 24) | ((u32)bytes[1] << 16) |
                 ((u32)bytes[2] << 8) | (u32)bytes[3];
  if (box_size < 16u || (u64)box_size > size)
    return false;

  if (memcmp(bytes + 8u, "avis", 4u) == 0)
    return false;
  if (memcmp(bytes + 8u, "avif", 4u) == 0)
    return true;
  if (memcmp(bytes + 8u, "mif1", 4u) != 0)
    return false;

  b32 has_avif = false;
  for (u64 pos = 16u; pos + 4u <= (u64)box_size; pos += 4u) {
    if (memcmp(bytes + pos, "avis", 4u) == 0)
      return false;
    if (memcmp(bytes + pos, "avif", 4u) == 0)
      has_avif = true;
  }

  return has_avif;
}

//
//
//

/**
 * @brief Recognize a still HEIF ftyp box.
 *
 * @param bytes The candidate bytes.
 * @param size The available byte count.
 *
 * @return True for a heic or heix major brand or an mif1 box compatible with
 * either.
 */
static b32 heif_sniff_ok(const u8 *bytes, u64 size) {
  if (size < 16u || memcmp(bytes + 4u, "ftyp", 4u) != 0)
    return false;

  u32 box_size = ((u32)bytes[0] << 24) | ((u32)bytes[1] << 16) |
                 ((u32)bytes[2] << 8) | (u32)bytes[3];
  if (box_size < 16u || (u64)box_size > size)
    return false;

  if (memcmp(bytes + 8u, "heic", 4u) == 0 ||
      memcmp(bytes + 8u, "heix", 4u) == 0)
    return true;
  if (memcmp(bytes + 8u, "mif1", 4u) != 0)
    return false;

  for (u64 pos = 16u; pos + 4u <= (u64)box_size; pos += 4u)
    if (memcmp(bytes + pos, "heic", 4u) == 0 ||
        memcmp(bytes + pos, "heix", 4u) == 0)
      return true;

  return false;
}

//
//
//

/**
 * @brief Recognize a raw JPEG XL codestream or container.
 *
 * @param bytes The candidate bytes.
 * @param size The available byte count.
 *
 * @return True when a JPEG XL magic signature matches.
 */
static b32 jxl_sniff_ok(const u8 *bytes, u64 size) {
  if (size >= sizeof(jxl_magic) &&
      memcmp(bytes, jxl_magic, sizeof(jxl_magic)) == 0)
    return true;

  return size >= sizeof(jxl_container_magic) &&
         memcmp(bytes, jxl_container_magic, sizeof(jxl_container_magic)) == 0;
}

//
//
//

const mozzarella_codec_t *mozzarella_sniff(const u8 *bytes, u64 size) {
  if (!bytes || size == 0)
    return null;

  if (size >= sizeof(png_magic) &&
      memcmp(bytes, png_magic, sizeof(png_magic)) == 0)
    return &png_codec;

  if (jxl_sniff_ok(bytes, size))
    return &jxl_codec;

  if (avif_sniff_ok(bytes, size))
    return &avif_codec;

  if (heif_sniff_ok(bytes, size))
    return &heif_codec;

  if (size >= sizeof(gif87a_magic) &&
      (memcmp(bytes, gif87a_magic, sizeof(gif87a_magic)) == 0 ||
       memcmp(bytes, gif89a_magic, sizeof(gif89a_magic)) == 0))
    return &gif_codec;

  if (size >= sizeof(jpeg_magic) &&
      memcmp(bytes, jpeg_magic, sizeof(jpeg_magic)) == 0)
    return &jpeg_codec;

  if (size >= 12 &&
      memcmp(bytes, webp_riff_magic, sizeof(webp_riff_magic)) == 0 &&
      memcmp(bytes + 8, webp_tag_magic, sizeof(webp_tag_magic)) == 0)
    return &webp_codec;

  if (size >= sizeof(tiff_le_magic) &&
      (memcmp(bytes, tiff_le_magic, sizeof(tiff_le_magic)) == 0 ||
       memcmp(bytes, tiff_be_magic, sizeof(tiff_be_magic)) == 0))
    return &tiff_codec;

  if (size >= sizeof(bmp_magic) &&
      memcmp(bytes, bmp_magic, sizeof(bmp_magic)) == 0)
    return &bmp_codec;

  if (size >= sizeof(nie_magic) &&
      memcmp(bytes, nie_magic, sizeof(nie_magic)) == 0)
    return &nie_codec;

  if (qoi_sniff_ok(bytes, size))
    return &qoi_codec;

  if (pnm_sniff_ok(bytes, size))
    return &pnm_codec;

  if (pam_sniff_ok(bytes, size))
    return &pam_codec;

  if (ico_sniff_ok(bytes, size))
    return bytes[2] == 1 ? &ico_codec : &cur_codec;

  if (svg_sniff_ok(bytes, size))
    return &svg_codec;

  if (wbmp_header_ok(bytes, size))
    return &wbmp_codec;

  if (tga_sniff_ok(bytes, size))
    return &tga_codec;

  return null;
}
