/***********************************/

#include <stdint.h>

#include <jxl/decode.h>

#include <htils/arena.h>
#include <htils/basictypes.h>
#include <htils/string.h>

#include <mozzarella/codecs/jxl.h>
#include <mozzarella/error.h>
#include <mozzarella/icc.h>
#include <mozzarella/limits.h>
#include <mozzarella/types.h>

/***********************************/

/**
 * @brief Translate a libjxl decoder status into an error message.
 *
 * @param err Optional error string, or null.
 * @param status The libjxl status to describe.
 */
static void jxl_error_set(string *err, JxlDecoderStatus status) {
  if (status == JXL_DEC_NEED_MORE_INPUT)
    mozzarella_error_set(err, "truncated JPEG XL data");
  else
    mozzarella_error_set(err, "invalid JPEG XL data");
}

//
//
//

/**
 * @brief Create a libjxl decoder configured for still-image decoding.
 *
 * @details Keeps the encoded orientation and closes the input after setting it.
 *
 * @param bytes The encoded JPEG XL bytes.
 * @param size The size of @p bytes in bytes.
 * @param events The libjxl event mask to subscribe to.
 * @param decode Whether alpha premultiplication should be undone.
 * @param err Optional error string, or null.
 *
 * @return The configured decoder, or null on failure.
 */
static JxlDecoder *jxl_decoder_new(const u8 *bytes, u64 size, int events,
                                   b32 decode, string *err) {
  JxlDecoder *decoder = JxlDecoderCreate(null);
  if (!decoder) {
    mozzarella_error_set(err, "out of memory");
    return null;
  }

  JxlDecoderStatus status = JxlDecoderSubscribeEvents(decoder, events);
  if (status != JXL_DEC_SUCCESS)
    goto fail;

  status = JxlDecoderSetKeepOrientation(decoder, JXL_TRUE);
  if (status != JXL_DEC_SUCCESS)
    goto fail;

  if (decode) {
    status = JxlDecoderSetUnpremultiplyAlpha(decoder, JXL_TRUE);
    if (status != JXL_DEC_SUCCESS)
      goto fail;
  }

  status = JxlDecoderSetInput(decoder, bytes, (size_t)size);
  if (status != JXL_DEC_SUCCESS)
    goto fail;

  JxlDecoderCloseInput(decoder);
  return decoder;

fail:
  jxl_error_set(err, status);
  JxlDecoderDestroy(decoder);
  return null;
}

//
//
//

/**
 * @brief Validate JPEG XL dimensions and still-image constraints.
 *
 * @details Rejects zero dimensions, images above the pixel limit, and animated
 * inputs.
 *
 * @param info The decoded basic info.
 * @param err Optional error string, or null.
 *
 * @return True when dimensions are valid and the image is not animated.
 */
static b32 jxl_basic_ok(const JxlBasicInfo *info, string *err) {
  if (info->xsize == 0 || info->ysize == 0) {
    mozzarella_error_set(err, "invalid JPEG XL dimensions");
    return false;
  }

  if ((u64)info->xsize * (u64)info->ysize > (u64)MOZZARELLA_MAX_PIXELS) {
    mozzarella_error_set(err, "image exceeds pixel limit");
    return false;
  }

  if (info->have_animation) {
    mozzarella_error_set(err, "animated JPEG XL is unsupported");
    return false;
  }

  return true;
}

//
//
//

/**
 * @brief Validate a JPEG XL input buffer.
 *
 * @param bytes The encoded bytes.
 * @param size The size of @p bytes in bytes.
 * @param err Optional error string, or null.
 *
 * @return True when the buffer is non-null, non-empty, and within size limits.
 */
static b32 jxl_input_ok(const u8 *bytes, u64 size, string *err) {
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

  return true;
}

//
//
//

b32 mozzarella_codec_jxl_decode(arena_t *arena, const u8 *bytes, u64 size,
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

  if (!jxl_input_ok(bytes, size, err))
    return false;

  JxlDecoder *decoder = jxl_decoder_new(
      bytes, size,
      JXL_DEC_BASIC_INFO | JXL_DEC_COLOR_ENCODING | JXL_DEC_FULL_IMAGE, true,
      err);
  if (!decoder)
    return false;

  b32 ok = false;
  b32 has_basic = false;
  b32 has_output = false;
  u32 width = 0;
  u32 height = 0;
  temp_arena_t temp = temp_arena_new(arena);
  const u8 *profile = null;
  u64 profile_size = 0;
  const JxlPixelFormat format = {
      .num_channels = 4,
      .data_type = JXL_TYPE_UINT8,
      .endianness = JXL_NATIVE_ENDIAN,
      .align = 0,
  };

  for (;;) {
    JxlDecoderStatus status = JxlDecoderProcessInput(decoder);
    if (status == JXL_DEC_BASIC_INFO) {
      JxlBasicInfo info;
      if (JxlDecoderGetBasicInfo(decoder, &info) != JXL_DEC_SUCCESS) {
        mozzarella_error_set(err, "invalid JPEG XL data");
        break;
      }

      if (!jxl_basic_ok(&info, err))
        break;

      width = info.xsize;
      height = info.ysize;
      has_basic = true;
      continue;
    }

    if (status == JXL_DEC_COLOR_ENCODING) {
      size_t icc_size = 0;
      if (JxlDecoderGetICCProfileSize(decoder, JXL_COLOR_PROFILE_TARGET_DATA,
                                      &icc_size) == JXL_DEC_SUCCESS &&
          icc_size > 0 && (u64)icc_size <= (u64)MOZZARELLA_ICC_MAX_BYTES) {
        u8 *icc = arena_alloc(temp.arena, u8, (u64)icc_size);
        if (JxlDecoderGetColorAsICCProfile(decoder,
                                           JXL_COLOR_PROFILE_TARGET_DATA, icc,
                                           icc_size) == JXL_DEC_SUCCESS) {
          profile = icc;
          profile_size = (u64)icc_size;
        }
      }

      continue;
    }

    if (status == JXL_DEC_NEED_IMAGE_OUT_BUFFER) {
      if (!has_basic || has_output) {
        mozzarella_error_set(err, "invalid JPEG XL data");
        break;
      }

      if (!mozzarella_image_prepare(arena, width, height, out, err))
        break;

      size_t buffer_size = 0;
      if (JxlDecoderImageOutBufferSize(decoder, &format, &buffer_size) !=
          JXL_DEC_SUCCESS) {
        mozzarella_error_set(err, "invalid JPEG XL data");
        break;
      }

      u64 expected = (u64)width * (u64)height * 4u;
      if ((u64)buffer_size != expected) {
        mozzarella_error_set(err, "invalid JPEG XL dimensions");
        break;
      }

      if (JxlDecoderSetImageOutBuffer(decoder, &format, out->pixels,
                                      buffer_size) != JXL_DEC_SUCCESS) {
        mozzarella_error_set(err, "invalid JPEG XL data");
        break;
      }

      has_output = true;
      continue;
    }

    if (status == JXL_DEC_FULL_IMAGE) {
      if (!has_output) {
        mozzarella_error_set(err, "invalid JPEG XL data");
        break;
      }

      ok = true;
      break;
    }

    if (status == JXL_DEC_ERROR || status == JXL_DEC_NEED_MORE_INPUT) {
      jxl_error_set(err, status);
      break;
    }

    if (status == JXL_DEC_SUCCESS) {
      mozzarella_error_set(err, "invalid JPEG XL data");
      break;
    }

    jxl_error_set(err, status);
    break;
  }

  if (ok && profile)
    (void)mozzarella_icc_apply(out, profile, profile_size, null);

  temp_arena_free(temp);
  JxlDecoderDestroy(decoder);
  if (!ok)
    *out = (mozzarella_image_t){0};

  return ok;
}

b32 mozzarella_codec_jxl_probe(const u8 *bytes, u64 size,
                               mozzarella_metadata_t *out, string *err) {
  if (!jxl_input_ok(bytes, size, err))
    return false;

  JxlDecoder *decoder =
      jxl_decoder_new(bytes, size, JXL_DEC_BASIC_INFO, false, err);
  if (!decoder)
    return false;

  b32 ok = false;
  for (;;) {
    JxlDecoderStatus status = JxlDecoderProcessInput(decoder);
    if (status == JXL_DEC_BASIC_INFO) {
      JxlBasicInfo info;
      if (JxlDecoderGetBasicInfo(decoder, &info) != JXL_DEC_SUCCESS) {
        mozzarella_error_set(err, "invalid JPEG XL data");
        break;
      }

      if (!jxl_basic_ok(&info, err))
        break;

      out->width = info.xsize;
      out->height = info.ysize;
      out->frame_count = 1;
      out->loop_count = 1;
      if (info.orientation >= JXL_ORIENT_IDENTITY &&
          info.orientation <= JXL_ORIENT_ROTATE_90_CCW)
        out->orientation = (u8)info.orientation;

      ok = true;
      break;
    }

    if (status == JXL_DEC_ERROR || status == JXL_DEC_NEED_MORE_INPUT) {
      jxl_error_set(err, status);
      break;
    }

    if (status == JXL_DEC_SUCCESS) {
      mozzarella_error_set(err, "invalid JPEG XL data");
      break;
    }

    jxl_error_set(err, status);
    break;
  }

  JxlDecoderDestroy(decoder);
  return ok;
}
