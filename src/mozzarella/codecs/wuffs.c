/***********************************/

#include <stdlib.h>
#include <string.h>

#include <wuffs/wuffs-v0.3.c>

#include <htils/arena.h>
#include <htils/basictypes.h>
#include <htils/string.h>

#include <mozzarella/batch.h>
#include <mozzarella/codecs/wuffs.h>
#include <mozzarella/compositor.h>
#include <mozzarella/error.h>
#include <mozzarella/limits.h>
#include <mozzarella/types.h>

/***********************************/

typedef wuffs_base__image_decoder *(*wuffs_alloc_decoder_fn)(void);

//
//
//

typedef struct png_fctl_cursor {
  const u8 *bytes;
  u64 size;
  u64 offset;
  b32 has_actl;
} png_fctl_cursor_t;

//
//
//

static void wuffs_status_error(string *err, wuffs_base__status status) {
  const cstr *message = wuffs_base__status__message(&status);
  mozzarella_error_set(err, message ? message : "invalid image data");
}

//
//
//

static wuffs_base__image_decoder *wuffs_gif_alloc_decoder(void) {
  return wuffs_gif__decoder__alloc_as__wuffs_base__image_decoder();
}

//
//
//

static wuffs_base__image_decoder *wuffs_png_alloc_decoder(void) {
  return wuffs_png__decoder__alloc_as__wuffs_base__image_decoder();
}

//
//
//

static u32 png_be32(const u8 *p) {
  return ((u32)p[0] << 24) | ((u32)p[1] << 16) | ((u32)p[2] << 8) | p[3];
}

//
//
//

static b32 png_next_fctl(png_fctl_cursor_t *cursor, b32 *found, u32 *num,
                         u32 *den, string *err) {
  *found = false;
  while (cursor->offset <= cursor->size &&
         cursor->size - cursor->offset >= 12u) {
    const u8 *p = cursor->bytes + cursor->offset;
    u32 len = png_be32(p);
    if ((u64)len > cursor->size - cursor->offset - 12u) {
      mozzarella_error_set(err, "truncated PNG chunk");
      return false;
    }
    u64 next = cursor->offset + 12u + (u64)len;
    if (memcmp(p + 4, "IEND", 4) == 0)
      return true;
    if (memcmp(p + 4, "acTL", 4) == 0)
      cursor->has_actl = true;
    if (memcmp(p + 4, "fcTL", 4) == 0) {
      if (len != 26) {
        mozzarella_error_set(err, "invalid PNG fcTL chunk");
        return false;
      }
      *num = ((u32)p[28] << 8) | p[29];
      *den = ((u32)p[30] << 8) | p[31];
      if (*den == 0)
        *den = 100;
      cursor->offset = next;
      *found = true;
      return true;
    }
    cursor->offset = next;
  }
  return true;
}

//
//
//

static b32 wuffs_args_ok(arena_t *arena, const u8 *bytes, u64 size,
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

  return true;
}

//
//
//

static b32 wuffs_decode(arena_t *arena, const u8 *bytes, u64 size,
                        mozzarella_image_t *out, string *err,
                        wuffs_base__image_decoder *decoder) {
  arena_t *scratch = null;
  b32 ok = false;

  wuffs_base__io_buffer src =
      wuffs_base__ptr_u8__reader((uint8_t *)bytes, (size_t)size, true);
  wuffs_base__image_config config = wuffs_base__null_image_config();
  wuffs_base__status status =
      wuffs_base__image_decoder__decode_image_config(decoder, &config, &src);
  if (status.repr) {
    wuffs_status_error(err, status);
    goto cleanup;
  }

  u32 width = wuffs_base__pixel_config__width(&config.pixcfg);
  u32 height = wuffs_base__pixel_config__height(&config.pixcfg);
  if (!mozzarella_image_prepare(arena, width, height, out, err))
    goto cleanup;

  wuffs_base__range_ii_u64 workbuf_len =
      wuffs_base__image_decoder__workbuf_len(decoder);
  if (workbuf_len.min_incl > workbuf_len.max_incl ||
      workbuf_len.min_incl > (u64)SIZE_MAX) {
    mozzarella_error_set(err, "invalid work buffer size");
    goto cleanup;
  }

  wuffs_base__slice_u8 workbuf = wuffs_base__make_slice_u8(null, 0);
  if (workbuf_len.min_incl > 0) {
    scratch = arena_new(workbuf_len.min_incl + (u64)KiB(4), (u64)KiB(4));
    u8 *workbuf_bytes = arena_alloc(scratch, u8, workbuf_len.min_incl);
    workbuf =
        wuffs_base__make_slice_u8(workbuf_bytes, (size_t)workbuf_len.min_incl);
  }

  wuffs_base__pixel_config__set(
      &config.pixcfg, WUFFS_BASE__PIXEL_FORMAT__RGBA_NONPREMUL,
      WUFFS_BASE__PIXEL_SUBSAMPLING__NONE, width, height);

  u64 pixel_bytes = (u64)width * (u64)height * 4u;
  wuffs_base__pixel_buffer pixels = wuffs_base__null_pixel_buffer();
  status = wuffs_base__pixel_buffer__set_from_slice(
      &pixels, &config.pixcfg,
      wuffs_base__make_slice_u8(out->pixels, (size_t)pixel_bytes));
  if (status.repr) {
    wuffs_status_error(err, status);
    goto cleanup;
  }

  wuffs_base__frame_config frame_config = wuffs_base__null_frame_config();
  status = wuffs_base__image_decoder__decode_frame_config(decoder,
                                                          &frame_config, &src);
  if (status.repr) {
    wuffs_status_error(err, status);
    goto cleanup;
  }

  status = wuffs_base__image_decoder__decode_frame(
      decoder, &pixels, &src, WUFFS_BASE__PIXEL_BLEND__SRC, workbuf, null);
  if (status.repr) {
    wuffs_status_error(err, status);
    goto cleanup;
  }

  ok = true;

cleanup:
  if (scratch)
    arena_free(scratch);

  if (!ok)
    *out = (mozzarella_image_t){0};

  return ok;
}

//
//
//

static b32 wuffs_animate(arena_t *arena, const u8 *bytes, u64 size,
                         u32 batch_size, mozzarella_batch_fn on_batch,
                         void *context, string *err,
                         wuffs_alloc_decoder_fn alloc, b32 is_png) {
  u32 width = 0;
  u32 height = 0;
  u32 frame_count = 0;
  u64 max_frame_bytes = 0;
  mozzarella_compositor_t comp = {0};
  wuffs_base__image_decoder *decoder = alloc();
  b32 ok = false;

  if (!decoder) {
    mozzarella_error_set(err, "out of memory");
    return false;
  }

  wuffs_base__io_buffer src =
      wuffs_base__ptr_u8__reader((uint8_t *)bytes, (size_t)size, true);
  wuffs_base__image_config config = wuffs_base__null_image_config();
  wuffs_base__status status =
      wuffs_base__image_decoder__decode_image_config(decoder, &config, &src);
  if (status.repr) {
    wuffs_status_error(err, status);
    goto cleanup;
  }

  width = wuffs_base__pixel_config__width(&config.pixcfg);
  height = wuffs_base__pixel_config__height(&config.pixcfg);
  if (!mozzarella_compositor_init(arena, width, height, &comp, err))
    goto cleanup;

  for (;;) {
    wuffs_base__frame_config frame = wuffs_base__null_frame_config();
    status =
        wuffs_base__image_decoder__decode_frame_config(decoder, &frame, &src);
    if (status.repr == wuffs_base__note__end_of_data)
      break;
    if (status.repr) {
      wuffs_status_error(err, status);
      goto cleanup;
    }

    u64 frame_bytes = (u64)wuffs_base__frame_config__width(&frame) *
                      wuffs_base__frame_config__height(&frame) * 4u;
    if (frame_bytes == 0) {
      mozzarella_error_set(err, "animation frame has zero dimensions");
      goto cleanup;
    }
    if (frame_count == UINT32_MAX) {
      mozzarella_error_set(err, "animation has too many frames");
      goto cleanup;
    }

    frame_count++;
    if (frame_bytes > max_frame_bytes)
      max_frame_bytes = frame_bytes;
  }

  if (frame_count == 0) {
    mozzarella_error_set(err, "animation has no frames");
    goto cleanup;
  }

  png_fctl_cursor_t fctl = {bytes, size, 8u, false};
  u32 first_delay_num = 0;
  u32 first_delay_den = 1;
  b32 first_found = false;

  if (is_png) {
    if (!png_next_fctl(&fctl, &first_found, &first_delay_num, &first_delay_den,
                       err)) {
      goto cleanup;
    }
    if (frame_count > 1 && !first_found) {
      mozzarella_error_set(err, "APNG frame has no fcTL");
      goto cleanup;
    }
  }

  u32 loop_count = wuffs_base__image_decoder__num_animation_loops(decoder);
  if (is_png) {
    if (!fctl.has_actl)
      loop_count = 1u;
  } else if (frame_count == 1) {
    loop_count = 1u;
  }

  free(decoder);
  decoder = null;

  mozzarella_frame_batch_t batch = {0};
  mozzarella_animation_info_t info = {width, height, frame_count, loop_count};
  if (!mozzarella_frame_batch_init(arena, &info, batch_size, on_batch, context,
                                   &batch, err)) {
    goto cleanup;
  }

  u64 canvas_bytes = (u64)width * (u64)height * 4u;
  u8 *decode_pixels = arena_alloc(arena, u8, canvas_bytes);
  u8 *raw_pixels = arena_alloc(arena, u8, max_frame_bytes);

  decoder = alloc();
  if (!decoder) {
    mozzarella_error_set(err, "out of memory");
    goto cleanup;
  }

  src = wuffs_base__ptr_u8__reader((uint8_t *)bytes, (size_t)size, true);
  wuffs_base__pixel_config pixcfg = wuffs_base__null_pixel_config();
  wuffs_base__pixel_config__set(
      &pixcfg, WUFFS_BASE__PIXEL_FORMAT__RGBA_NONPREMUL,
      WUFFS_BASE__PIXEL_SUBSAMPLING__NONE, width, height);
  wuffs_base__pixel_buffer pixels = wuffs_base__null_pixel_buffer();
  status = wuffs_base__pixel_buffer__set_from_slice(
      &pixels, &pixcfg,
      wuffs_base__make_slice_u8(decode_pixels, (size_t)canvas_bytes));
  if (status.repr) {
    wuffs_status_error(err, status);
    goto cleanup;
  }

  wuffs_base__slice_u8 workbuf = wuffs_base__empty_slice_u8();
  for (u32 i = 0; i < frame_count; i++) {
    wuffs_base__frame_config frame = wuffs_base__null_frame_config();
    status =
        wuffs_base__image_decoder__decode_frame_config(decoder, &frame, &src);
    if (status.repr) {
      wuffs_status_error(err, status);
      goto cleanup;
    }

    if (i == 0) {
      wuffs_base__range_ii_u64 workbuf_len =
          wuffs_base__image_decoder__workbuf_len(decoder);
      if (workbuf_len.min_incl > workbuf_len.max_incl ||
          workbuf_len.min_incl > (u64)SIZE_MAX) {
        mozzarella_error_set(err, "invalid work buffer size");
        goto cleanup;
      }
      if (workbuf_len.min_incl > 0) {
        u8 *workbuf_bytes = arena_alloc(arena, u8, workbuf_len.min_incl);
        workbuf = wuffs_base__make_slice_u8(workbuf_bytes,
                                            (size_t)workbuf_len.min_incl);
      }
    }

    wuffs_base__rect_ie_u32 bounds = wuffs_base__frame_config__bounds(&frame);
    u32 x = bounds.min_incl_x;
    u32 y = bounds.min_incl_y;
    u32 fw = wuffs_base__frame_config__width(&frame);
    u32 fh = wuffs_base__frame_config__height(&frame);
    if (fw == 0 || fh == 0 || x > width || y > height || fw > width - x ||
        fh > height - y) {
      mozzarella_error_set(err, "animation frame exceeds canvas");
      goto cleanup;
    }

    status = wuffs_base__image_decoder__decode_frame(
        decoder, &pixels, &src, WUFFS_BASE__PIXEL_BLEND__SRC, workbuf, null);
    if (status.repr) {
      wuffs_status_error(err, status);
      goto cleanup;
    }

    u64 row_bytes = (u64)fw * 4u;
    for (u32 row = 0; row < fh; row++) {
      const u8 *src_row = decode_pixels + (((u64)(y + row) * width + x) * 4u);
      memcpy(raw_pixels + (u64)row * row_bytes, src_row, (size_t)row_bytes);
    }

    u32 delay_num = 0;
    u32 delay_den = 1;
    if (is_png) {
      if (i == 0) {
        delay_num = first_delay_num;
        delay_den = first_delay_den;
      } else {
        b32 found = false;
        if (!png_next_fctl(&fctl, &found, &delay_num, &delay_den, err))
          goto cleanup;
        if (!found) {
          mozzarella_error_set(err, "APNG frame has no fcTL");
          goto cleanup;
        }
      }
    } else if (frame_count > 1) {
      delay_num = (u32)(wuffs_base__frame_config__duration(&frame) / 7056000u);
      delay_den = 100;
    }

    b32 source_blend =
        is_png
            ? (wuffs_base__frame_config__overwrite_instead_of_blend(&frame) ||
               wuffs_base__frame_config__opaque_within_bounds(&frame))
            : wuffs_base__frame_config__opaque_within_bounds(&frame);
    mozzarella_raw_frame_t raw = {
        .pixels = raw_pixels,
        .x = x,
        .y = y,
        .width = fw,
        .height = fh,
        .delay_num = delay_num,
        .delay_den = delay_den,
        .disposal =
            (mozzarella_disposal_t)wuffs_base__frame_config__disposal(&frame),
        .blend = source_blend ? MOZZARELLA_BLEND_SOURCE : MOZZARELLA_BLEND_OVER,
    };

    const u8 *canvas_pixels = null;
    if (!mozzarella_compositor_draw(&comp, &raw, &canvas_pixels, err))
      goto cleanup;
    if (!mozzarella_frame_batch_push(&batch, canvas_pixels, delay_num,
                                     delay_den, err)) {
      goto cleanup;
    }
  }

  if (!mozzarella_frame_batch_finish(&batch, err))
    goto cleanup;
  ok = true;

cleanup:
  free(decoder);
  return ok;
}

//
//
//

b32 mozzarella_codec_png_decode(arena_t *arena, const u8 *bytes, u64 size,
                                mozzarella_image_t *out, string *err) {
  if (!wuffs_args_ok(arena, bytes, size, out, err))
    return false;

  wuffs_base__image_decoder *decoder =
      wuffs_png__decoder__alloc_as__wuffs_base__image_decoder();
  if (!decoder) {
    mozzarella_error_set(err, "out of memory");
    return false;
  }

  b32 ok = wuffs_decode(arena, bytes, size, out, err, decoder);
  free(decoder);
  return ok;
}

b32 mozzarella_codec_png_animate(arena_t *arena, const u8 *bytes, u64 size,
                                 u32 batch_size, mozzarella_batch_fn on_batch,
                                 void *context, string *err) {
  return wuffs_animate(arena, bytes, size, batch_size, on_batch, context, err,
                       wuffs_png_alloc_decoder, true);
}

b32 mozzarella_codec_gif_decode(arena_t *arena, const u8 *bytes, u64 size,
                                mozzarella_image_t *out, string *err) {
  if (!wuffs_args_ok(arena, bytes, size, out, err))
    return false;

  wuffs_base__image_decoder *decoder =
      wuffs_gif__decoder__alloc_as__wuffs_base__image_decoder();
  if (!decoder) {
    mozzarella_error_set(err, "out of memory");
    return false;
  }

  b32 ok = wuffs_decode(arena, bytes, size, out, err, decoder);
  free(decoder);
  return ok;
}

b32 mozzarella_codec_gif_animate(arena_t *arena, const u8 *bytes, u64 size,
                                 u32 batch_size, mozzarella_batch_fn on_batch,
                                 void *context, string *err) {
  return wuffs_animate(arena, bytes, size, batch_size, on_batch, context, err,
                       wuffs_gif_alloc_decoder, false);
}

b32 mozzarella_codec_bmp_decode(arena_t *arena, const u8 *bytes, u64 size,
                                mozzarella_image_t *out, string *err) {
  if (!wuffs_args_ok(arena, bytes, size, out, err))
    return false;

  wuffs_base__image_decoder *decoder =
      wuffs_bmp__decoder__alloc_as__wuffs_base__image_decoder();
  if (!decoder) {
    mozzarella_error_set(err, "out of memory");
    return false;
  }

  b32 ok = wuffs_decode(arena, bytes, size, out, err, decoder);
  free(decoder);
  return ok;
}

b32 mozzarella_codec_wbmp_decode(arena_t *arena, const u8 *bytes, u64 size,
                                 mozzarella_image_t *out, string *err) {
  if (!wuffs_args_ok(arena, bytes, size, out, err))
    return false;

  wuffs_base__image_decoder *decoder =
      wuffs_wbmp__decoder__alloc_as__wuffs_base__image_decoder();
  if (!decoder) {
    mozzarella_error_set(err, "out of memory");
    return false;
  }

  b32 ok = wuffs_decode(arena, bytes, size, out, err, decoder);
  free(decoder);
  return ok;
}

b32 mozzarella_codec_nie_decode(arena_t *arena, const u8 *bytes, u64 size,
                                mozzarella_image_t *out, string *err) {
  if (!wuffs_args_ok(arena, bytes, size, out, err))
    return false;

  wuffs_base__image_decoder *decoder =
      wuffs_nie__decoder__alloc_as__wuffs_base__image_decoder();
  if (!decoder) {
    mozzarella_error_set(err, "out of memory");
    return false;
  }

  b32 ok = wuffs_decode(arena, bytes, size, out, err, decoder);
  free(decoder);
  return ok;
}

b32 mozzarella_codec_tga_decode(arena_t *arena, const u8 *bytes, u64 size,
                                mozzarella_image_t *out, string *err) {
  if (!wuffs_args_ok(arena, bytes, size, out, err))
    return false;

  wuffs_base__image_decoder *decoder =
      wuffs_tga__decoder__alloc_as__wuffs_base__image_decoder();
  if (!decoder) {
    mozzarella_error_set(err, "out of memory");
    return false;
  }

  b32 ok = wuffs_decode(arena, bytes, size, out, err, decoder);
  free(decoder);
  return ok;
}
