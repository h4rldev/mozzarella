/***********************************/

#include <stdint.h>
#include <stdlib.h>

#include <wuffs/wuffs-v0.3.c>

#include <htils/arena.h>
#include <htils/basictypes.h>
#include <htils/string.h>

#include <mozzarella/codecs/wuffs.h>
#include <mozzarella/error.h>
#include <mozzarella/limits.h>
#include <mozzarella/types.h>

/***********************************/

static void wuffs_status_error(string *err, wuffs_base__status status) {
  const cstr *message = wuffs_base__status__message(&status);
  mozzarella_error_set(err, message ? message : "invalid image data");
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
