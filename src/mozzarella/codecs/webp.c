/***********************************/

#include <webp/decode.h>
#include <webp/demux.h>

#include <htils/arena.h>
#include <htils/basictypes.h>
#include <htils/string.h>

#include <mozzarella/batch.h>
#include <mozzarella/codecs/webp.h>
#include <mozzarella/compositor.h>
#include <mozzarella/error.h>
#include <mozzarella/icc.h>
#include <mozzarella/limits.h>
#include <mozzarella/types.h>

/***********************************/

/**
 * @brief Read a little-endian 32-bit integer.
 *
 * @param bytes The four input bytes.
 *
 * @return The decoded value.
 */
static u32 webp_le32(const u8 *bytes) {
  return (u32)bytes[0] | ((u32)bytes[1] << 8) | ((u32)bytes[2] << 16) |
         ((u32)bytes[3] << 24);
}

//
//
//

/**
 * @brief Find the embedded ICC profile in a WebP RIFF container.
 *
 * @details Walks RIFF chunks with length and padding bounds and rejects
 * profiles above the ICC size limit.
 *
 * @param bytes The WebP bytes.
 * @param size The size of @p bytes in bytes.
 * @param profile_out Receives the profile bytes, or null.
 * @param profile_size_out Receives the profile size in bytes.
 *
 * @return True when an ICCP chunk was found, false otherwise.
 */
static b32 webp_icc_find(const u8 *bytes, u64 size, const u8 **profile_out,
                         u64 *profile_size_out) {
  *profile_out = null;
  *profile_size_out = 0;

  if (size < 12u || memcmp(bytes, "RIFF", 4) != 0 ||
      memcmp(bytes + 8, "WEBP", 4) != 0) {
    return false;
  }

  u32 riff_size = webp_le32(bytes + 4);
  if (riff_size < 4u || (u64)riff_size + 8u > size)
    return false;

  u64 end = (u64)riff_size + 8u;
  u64 pos = 12u;
  while (pos <= end && end - pos >= 8u) {
    const u8 *chunk = bytes + pos;
    u32 len = webp_le32(chunk + 4);
    u64 data_pos = pos + 8u;
    if ((u64)len > end - data_pos)
      return false;

    if (memcmp(chunk, "ICCP", 4) == 0) {
      if ((u64)len > (u64)MOZZARELLA_ICC_MAX_BYTES || len == 0)
        return false;

      *profile_out = bytes + data_pos;
      *profile_size_out = (u64)len;
      return true;
    }

    pos = data_pos + (u64)len;
    if ((len & 1u) != 0u) {
      if (pos >= end)
        return false;

      pos++;
    }
  }

  return false;
}

//
//
//

b32 mozzarella_codec_webp_decode(arena_t *arena, const u8 *bytes, u64 size,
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

  i32 width = 0;
  i32 height = 0;
  if (!WebPGetInfo(bytes, (size_t)size, &width, &height)) {
    mozzarella_error_set(err, "invalid WebP data");
    return false;
  }

  if (width <= 0 || height <= 0) {
    mozzarella_error_set(err, "invalid WebP dimensions");
    return false;
  }

  if (!mozzarella_image_prepare(arena, (u32)width, (u32)height, out, err))
    return false;

  u64 pixel_bytes = (u64)width * (u64)height * 4u;
  i32 stride = width * 4;
  if (!WebPDecodeRGBAInto(bytes, size, out->pixels, pixel_bytes, stride)) {
    mozzarella_error_set(err, "invalid WebP data");
    *out = (mozzarella_image_t){0};
    return false;
  }

  const u8 *profile = null;
  u64 profile_size = 0;
  if (webp_icc_find(bytes, size, &profile, &profile_size))
    (void)mozzarella_icc_apply(out, profile, profile_size, null);

  return true;
}

b32 mozzarella_codec_webp_animate(arena_t *arena, const u8 *bytes, u64 size,
                                  u32 batch_size, mozzarella_batch_fn on_batch,
                                  void *context, string *err) {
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

  WebPData data = {.bytes = bytes, .size = (size_t)size};
  WebPDemuxer *demux = WebPDemux(&data);
  if (!demux) {
    mozzarella_error_set(err, "invalid WebP data");
    return false;
  }

  b32 ok = false;
  WebPIterator iter = {0};
  b32 has_iter = false;

  u32 width = WebPDemuxGetI(demux, WEBP_FF_CANVAS_WIDTH);
  u32 height = WebPDemuxGetI(demux, WEBP_FF_CANVAS_HEIGHT);
  u32 frame_count = WebPDemuxGetI(demux, WEBP_FF_FRAME_COUNT);
  u32 flags = WebPDemuxGetI(demux, WEBP_FF_FORMAT_FLAGS);
  if (frame_count == 0) {
    mozzarella_error_set(err, "animation has no frames");
    goto cleanup;
  }

  b32 is_animated = (flags & ANIMATION_FLAG) != 0;
  u32 loop_count = is_animated ? WebPDemuxGetI(demux, WEBP_FF_LOOP_COUNT) : 1u;

  mozzarella_compositor_t comp = {0};
  if (!mozzarella_compositor_init(arena, width, height, &comp, err))
    goto cleanup;

  const u8 *icc_profile = null;
  u64 icc_profile_size = 0;
  webp_icc_find(bytes, size, &icc_profile, &icc_profile_size);

  mozzarella_frame_batch_t batch = {0};
  mozzarella_animation_info_t info = {width, height, frame_count, loop_count};
  if (!mozzarella_frame_batch_init(arena, &info, batch_size, on_batch, context,
                                   &batch, err))
    goto cleanup;

  u64 raw_bytes = (u64)width * (u64)height * 4u;
  u8 *raw_pixels = arena_alloc(arena, u8, raw_bytes);

  if (!WebPDemuxGetFrame(demux, 1, &iter)) {
    mozzarella_error_set(err, "invalid WebP frame data");
    goto cleanup;
  }

  has_iter = true;
  u32 decoded = 0;
  do {
    if (decoded >= frame_count) {
      mozzarella_error_set(err, "WebP frame count mismatch");
      goto cleanup;
    }

    if (iter.x_offset < 0 || iter.y_offset < 0 || iter.width <= 0 ||
        iter.height <= 0) {
      mozzarella_error_set(err, "animation frame has invalid bounds");
      goto cleanup;
    }

    if (!iter.complete || !iter.fragment.bytes || iter.fragment.size == 0) {
      mozzarella_error_set(err, "invalid WebP frame data");
      goto cleanup;
    }

    if (iter.duration < 0) {
      mozzarella_error_set(err, "invalid WebP frame duration");
      goto cleanup;
    }

    if (iter.dispose_method != WEBP_MUX_DISPOSE_NONE &&
        iter.dispose_method != WEBP_MUX_DISPOSE_BACKGROUND) {
      mozzarella_error_set(err, "invalid WebP frame disposal");
      goto cleanup;
    }

    if (iter.blend_method != WEBP_MUX_BLEND &&
        iter.blend_method != WEBP_MUX_NO_BLEND) {
      mozzarella_error_set(err, "invalid WebP frame blend");
      goto cleanup;
    }

    u32 x = (u32)iter.x_offset;
    u32 y = (u32)iter.y_offset;
    u32 frame_width = (u32)iter.width;
    u32 frame_height = (u32)iter.height;
    if ((u64)x + (u64)frame_width > (u64)width ||
        (u64)y + (u64)frame_height > (u64)height) {
      mozzarella_error_set(err, "animation frame exceeds canvas");
      goto cleanup;
    }

    u64 frame_bytes = (u64)frame_width * (u64)frame_height * 4u;
    if (!WebPDecodeRGBAInto(iter.fragment.bytes, iter.fragment.size, raw_pixels,
                            (size_t)frame_bytes, (int)(frame_width * 4u))) {
      mozzarella_error_set(err, "invalid WebP frame data");
      goto cleanup;
    }

    if (icc_profile) {
      mozzarella_image_t frame_image = {
          .pixels = raw_pixels,
          .width = frame_width,
          .height = frame_height,
      };

      (void)mozzarella_icc_apply(&frame_image, icc_profile, icc_profile_size,
                                 null);
    }

    u32 delay_num = is_animated ? (u32)iter.duration : 0u;
    u32 delay_den = is_animated ? 1000u : 1u;
    mozzarella_disposal_t disposal =
        iter.dispose_method == WEBP_MUX_DISPOSE_BACKGROUND
            ? MOZZARELLA_DISPOSAL_BACKGROUND
            : MOZZARELLA_DISPOSAL_NONE;
    mozzarella_blend_t blend = iter.blend_method == WEBP_MUX_NO_BLEND
                                   ? MOZZARELLA_BLEND_SOURCE
                                   : MOZZARELLA_BLEND_OVER;
    mozzarella_raw_frame_t raw = {
        .pixels = raw_pixels,
        .x = x,
        .y = y,
        .width = frame_width,
        .height = frame_height,
        .delay_num = delay_num,
        .delay_den = delay_den,
        .disposal = disposal,
        .blend = blend,
    };

    const u8 *canvas_pixels = null;
    if (!mozzarella_compositor_draw(&comp, &raw, &canvas_pixels, err))
      goto cleanup;
    if (!mozzarella_frame_batch_push(&batch, canvas_pixels, delay_num,
                                     delay_den, err))
      goto cleanup;

    decoded++;
  } while (WebPDemuxNextFrame(&iter));

  if (decoded != frame_count) {
    mozzarella_error_set(err, "WebP frame count mismatch");
    goto cleanup;
  }

  if (!mozzarella_frame_batch_finish(&batch, err))
    goto cleanup;

  ok = true;

cleanup:
  if (has_iter)
    WebPDemuxReleaseIterator(&iter);

  WebPDemuxDelete(demux);
  return ok;
}

b32 mozzarella_codec_webp_probe(const u8 *bytes, u64 size,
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

  WebPData data = {.bytes = bytes, .size = (size_t)size};
  WebPDemuxer *demux = WebPDemux(&data);
  if (!demux) {
    mozzarella_error_set(err, "invalid WebP data");
    return false;
  }

  b32 ok = false;
  u32 width = WebPDemuxGetI(demux, WEBP_FF_CANVAS_WIDTH);
  u32 height = WebPDemuxGetI(demux, WEBP_FF_CANVAS_HEIGHT);
  u32 frame_count = WebPDemuxGetI(demux, WEBP_FF_FRAME_COUNT);
  u32 flags = WebPDemuxGetI(demux, WEBP_FF_FORMAT_FLAGS);
  if (width == 0 || height == 0 || frame_count == 0) {
    mozzarella_error_set(err, "invalid WebP dimensions");
    goto cleanup;
  }

  b32 is_animated = (flags & ANIMATION_FLAG) != 0;
  out->width = width;
  out->height = height;
  out->frame_count = frame_count;
  out->loop_count = is_animated ? WebPDemuxGetI(demux, WEBP_FF_LOOP_COUNT) : 1u;
  ok = true;

cleanup:
  WebPDemuxDelete(demux);
  return ok;
}
