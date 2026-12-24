/***********************************/

#include <stdint.h>

#include <avif/avif.h>

#include <htils/arena.h>
#include <htils/basictypes.h>
#include <htils/string.h>

#include <mozzarella/codecs/avif.h>
#include <mozzarella/error.h>
#include <mozzarella/icc.h>
#include <mozzarella/limits.h>
#include <mozzarella/types.h>

/***********************************/

/**
 * @brief Create a libavif decoder with mozzarella limits.
 *
 * @details Limits decoded images to one frame and the mozzarella pixel limit.
 *
 * @param keep_exif Whether to retain EXIF metadata for probing.
 *
 * @return The decoder, or null on allocation failure.
 */
static avifDecoder *avif_decoder_new(b32 keep_exif) {
  avifDecoder *decoder = avifDecoderCreate();
  if (!decoder)
    return null;

  decoder->codecChoice = AVIF_CODEC_CHOICE_AUTO;
  decoder->imageSizeLimit = MOZZARELLA_MAX_PIXELS;
  decoder->imageDimensionLimit = MOZZARELLA_MAX_PIXELS;
  decoder->imageCountLimit = 1;
  decoder->ignoreExif = keep_exif ? AVIF_FALSE : AVIF_TRUE;
  decoder->ignoreXMP = AVIF_TRUE;
  return decoder;
}

//
//
//

/**
 * @brief Translate a libavif result into an error message.
 *
 * @param err Optional error string, or null.
 * @param result The libavif result to describe.
 */
static void avif_error_set(string *err, avifResult result) {
  if (result == AVIF_RESULT_OUT_OF_MEMORY)
    mozzarella_error_set(err, "out of memory");
  else
    mozzarella_error_set(err, "invalid AVIF data");
}

//
//
//

b32 mozzarella_codec_avif_decode(arena_t *arena, const u8 *bytes, u64 size,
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

  if (size > (u64)SIZE_MAX) {
    mozzarella_error_set(err, "input is too large");
    return false;
  }

  avifDecoder *decoder = avif_decoder_new(false);
  if (!decoder) {
    mozzarella_error_set(err, "out of memory");
    return false;
  }

  b32 ok = false;
  avifResult result = avifDecoderSetIOMemory(decoder, bytes, (size_t)size);
  if (result == AVIF_RESULT_OK)
    result = avifDecoderParse(decoder);
  if (result != AVIF_RESULT_OK) {
    avif_error_set(err, result);
    goto cleanup;
  }

  if (!decoder->image || decoder->image->width == 0 ||
      decoder->image->height == 0) {
    mozzarella_error_set(err, "invalid AVIF dimensions");
    goto cleanup;
  }

  u32 width = decoder->image->width;
  u32 height = decoder->image->height;
  if (!mozzarella_image_prepare(arena, width, height, out, err))
    goto cleanup;

  result = avifDecoderNextImage(decoder);
  if (result != AVIF_RESULT_OK) {
    avif_error_set(err, result);
    goto cleanup;
  }

  if (!decoder->image || decoder->image->width != width ||
      decoder->image->height != height) {
    mozzarella_error_set(err, "invalid AVIF dimensions");
    goto cleanup;
  }

  avifRGBImage rgb;
  avifRGBImageSetDefaults(&rgb, decoder->image);
  rgb.depth = 8;
  rgb.format = AVIF_RGB_FORMAT_RGBA;
  rgb.pixels = out->pixels;
  rgb.rowBytes = width * 4u;
  rgb.alphaPremultiplied = AVIF_FALSE;

  result = avifImageYUVToRGB(decoder->image, &rgb);
  if (result != AVIF_RESULT_OK) {
    avif_error_set(err, result);
    goto cleanup;
  }

  if (decoder->image->icc.size > 0 &&
      decoder->image->icc.size <= (size_t)MOZZARELLA_ICC_MAX_BYTES)
    (void)mozzarella_icc_apply(out, decoder->image->icc.data,
                               decoder->image->icc.size, null);

  ok = true;

cleanup:
  avifDecoderDestroy(decoder);
  if (!ok)
    *out = (mozzarella_image_t){0};

  return ok;
}

b32 mozzarella_codec_avif_probe(const u8 *bytes, u64 size,
                                mozzarella_metadata_t *out, string *err) {
  if (!bytes) {
    mozzarella_error_set(err, "input bytes are null");
    return false;
  }

  if (size == 0) {
    mozzarella_error_set(err, "input is empty");
    return false;
  }

  if (size > (u64)SIZE_MAX) {
    mozzarella_error_set(err, "input is too large");
    return false;
  }

  avifDecoder *decoder = avif_decoder_new(true);
  if (!decoder) {
    mozzarella_error_set(err, "out of memory");
    return false;
  }

  b32 ok = false;
  avifResult result = avifDecoderSetIOMemory(decoder, bytes, (size_t)size);
  if (result == AVIF_RESULT_OK)
    result = avifDecoderParse(decoder);
  if (result != AVIF_RESULT_OK) {
    avif_error_set(err, result);
    goto cleanup;
  }

  if (!decoder->image || decoder->image->width == 0 ||
      decoder->image->height == 0) {
    mozzarella_error_set(err, "invalid AVIF dimensions");
    goto cleanup;
  }

  out->width = decoder->image->width;
  out->height = decoder->image->height;
  out->frame_count = 1;
  out->loop_count = 1;
  if (decoder->image->exif.size > 0u) {
    size_t offset = 0;
    if (avifGetExifOrientationOffset(decoder->image->exif.data,
                                     decoder->image->exif.size,
                                     &offset) == AVIF_RESULT_OK &&
        offset < decoder->image->exif.size) {
      u8 orientation = decoder->image->exif.data[offset];
      if (orientation >= 1u && orientation <= 8u)
        out->orientation = orientation;
    }
  }
  ok = true;

cleanup:
  avifDecoderDestroy(decoder);
  return ok;
}
