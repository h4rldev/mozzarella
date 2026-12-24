/***********************************/

#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <tiffio.h>

#include <htils/arena.h>
#include <htils/basictypes.h>
#include <htils/string.h>

#include <mozzarella/codecs/tiff.h>
#include <mozzarella/error.h>
#include <mozzarella/limits.h>
#include <mozzarella/types.h>

/***********************************/

#define MOZZARELLA_TIFF_MAX_ALLOC MiB(512)

typedef struct tiff_source {
  const u8 *bytes;
  u64 size;
  u64 pos;
  b32 failed;
} tiff_source_t;

//
//
//

typedef enum tiff_kind {
  TIFF_KIND_GRAY,
  TIFF_KIND_PALETTE,
  TIFF_KIND_RGB,
} tiff_kind_t;

//
//
//

typedef enum tiff_alpha {
  TIFF_ALPHA_NONE,
  TIFF_ALPHA_UNASSOCIATED,
  TIFF_ALPHA_ASSOCIATED,
} tiff_alpha_t;

//
//
//

typedef struct tiff_plan {
  tiff_kind_t kind;
  tiff_alpha_t alpha;
  u16 bits;
  u16 samples;
  b32 invert;
  u16 *red;
  u16 *green;
  u16 *blue;
} tiff_plan_t;

//
//
//

/**
 * @brief Read callback for the in-memory TIFF source.
 *
 * @param handle The in-memory source handle.
 * @param dst Destination buffer.
 * @param size Maximum bytes to read.
 *
 * @return The number of bytes read, possibly zero at end of input.
 */
static tmsize_t tiff_read(thandle_t handle, void *dst, tmsize_t size) {
  tiff_source_t *src = handle;
  if (size <= 0 || src->pos >= src->size)
    return 0;

  u64 avail = src->size - src->pos;
  u64 count = (u64)size < avail ? (u64)size : avail;
  memcpy(dst, src->bytes + src->pos, (size_t)count);

  src->pos += count;
  return (tmsize_t)count;
}

//
//
//

/**
 * @brief Reject writes to the read-only in-memory TIFF source.
 *
 * @param handle Unused source handle.
 * @param src Unused source buffer.
 * @param size Unused byte count.
 *
 * @return Always zero.
 */
static tmsize_t tiff_write(thandle_t handle, void *src, tmsize_t size) {
  (void)handle;
  (void)src;
  (void)size;
  return 0;
}

//
//
//

/**
 * @brief Seek callback for the in-memory TIFF source.
 *
 * @param handle The in-memory source handle.
 * @param offset The offset to seek by.
 * @param whence One of SEEK_SET, SEEK_CUR, or SEEK_END.
 *
 * @return The new offset, or @c -1 on an invalid seek.
 */
static toff_t tiff_seek(thandle_t handle, toff_t offset, int whence) {
  tiff_source_t *src = handle;
  u64 base = 0;
  if (whence == SEEK_SET)
    base = 0;
  else if (whence == SEEK_CUR)
    base = src->pos;
  else if (whence == SEEK_END)
    base = src->size;
  else
    return (toff_t)-1;

  if (base > src->size)
    return (toff_t)-1;

  if (offset > (toff_t)INT64_MAX) {
    u64 back = (u64)0 - offset;
    if (back > base)
      return (toff_t)-1;

    src->pos = base - back;
  } else {
    if (offset > src->size - base)
      return (toff_t)-1;

    src->pos = base + offset;
  }

  return (toff_t)src->pos;
}

//
//
//

/**
 * @brief Close callback for the in-memory TIFF source.
 *
 * @param handle Unused source handle.
 *
 * @return Zero.
 */
static int tiff_close(thandle_t handle) {
  (void)handle;
  return 0;
}

//
//
//

/**
 * @brief Size callback for the in-memory TIFF source.
 *
 * @param handle The in-memory source handle.
 *
 * @return The source size in bytes.
 */
static toff_t tiff_size(thandle_t handle) {
  return ((tiff_source_t *)handle)->size;
}

//
//
//

/**
 * @brief Record a libtiff error without printing it.
 *
 * @param tif Unused TIFF handle.
 * @param data The in-memory source handle.
 * @param module Unused module name.
 * @param fmt Unused format string.
 * @param args Unused format arguments.
 *
 * @return Always one.
 */
static int tiff_error_handler(TIFF *tif, void *data, const cstr *module,
                              const cstr *fmt, va_list args) {
  (void)tif;
  (void)module;
  (void)fmt;
  (void)args;
  ((tiff_source_t *)data)->failed = true;
  return 1;
}

//
//
//

/**
 * @brief Suppress libtiff warnings.
 *
 * @param tif Unused TIFF handle.
 * @param data Unused source handle.
 * @param module Unused module name.
 * @param fmt Unused format string.
 * @param args Unused format arguments.
 *
 * @return Always one.
 */
static int tiff_warning_handler(TIFF *tif, void *data, const cstr *module,
                                const cstr *fmt, va_list args) {
  (void)tif;
  (void)data;
  (void)module;
  (void)fmt;
  (void)args;
  return 1;
}

//
//
//

/**
 * @brief Classify TIFF extra samples as associated or unassociated alpha.
 *
 * @details Accepts no alpha, a single unassociated alpha sample, or a single
 * associated alpha extra sample; other extra-sample layouts are rejected.
 *
 * @param samples Samples per pixel.
 * @param color_samples Color samples per pixel.
 * @param extra_count Number of extra samples.
 * @param extra Extra sample values, or null when absent.
 * @param out Receives the alpha mode.
 *
 * @return True when the sample layout is supported.
 */
static b32 tiff_alpha_select(u16 samples, u16 color_samples, u16 extra_count,
                             const u16 *extra, tiff_alpha_t *out) {
  if (samples == color_samples) {
    if (extra_count != 0)
      return false;

    *out = TIFF_ALPHA_NONE;
    return true;
  }

  if (samples != color_samples + 1u)
    return false;

  if (extra_count == 0) {
    *out = TIFF_ALPHA_UNASSOCIATED;
    return true;
  }

  if (extra_count != 1u || !extra)
    return false;

  if (extra[0] == EXTRASAMPLE_ASSOCALPHA) {
    *out = TIFF_ALPHA_ASSOCIATED;
    return true;
  }

  if (extra[0] == EXTRASAMPLE_UNASSALPHA ||
      extra[0] == EXTRASAMPLE_UNSPECIFIED) {
    *out = TIFF_ALPHA_UNASSOCIATED;
    return true;
  }

  return false;
}

//
//
//

/**
 * @brief Build a validated TIFF row conversion plan.
 *
 * @details Reads and validates tag layout, photometric interpretation, bit
 * depth, samples, palette, and alpha mode.
 *
 * @param tif The open libtiff handle.
 * @param plan Receives the conversion plan.
 * @param err Optional error string, or null.
 *
 * @return True when the TIFF format is supported, false otherwise.
 */
static b32 tiff_plan_build(TIFF *tif, tiff_plan_t *plan, string *err) {
  u16 bits = 0;
  u16 samples = 0;
  u16 planar = 0;
  u16 photo = 0;
  u16 extra_count = 0;
  u16 *extra = null;

  TIFFGetFieldDefaulted(tif, TIFFTAG_BITSPERSAMPLE, &bits);
  TIFFGetFieldDefaulted(tif, TIFFTAG_SAMPLESPERPIXEL, &samples);
  TIFFGetFieldDefaulted(tif, TIFFTAG_PLANARCONFIG, &planar);
  TIFFGetFieldDefaulted(tif, TIFFTAG_EXTRASAMPLES, &extra_count, &extra);
  if (!TIFFGetField(tif, TIFFTAG_PHOTOMETRIC, &photo)) {
    mozzarella_error_set(err, "missing TIFF photometric tag");
    return false;
  }

  if (planar != PLANARCONFIG_CONTIG) {
    mozzarella_error_set(err, "unsupported TIFF planar layout");
    return false;
  }

  *plan = (tiff_plan_t){
      .bits = bits,
      .samples = samples,
  };

  if (photo == PHOTOMETRIC_MINISBLACK || photo == PHOTOMETRIC_MINISWHITE) {
    plan->kind = TIFF_KIND_GRAY;
    plan->invert = photo == PHOTOMETRIC_MINISWHITE;
    if (bits != 1 && bits != 2 && bits != 4 && bits != 8 && bits != 16) {
      mozzarella_error_set(err, "unsupported TIFF grayscale depth");
      return false;
    }

    if (samples == 1 && extra_count != 0) {
      mozzarella_error_set(err, "invalid TIFF alpha samples");
      return false;
    }

    if (samples == 2 && bits != 8 && bits != 16) {
      mozzarella_error_set(err, "unsupported TIFF grayscale alpha depth");
      return false;
    }

    if (!tiff_alpha_select(samples, 1, extra_count, extra, &plan->alpha)) {
      mozzarella_error_set(err, "unsupported TIFF grayscale samples");
      return false;
    }

    return true;
  }

  if (photo == PHOTOMETRIC_PALETTE) {
    plan->kind = TIFF_KIND_PALETTE;
    if (samples != 1 || extra_count != 0 ||
        (bits != 1 && bits != 2 && bits != 4 && bits != 8)) {
      mozzarella_error_set(err, "unsupported TIFF palette format");
      return false;
    }

    if (!TIFFGetField(tif, TIFFTAG_COLORMAP, &plan->red, &plan->green,
                      &plan->blue) ||
        !plan->red || !plan->green || !plan->blue) {
      mozzarella_error_set(err, "missing TIFF colormap");
      return false;
    }

    return true;
  }

  if (photo == PHOTOMETRIC_RGB) {
    plan->kind = TIFF_KIND_RGB;
    if (bits != 8 && bits != 16) {
      mozzarella_error_set(err, "unsupported TIFF RGB depth");
      return false;
    }

    if (!tiff_alpha_select(samples, 3, extra_count, extra, &plan->alpha)) {
      mozzarella_error_set(err, "unsupported TIFF RGB samples");
      return false;
    }

    return true;
  }

  mozzarella_error_set(err, "unsupported TIFF photometric");
  return false;
}

//
//
//

/**
 * @brief Convert an 8-bit associated-alpha color to straight alpha.
 *
 * @param color The premultiplied color sample.
 * @param alpha The alpha sample.
 *
 * @return The straight 8-bit color sample.
 */
static u8 tiff_unpremultiply8(u32 color, u32 alpha) {
  if (alpha == 0)
    return 0;

  u32 value = (color * 255u + alpha / 2u) / alpha;
  return (u8)(value > 255u ? 255u : value);
}

//
//
//

/**
 * @brief Convert a 16-bit associated-alpha color to an 8-bit straight sample.
 *
 * @param color The premultiplied color sample.
 * @param alpha The alpha sample.
 *
 * @return The straight 8-bit color sample.
 */
static u8 tiff_unpremultiply16(u32 color, u32 alpha) {
  if (alpha == 0)
    return 0;

  u64 value = ((u64)color * 65535u + alpha / 2u) / alpha;
  if (value > 65535u)
    value = 65535u;

  return (u8)(value >> 8);
}

//
//
//

/**
 * @brief Convert a TIFF grayscale sample to 8 bits.
 *
 * @param sample The raw grayscale sample.
 * @param plan The conversion plan.
 *
 * @return The 8-bit grayscale value.
 */
static u8 tiff_gray8(u32 sample, const tiff_plan_t *plan) {
  if (plan->bits == 8)
    return (u8)sample;
  if (plan->bits == 16)
    return (u8)(sample >> 8);

  u32 max = (1u << plan->bits) - 1u;
  return (u8)((sample * 255u + max / 2u) / max);
}

//
//
//

/**
 * @brief Extract a packed palette index from a TIFF row.
 *
 * @param row The packed row bytes.
 * @param x Zero-based pixel column.
 * @param bits Bits per index.
 *
 * @return The extracted index.
 */
static u32 tiff_packed_sample(const u8 *row, u32 x, u16 bits) {
  u32 bit = x * bits;
  u32 mask = (1u << bits) - 1u;
  return ((u32)row[bit >> 3] >> (8u - bits - (bit & 7u))) & mask;
}

//
//
//

/**
 * @brief Convert a grayscale TIFF row to RGBA8.
 *
 * @details Handles packed and full-width samples, optional alpha, associated
 * alpha unpremultiplication, and photometric inversion.
 *
 * @param plan The conversion plan.
 * @param src The source row bytes.
 * @param dst The destination RGBA8 row.
 * @param width Row width in pixels.
 */
static void tiff_row_gray(const tiff_plan_t *plan, const u8 *src, u8 *dst,
                          u32 width) {
  if (plan->samples == 2 && plan->bits == 16) {
    const u16 *row = (const u16 *)(const void *)src;
    for (u32 x = 0; x < width; x++) {
      u32 sample = row[x * 2u];
      u32 alpha = row[x * 2u + 1u];
      u8 g;

      if (plan->alpha == TIFF_ALPHA_ASSOCIATED)
        g = tiff_unpremultiply16(sample, alpha);
      else
        g = tiff_gray8(sample, plan);

      if (plan->invert)
        g = (u8)(255u - g);

      dst[0] = g;
      dst[1] = g;
      dst[2] = g;
      dst[3] = (u8)(alpha >> 8);
      dst += 4;
    }

    return;
  }

  for (u32 x = 0; x < width; x++) {
    u32 sample;
    u32 alpha = 255;
    if (plan->samples == 2) {
      sample = src[x * 2u];
      alpha = src[x * 2u + 1u];
    } else if (plan->bits == 8)
      sample = src[x];
    else if (plan->bits == 16)
      sample = ((const u16 *)(const void *)src)[x];
    else
      sample = tiff_packed_sample(src, x, plan->bits);

    u8 g = tiff_gray8(sample, plan);
    if (plan->alpha == TIFF_ALPHA_ASSOCIATED)
      g = tiff_unpremultiply8(g, alpha);
    if (plan->invert)
      g = (u8)(255u - g);

    dst[0] = g;
    dst[1] = g;
    dst[2] = g;
    dst[3] = (u8)alpha;
    dst += 4;
  }
}

//
//
//

/**
 * @brief Convert a palette-index TIFF row to opaque RGBA8.
 *
 * @details Expands packed 1, 2, 4, or 8-bit indices through the 16-bit colormap
 * and forces alpha to 255.
 *
 * @param plan The conversion plan with the colormap.
 * @param src The source row bytes.
 * @param dst The destination RGBA8 row.
 * @param width Row width in pixels.
 */
static void tiff_row_palette(const tiff_plan_t *plan, const u8 *src, u8 *dst,
                             u32 width) {
  for (u32 x = 0; x < width; x++) {
    u32 index =
        plan->bits == 8 ? src[x] : tiff_packed_sample(src, x, plan->bits);

    dst[0] = (u8)(plan->red[index] >> 8);
    dst[1] = (u8)(plan->green[index] >> 8);
    dst[2] = (u8)(plan->blue[index] >> 8);
    dst[3] = 255;
    dst += 4;
  }
}

//
//
//

/**
 * @brief Convert an RGB TIFF row to RGBA8.
 *
 * @details Handles 8-bit and 16-bit samples and associated alpha.
 *
 * @param plan The conversion plan.
 * @param src The source row bytes.
 * @param dst The destination RGBA8 row.
 * @param width Row width in pixels.
 */
static void tiff_row_rgb(const tiff_plan_t *plan, const u8 *src, u8 *dst,
                         u32 width) {
  if (plan->bits == 16) {
    const u16 *row = (const u16 *)(const void *)src;
    for (u32 x = 0; x < width; x++) {
      u32 r = row[x * plan->samples];
      u32 g = row[x * plan->samples + 1u];
      u32 b = row[x * plan->samples + 2u];
      u32 a = plan->samples == 4 ? row[x * plan->samples + 3u] : 65535u;

      if (plan->alpha == TIFF_ALPHA_ASSOCIATED) {
        dst[0] = tiff_unpremultiply16(r, a);
        dst[1] = tiff_unpremultiply16(g, a);
        dst[2] = tiff_unpremultiply16(b, a);
      } else {
        dst[0] = (u8)(r >> 8);
        dst[1] = (u8)(g >> 8);
        dst[2] = (u8)(b >> 8);
      }

      dst[3] = plan->samples == 4 ? (u8)(a >> 8) : 255;
      dst += 4;
    }

    return;
  }

  for (u32 x = 0; x < width; x++) {
    const u8 *pixel = src + (u64)x * plan->samples;
    u8 r = pixel[0];
    u8 g = pixel[1];
    u8 b = pixel[2];
    u8 a = plan->samples == 4 ? pixel[3] : 255;

    if (plan->alpha == TIFF_ALPHA_ASSOCIATED) {
      r = tiff_unpremultiply8(r, a);
      g = tiff_unpremultiply8(g, a);
      b = tiff_unpremultiply8(b, a);
    }

    dst[0] = r;
    dst[1] = g;
    dst[2] = b;
    dst[3] = a;
    dst += 4;
  }
}

//
//
//

/**
 * @brief Convert one TIFF row using the plan kind.
 *
 * @param plan The conversion plan.
 * @param src The source row bytes.
 * @param dst The destination RGBA8 row.
 * @param width Row width in pixels.
 */
static void tiff_convert_row(const tiff_plan_t *plan, const u8 *src, u8 *dst,
                             u32 width) {
  if (plan->kind == TIFF_KIND_GRAY)
    tiff_row_gray(plan, src, dst, width);
  else if (plan->kind == TIFF_KIND_PALETTE)
    tiff_row_palette(plan, src, dst, width);
  else
    tiff_row_rgb(plan, src, dst, width);
}

//
//
//

/**
 * @brief Read a TIFF probe 16-bit integer in the selected byte order.
 *
 * @param bytes The two input bytes.
 * @param little Whether the byte order is little-endian.
 *
 * @return The decoded value.
 */
static u16 tiff_probe_rd16(const u8 *bytes, b32 little) {
  return little ? (u16)((u16)bytes[0] | ((u16)bytes[1] << 8))
                : (u16)(((u16)bytes[0] << 8) | (u16)bytes[1]);
}

//
//
//

/**
 * @brief Read a TIFF probe 32-bit integer in the selected byte order.
 *
 * @param bytes The four input bytes.
 * @param little Whether the byte order is little-endian.
 *
 * @return The decoded value.
 */
static u32 tiff_probe_rd32(const u8 *bytes, b32 little) {
  if (little) {
    return (u32)bytes[0] | ((u32)bytes[1] << 8) | ((u32)bytes[2] << 16) |
           ((u32)bytes[3] << 24);
  }

  return ((u32)bytes[0] << 24) | ((u32)bytes[1] << 16) | ((u32)bytes[2] << 8) |
         (u32)bytes[3];
}

//
//
//

/**
 * @brief Decode a TIFF width or height IFD entry.
 *
 * @param entry The twelve-byte IFD entry.
 * @param little Whether the byte order is little-endian.
 * @param out Receives the dimension value.
 *
 * @return True for a single SHORT or LONG value.
 */
static b32 tiff_probe_dimension(const u8 *entry, b32 little, u32 *out) {
  u16 type = tiff_probe_rd16(entry + 2u, little);
  u32 count = tiff_probe_rd32(entry + 4u, little);
  if (count != 1u)
    return false;

  if (type == 3u) {
    *out = tiff_probe_rd16(entry + 8u, little);
    return true;
  }

  if (type == 4u) {
    *out = tiff_probe_rd32(entry + 8u, little);
    return true;
  }

  return false;
}

//
//
//

b32 mozzarella_codec_tiff_decode(arena_t *arena, const u8 *bytes, u64 size,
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
    mozzarella_error_set(err, "input is empty");
    return false;
  }

  tiff_source_t source = {.bytes = bytes, .size = size};
  TIFFOpenOptions *options = TIFFOpenOptionsAlloc();
  if (!options) {
    mozzarella_error_set(err, "out of memory");
    return false;
  }

  TIFFOpenOptionsSetMaxSingleMemAlloc(options,
                                      (tmsize_t)MOZZARELLA_TIFF_MAX_ALLOC);
  TIFFOpenOptionsSetMaxCumulatedMemAlloc(options,
                                         (tmsize_t)MOZZARELLA_TIFF_MAX_ALLOC);
  TIFFOpenOptionsSetWarnAboutUnknownTags(options, 0);
  TIFFOpenOptionsSetErrorHandlerExtR(options, tiff_error_handler, &source);
  TIFFOpenOptionsSetWarningHandlerExtR(options, tiff_warning_handler, &source);

  TIFF *tif = TIFFClientOpenExt("memory", "r", (thandle_t)&source, tiff_read,
                                tiff_write, tiff_seek, tiff_close, tiff_size,
                                null, null, options);
  TIFFOpenOptionsFree(options);
  if (!tif) {
    mozzarella_error_set(err, "invalid TIFF header");
    return false;
  }

  b32 ok = false;
  arena_t *scratch = null;

  if (source.failed) {
    mozzarella_error_set(err, "invalid TIFF header");
    goto cleanup;
  }

  if (TIFFIsTiled(tif)) {
    mozzarella_error_set(err, "tiled TIFF is unsupported");
    goto cleanup;
  }

  u32 width = 0;
  u32 height = 0;
  if (!TIFFGetField(tif, TIFFTAG_IMAGEWIDTH, &width) ||
      !TIFFGetField(tif, TIFFTAG_IMAGELENGTH, &height) || source.failed) {
    mozzarella_error_set(err, "invalid TIFF dimensions");
    goto cleanup;
  }

  tiff_plan_t plan = {0};
  if (!tiff_plan_build(tif, &plan, err))
    goto cleanup;

  if (!mozzarella_image_prepare(arena, width, height, out, err))
    goto cleanup;

  tmsize_t scanline_size = TIFFScanlineSize(tif);
  if (scanline_size <= 0 || (u64)scanline_size > MOZZARELLA_TIFF_MAX_ALLOC ||
      source.failed) {
    mozzarella_error_set(err, "invalid TIFF scanline size");
    goto cleanup;
  }

  scratch = arena_new((u64)scanline_size + KiB(4), KiB(4));
  u8 *scanline = arena_alloc(scratch, u8, (u64)scanline_size);

  for (u32 y = 0; y < height; y++) {
    if (TIFFReadScanline(tif, scanline, y, 0) < 0 || source.failed) {
      mozzarella_error_set(err, "invalid TIFF data");
      goto cleanup;
    }

    u8 *dst = out->pixels + (u64)y * (u64)width * 4u;
    tiff_convert_row(&plan, scanline, dst, width);
  }

  ok = true;

cleanup:
  if (scratch)
    arena_free(scratch);

  TIFFClose(tif);
  if (!ok)
    *out = (mozzarella_image_t){0};

  return ok;
}

b32 mozzarella_codec_tiff_probe(const u8 *bytes, u64 size,
                                mozzarella_metadata_t *out, string *err) {
  if (!bytes) {
    mozzarella_error_set(err, "input bytes are null");
    return false;
  }

  if (size == 0) {
    mozzarella_error_set(err, "input is empty");
    return false;
  }

  if (size < 8u) {
    mozzarella_error_set(err, "truncated TIFF header");
    return false;
  }

  b32 little = bytes[0] == 'I' && bytes[1] == 'I';
  b32 big = bytes[0] == 'M' && bytes[1] == 'M';
  if (!little && !big) {
    mozzarella_error_set(err, "invalid TIFF byte order");
    return false;
  }

  if (tiff_probe_rd16(bytes + 2u, little) != 42u) {
    mozzarella_error_set(err, "invalid TIFF magic");
    return false;
  }

  u32 ifd = tiff_probe_rd32(bytes + 4u, little);
  if (ifd < 8u || (u64)ifd > size || size - (u64)ifd < 2u) {
    mozzarella_error_set(err, "invalid TIFF directory offset");
    return false;
  }

  u16 count = tiff_probe_rd16(bytes + ifd, little);
  u64 entries = (u64)ifd + 2u;
  if ((u64)count * 12u > size - entries) {
    mozzarella_error_set(err, "truncated TIFF directory");
    return false;
  }

  b32 have_width = false;
  b32 have_height = false;
  u32 width = 0;
  u32 height = 0;
  for (u16 i = 0; i < count; i++) {
    const u8 *entry = bytes + entries + (u64)i * 12u;
    u16 tag = tiff_probe_rd16(entry, little);
    if (tag == 256u) {
      if (!tiff_probe_dimension(entry, little, &width)) {
        mozzarella_error_set(err, "invalid TIFF width");
        return false;
      }

      have_width = true;
    } else if (tag == 257u) {
      if (!tiff_probe_dimension(entry, little, &height)) {
        mozzarella_error_set(err, "invalid TIFF height");
        return false;
      }

      have_height = true;
    }
  }

  if (!have_width || !have_height || width == 0 || height == 0) {
    mozzarella_error_set(err, "invalid TIFF dimensions");
    return false;
  }

  out->width = width;
  out->height = height;
  out->frame_count = 1;
  out->loop_count = 1;
  return true;
}
