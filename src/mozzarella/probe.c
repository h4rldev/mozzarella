/***********************************/

#include <string.h>

#include <htils/basictypes.h>
#include <htils/string.h>

#include <mozzarella/codecs.h>
#include <mozzarella/error.h>
#include <mozzarella/limits.h>
#include <mozzarella/probe.h>
#include <mozzarella/sniff.h>
#include <mozzarella/types.h>

/***********************************/

/**
 * @brief Read a big-endian 16-bit integer.
 *
 * @param bytes The two input bytes.
 *
 * @return The decoded value.
 */
static u16 probe_be16(const u8 *bytes) {
  return (u16)((u16)bytes[0] << 8) | (u16)bytes[1];
}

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
static u16 probe_le16(const u8 *bytes) {
  return (u16)bytes[0] | (u16)((u16)bytes[1] << 8);
}

//
//
//

/**
 * @brief Read a big-endian 32-bit integer.
 *
 * @param bytes The four input bytes.
 *
 * @return The decoded value.
 */
static u32 probe_be32(const u8 *bytes) {
  return ((u32)bytes[0] << 24) | ((u32)bytes[1] << 16) | ((u32)bytes[2] << 8) |
         (u32)bytes[3];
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
static u32 probe_le32(const u8 *bytes) {
  return (u32)bytes[0] | ((u32)bytes[1] << 8) | ((u32)bytes[2] << 16) |
         ((u32)bytes[3] << 24);
}

//
//
//

/**
 * @brief Extract EXIF orientation from a TIFF byte stream.
 *
 * @details Reads the first IFD within @p size and accepts one SHORT orientation
 * tag.
 *
 * @param bytes The TIFF header and directory bytes.
 * @param size The size of @p bytes in bytes.
 *
 * @return Orientation in 1 through 8, or 0 when absent or invalid.
 */
static u8 probe_tiff_orientation(const u8 *bytes, u64 size) {
  if (size < 8)
    return 0;

  b32 little = bytes[0] == 'I' && bytes[1] == 'I';
  b32 big = bytes[0] == 'M' && bytes[1] == 'M';
  if (!little && !big)
    return 0;

  u16 magic = little ? probe_le16(bytes + 2) : probe_be16(bytes + 2);
  if (magic != 42u)
    return 0;

  u32 ifd = little ? probe_le32(bytes + 4) : probe_be32(bytes + 4);
  if (ifd < 8u || (u64)ifd > size || size - (u64)ifd < 2u)
    return 0;

  u16 count = little ? probe_le16(bytes + ifd) : probe_be16(bytes + ifd);
  u64 entries = (u64)ifd + 2u;
  if ((u64)count * 12u > size - entries)
    return 0;

  for (u16 i = 0; i < count; i++) {
    const u8 *entry = bytes + entries + (u64)i * 12u;
    u16 tag = little ? probe_le16(entry) : probe_be16(entry);
    if (tag != 0x0112u)
      continue;

    u16 type = little ? probe_le16(entry + 2) : probe_be16(entry + 2);
    u32 count_value = little ? probe_le32(entry + 4) : probe_be32(entry + 4);
    if (type != 3u || count_value != 1u)
      return 0;

    u16 value = little ? probe_le16(entry + 8) : probe_be16(entry + 8);
    return value >= 1u && value <= 8u ? (u8)value : 0;
  }

  return 0;
}

//
//
//

/**
 * @brief Extract orientation from an EXIF payload or bare TIFF stream.
 *
 * @details Accepts an Exif prefix or a bare TIFF stream.
 *
 * @param bytes The candidate EXIF or TIFF bytes.
 * @param size The size of @p bytes in bytes.
 *
 * @return Orientation in 1 through 8, or 0 when absent or invalid.
 */
static u8 probe_exif_candidate(const u8 *bytes, u64 size) {
  if (!bytes || size < 8u)
    return 0;

  if (size >= 6u && memcmp(bytes, "Exif\0\0", 6) == 0)
    return probe_tiff_orientation(bytes + 6, size - 6);

  return probe_tiff_orientation(bytes, size);
}

//
//
//

u8 mozzarella_probe_exif_orientation(const u8 *bytes, u64 size) {
  u8 orientation = probe_exif_candidate(bytes, size);
  if (orientation != 0 || !bytes || size < 12u)
    return orientation;

  u32 offsets[4] = {4u, probe_be32(bytes), probe_le32(bytes),
                    probe_be32(bytes) + 4u};
  for (u32 i = 0; i < 4u; i++) {
    u64 offset = (u64)offsets[i];
    if (offset < 4u || offset > size || size - offset < 8u)
      continue;

    orientation = probe_exif_candidate(bytes + offset, size - offset);
    if (orientation != 0)
      return orientation;
  }

  return 0;
}

//
//
//

/**
 * @brief Find EXIF orientation in a JPEG APP1 segment.
 *
 * @details Scans marker segments until scan or end-of-image data and inspects
 * APP1 payloads for EXIF data.
 *
 * @param bytes The JPEG bytes.
 * @param size The size of @p bytes in bytes.
 *
 * @return Orientation in 1 through 8, or 0 when absent or invalid.
 */
static u8 probe_jpeg_orientation(const u8 *bytes, u64 size) {
  if (size < 4u || bytes[0] != 0xffu || bytes[1] != 0xd8u)
    return 0;

  u64 pos = 2u;
  while (pos <= size && size - pos > 1u) {
    if (bytes[pos] != 0xffu)
      return 0;

    while (pos < size && bytes[pos] == 0xffu)
      pos++;
    if (pos >= size)
      return 0;

    u8 marker = bytes[pos++];
    if (marker == 0xdau || marker == 0xd9u)
      return 0;
    if (marker == 0x01u || (marker >= 0xd0u && marker <= 0xd7u))
      continue;

    if (size - pos < 2u)
      return 0;

    u16 len = probe_be16(bytes + pos);
    if (len < 2u || (u64)len > size - pos)
      return 0;

    const u8 *payload = bytes + pos + 2u;
    u64 payload_size = (u64)len - 2u;
    if (marker == 0xe1u && payload_size >= 6u &&
        memcmp(payload, "Exif\0\0", 6) == 0)
      return probe_tiff_orientation(payload + 6u, payload_size - 6u);

    pos += len;
  }

  return 0;
}

//
//
//

/**
 * @brief Find EXIF orientation in a PNG eXIf chunk.
 *
 * @details Walks PNG chunks up to IEND and inspects eXIf payloads.
 *
 * @param bytes The PNG bytes.
 * @param size The size of @p bytes in bytes.
 *
 * @return Orientation in 1 through 8, or 0 when absent or invalid.
 */
static u8 probe_png_orientation(const u8 *bytes, u64 size) {
  u64 pos = 8u;
  while (pos <= size && size - pos >= 12u) {
    u32 len = probe_be32(bytes + pos);
    const u8 *type = bytes + pos + 4u;
    if ((u64)len > size - pos - 12u)
      return 0;

    if (memcmp(type, "eXIf", 4) == 0)
      return mozzarella_probe_exif_orientation(bytes + pos + 8u, (u64)len);

    if (memcmp(type, "IEND", 4) == 0)
      return 0;

    pos += 12u + (u64)len;
  }

  return 0;
}

//
//
//

/**
 * @brief Find EXIF orientation in a WebP EXIF chunk.
 *
 * @details Walks RIFF chunks within the declared container size and inspects
 * EXIF payloads.
 *
 * @param bytes The WebP bytes.
 * @param size The size of @p bytes in bytes.
 *
 * @return Orientation in 1 through 8, or 0 when absent or invalid.
 */
static u8 probe_webp_orientation(const u8 *bytes, u64 size) {
  if (size < 12u || memcmp(bytes, "RIFF", 4) != 0 ||
      memcmp(bytes + 8, "WEBP", 4) != 0)
    return 0;

  u32 riff_size = probe_le32(bytes + 4);
  if (riff_size < 4u || (u64)riff_size + 8u > size)
    return 0;

  u64 end = (u64)riff_size + 8u;
  u64 pos = 12u;
  while (pos <= end && end - pos >= 8u) {
    const u8 *chunk = bytes + pos;
    u32 len = probe_le32(chunk + 4);
    u64 data_pos = pos + 8u;
    if ((u64)len > end - data_pos)
      return 0;

    if (memcmp(chunk, "EXIF", 4) == 0)
      return mozzarella_probe_exif_orientation(bytes + data_pos, (u64)len);

    pos = data_pos + (u64)len;
    if ((len & 1u) != 0u) {
      if (pos >= end)
        return 0;

      pos++;
    }
  }

  return 0;
}

//
//
//

/**
 * @brief Select the format-specific orientation parser.
 *
 * @details Unsupported codecs report zero orientation.
 *
 * @param codec The sniffed codec name.
 * @param bytes The encoded bytes.
 * @param size The size of @p bytes in bytes.
 *
 * @return Orientation in 1 through 8, or 0 when unsupported or absent.
 */
static u8 probe_orientation(const cstr *codec, const u8 *bytes, u64 size) {
  if (strcmp(codec, "jpeg") == 0)
    return probe_jpeg_orientation(bytes, size);
  if (strcmp(codec, "png") == 0)
    return probe_png_orientation(bytes, size);
  if (strcmp(codec, "webp") == 0)
    return probe_webp_orientation(bytes, size);
  if (strcmp(codec, "tiff") == 0)
    return probe_tiff_orientation(bytes, size);

  return 0;
}

//
//
//

/**
 * @brief Call the codec-specific metadata probe.
 *
 * @param codec The sniffed codec descriptor.
 * @param bytes The encoded bytes.
 * @param size The size of @p bytes in bytes.
 * @param out Receives metadata.
 * @param err Optional error string, or null.
 *
 * @return True on success, false on invalid or unsupported input.
 */
static b32 probe_dispatch(const mozzarella_codec_t *codec, const u8 *bytes,
                          u64 size, mozzarella_metadata_t *out, string *err) {
  if (codec->decode == mozzarella_codec_png_decode)
    return mozzarella_codec_png_probe(bytes, size, out, err);
  if (codec->decode == mozzarella_codec_gif_decode)
    return mozzarella_codec_gif_probe(bytes, size, out, err);
  if (codec->decode == mozzarella_codec_avif_decode)
    return mozzarella_codec_avif_probe(bytes, size, out, err);
  if (codec->decode == mozzarella_codec_heif_decode)
    return mozzarella_codec_heif_probe(bytes, size, out, err);
  if (codec->decode == mozzarella_codec_jxl_decode)
    return mozzarella_codec_jxl_probe(bytes, size, out, err);
  if (codec->decode == mozzarella_codec_bmp_decode)
    return mozzarella_codec_bmp_probe(bytes, size, out, err);
  if (codec->decode == mozzarella_codec_wbmp_decode)
    return mozzarella_codec_wbmp_probe(bytes, size, out, err);
  if (codec->decode == mozzarella_codec_nie_decode)
    return mozzarella_codec_nie_probe(bytes, size, out, err);
  if (codec->decode == mozzarella_codec_tga_decode)
    return mozzarella_codec_tga_probe(bytes, size, out, err);
  if (codec->decode == mozzarella_codec_jpeg_decode)
    return mozzarella_codec_jpeg_probe(bytes, size, out, err);
  if (codec->decode == mozzarella_codec_webp_decode)
    return mozzarella_codec_webp_probe(bytes, size, out, err);
  if (codec->decode == mozzarella_codec_svg_decode)
    return mozzarella_codec_svg_probe(bytes, size, out, err);
  if (codec->decode == mozzarella_codec_ico_decode)
    return mozzarella_codec_ico_probe(bytes, size, out, err);
  if (codec->decode == mozzarella_codec_qoi_decode)
    return mozzarella_codec_qoi_probe(bytes, size, out, err);
  if (codec->decode == mozzarella_codec_pnm_decode)
    return mozzarella_codec_pnm_probe(bytes, size, out, err);
  if (codec->decode == mozzarella_codec_pam_decode)
    return mozzarella_codec_pam_probe(bytes, size, out, err);
  if (codec->decode == mozzarella_codec_tiff_decode)
    return mozzarella_codec_tiff_probe(bytes, size, out, err);

  mozzarella_error_set(err, "unsupported image format");
  return false;
}

//
//
//

b32 mozzarella_probe(const u8 *bytes, u64 size, mozzarella_metadata_t *out,
                     string *err) {
  if (!out) {
    mozzarella_error_set(err, "output metadata is null");
    return false;
  }

  *out = (mozzarella_metadata_t){0};

  if (!bytes) {
    mozzarella_error_set(err, "input bytes are null");
    return false;
  }

  if (size == 0) {
    mozzarella_error_set(err, "input is empty");
    return false;
  }

  const mozzarella_codec_t *codec = mozzarella_sniff(bytes, size);
  if (!codec) {
    mozzarella_error_set(err, "unrecognized image format");
    return false;
  }

  if (!probe_dispatch(codec, bytes, size, out, err)) {
    *out = (mozzarella_metadata_t){0};
    return false;
  }

  if (out->width == 0 || out->height == 0) {
    mozzarella_error_set(err, "invalid image dimensions");
    *out = (mozzarella_metadata_t){0};
    return false;
  }

  if ((u64)out->width * (u64)out->height > (u64)MOZZARELLA_MAX_PIXELS) {
    mozzarella_error_set(err, "image exceeds pixel limit");
    *out = (mozzarella_metadata_t){0};
    return false;
  }

  if (out->frame_count == 0) {
    mozzarella_error_set(err, "image has no frames");
    *out = (mozzarella_metadata_t){0};
    return false;
  }

  out->codec = codec->name;
  if (out->orientation == 0)
    out->orientation = probe_orientation(codec->name, bytes, size);

  return true;
}
