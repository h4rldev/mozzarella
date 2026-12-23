/***********************************/

#include <htils/arena.h>
#include <htils/basictypes.h>
#include <htils/string.h>

#include <mozzarella/animation.h>
#include <mozzarella/batch.h>
#include <mozzarella/codecs.h>
#include <mozzarella/error.h>
#include <mozzarella/limits.h>
#include <mozzarella/sniff.h>
#include <mozzarella/types.h>

/***********************************/

// Four max-canvas buffers leave room for a canvas, a previous-frame copy,
// a full batch, and codec scratch without committing them up front.
#define MOZZARELLA_ANIMATION_ARENA_BYTES                                       \
  ((u64)MOZZARELLA_MAX_PIXELS * 4u * 4u + MiB(8))

//
//
//

b32 mozzarella_decode_animation(const u8 *bytes, u64 size, u32 batch_size,
                                mozzarella_batch_fn on_batch, void *context,
                                string *err) {
  if (!bytes) {
    mozzarella_error_set(err, "input bytes are null");
    return false;
  }

  if (size == 0) {
    mozzarella_error_set(err, "input is empty");
    return false;
  }

  if (batch_size == 0 || batch_size > MOZZARELLA_MAX_BATCH_FRAMES) {
    mozzarella_error_set(err, "animation batch size is invalid");
    return false;
  }

  if (!on_batch) {
    mozzarella_error_set(err, "animation batch callback is null");
    return false;
  }

  const mozzarella_codec_t *codec = mozzarella_sniff(bytes, size);
  if (!codec) {
    mozzarella_error_set(err, "unrecognized image format");
    return false;
  }

  arena_t *scratch = arena_new(MOZZARELLA_ANIMATION_ARENA_BYTES, (u64)KiB(64));
  mozzarella_image_t image = {0};
  b32 ok = false;

  if (codec->decode == mozzarella_codec_gif_decode) {
    ok = mozzarella_codec_gif_animate(scratch, bytes, size, batch_size,
                                      on_batch, context, err);
    goto cleanup;
  }

  if (codec->decode == mozzarella_codec_png_decode) {
    ok = mozzarella_codec_png_animate(scratch, bytes, size, batch_size,
                                      on_batch, context, err);
    goto cleanup;
  }

  if (codec->decode == mozzarella_codec_webp_decode) {
    ok = mozzarella_codec_webp_animate(scratch, bytes, size, batch_size,
                                       on_batch, context, err);
    goto cleanup;
  }

  if (!codec->decode(scratch, bytes, size, &image, err))
    goto cleanup;

  mozzarella_animation_info_t info = {
      .width = image.width,
      .height = image.height,
      .frame_count = 1,
      .loop_count = 1,
  };

  mozzarella_frame_batch_t batch = {0};
  if (!mozzarella_frame_batch_init(scratch, &info, batch_size, on_batch,
                                   context, &batch, err)) {
    goto cleanup;
  }

  if (!mozzarella_frame_batch_push(&batch, image.pixels, 0, 1, err))
    goto cleanup;

  if (!mozzarella_frame_batch_finish(&batch, err))
    goto cleanup;

  ok = true;

cleanup:
  arena_free(scratch);
  return ok;
}
