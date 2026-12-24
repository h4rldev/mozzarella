/***********************************/

#include <string.h>

#include <htils/arena.h>
#include <htils/basictypes.h>
#include <htils/string.h>

#include <mozzarella/batch.h>
#include <mozzarella/error.h>
#include <mozzarella/limits.h>
#include <mozzarella/types.h>

/***********************************/

/**
 * @brief Deliver queued frames to the callback and reset the batch.
 *
 * @details Preserves an error already set by the callback and sets a fallback
 * message when the callback fails without one.
 *
 * @param batch The initialized frame batch.
 * @param err Optional error string, or null.
 *
 * @return True on success, false when the callback fails.
 */
static b32 batch_flush(mozzarella_frame_batch_t *batch, string *err) {
  if (batch->count == 0)
    return true;

  string before = err ? *err : (string){0};
  if (!batch->on_batch(batch->context, &batch->info, batch->frames,
                       batch->count, err)) {
    if (!err || (err->base == before.base && err->len == before.len))
      mozzarella_error_set(err, "animation batch callback aborted");

    return false;
  }

  batch->count = 0;
  return true;
}

//
//
//

b32 mozzarella_frame_batch_init(arena_t *arena,
                                const mozzarella_animation_info_t *info,
                                u32 batch_size, mozzarella_batch_fn on_batch,
                                void *context, mozzarella_frame_batch_t *out,
                                string *err) {
  if (!out) {
    mozzarella_error_set(err, "animation batch output is null");
    return false;
  }

  *out = (mozzarella_frame_batch_t){0};

  if (!arena) {
    mozzarella_error_set(err, "arena is null");
    return false;
  }

  if (!info || info->width == 0 || info->height == 0 ||
      info->frame_count == 0) {
    mozzarella_error_set(err, "animation metadata is invalid");
    return false;
  }

  if (!on_batch) {
    mozzarella_error_set(err, "animation batch callback is null");
    return false;
  }

  if (batch_size == 0 || batch_size > MOZZARELLA_MAX_BATCH_FRAMES) {
    mozzarella_error_set(err, "animation batch size is invalid");
    return false;
  }

  u64 pixels = (u64)info->width * (u64)info->height;
  if (pixels > (u64)MOZZARELLA_MAX_PIXELS) {
    mozzarella_error_set(err, "animation canvas exceeds pixel limit");
    return false;
  }

  if (pixels * (u64)batch_size > (u64)MOZZARELLA_MAX_PIXELS) {
    mozzarella_error_set(err, "animation batch exceeds pixel limit");
    return false;
  }

  u64 frame_bytes = pixels * 4u;
  out->info = *info;
  out->on_batch = on_batch;
  out->context = context;
  out->batch_size = batch_size;
  out->frame_bytes = frame_bytes;
  out->frames = arena_alloc_zeroed(arena, mozzarella_frame_t, batch_size);
  out->pixels = arena_alloc(arena, u8, frame_bytes * (u64)batch_size);
  return true;
}

b32 mozzarella_frame_batch_push(mozzarella_frame_batch_t *batch,
                                const u8 *pixels, u32 delay_num, u32 delay_den,
                                string *err) {
  if (!batch || !batch->frames || !batch->pixels ||
      batch->info.frame_count == 0) {
    mozzarella_error_set(err, "animation batch is not initialized");
    return false;
  }

  if (!pixels) {
    mozzarella_error_set(err, "animation frame pixels are null");
    return false;
  }

  if (delay_den == 0) {
    mozzarella_error_set(err, "animation frame delay denominator is zero");
    return false;
  }

  if (batch->emitted >= batch->info.frame_count) {
    mozzarella_error_set(err, "animation has too many frames");
    return false;
  }

  if (batch->count >= batch->batch_size) {
    mozzarella_error_set(err, "animation batch overflow");
    return false;
  }

  u8 *slot = batch->pixels + (u64)batch->count * batch->frame_bytes;
  memcpy(slot, pixels, (size_t)batch->frame_bytes);
  batch->frames[batch->count] = (mozzarella_frame_t){
      .pixels = slot, .delay_num = delay_num, .delay_den = delay_den};
  batch->count++;
  batch->emitted++;

  if (batch->count == batch->batch_size)
    return batch_flush(batch, err);

  return true;
}

b32 mozzarella_frame_batch_finish(mozzarella_frame_batch_t *batch,
                                  string *err) {
  if (!batch || !batch->frames || !batch->pixels ||
      batch->info.frame_count == 0) {
    mozzarella_error_set(err, "animation batch is not initialized");
    return false;
  }

  if (batch->emitted != batch->info.frame_count) {
    mozzarella_error_set(err, "animation frame count mismatch");
    return false;
  }

  return batch_flush(batch, err);
}
