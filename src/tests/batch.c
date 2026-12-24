/***********************************/

#include <assert.h>
#include <string.h>

#include <htils/arena.h>
#include <htils/basictypes.h>
#include <htils/string.h>

#include <mozzarella/batch.h>
#include <mozzarella/error.h>
#include <mozzarella/types.h>

/***********************************/

typedef struct capture {
  u32 batches;
  u32 frames_seen;
  u32 counts[4];
  u32 delay_nums[4];
  u32 delay_dens[4];
  u8 pixels[4 * 4];
  b32 abort;
  b32 set_custom_err;
} capture_t;

//
//
//

/**
 * @brief Record batches and pixels from the frame batch driver.
 *
 * @param context The test capture state.
 * @param info Animation metadata.
 * @param frames Delivered frame batch.
 * @param frame_count Number of frames in @p frames.
 * @param err Optional error string, or null.
 *
 * @return False when the test requests an abort, true otherwise.
 */
static b32 capture_batch(void *context, const mozzarella_animation_info_t *info,
                         const mozzarella_frame_t *frames, u32 frame_count,
                         string *err) {
  capture_t *cap = context;

  assert(info->width == 1 && info->height == 1);
  assert(cap->batches < 4 && frame_count > 0);
  cap->counts[cap->batches] = frame_count;

  for (u32 i = 0; i < frame_count; i++) {
    u32 index = cap->frames_seen + i;
    assert(index < 4);
    memcpy(cap->pixels + index * 4, frames[i].pixels, 4);
    cap->delay_nums[index] = frames[i].delay_num;
    cap->delay_dens[index] = frames[i].delay_den;
  }

  cap->frames_seen += frame_count;
  cap->batches++;

  if (cap->abort) {
    if (cap->set_custom_err)
      mozzarella_error_set(err, "callback stopped");
    return false;
  }

  return true;
}

//
//
//

int main(void) {
  arena_t *arena = arena_new(MiB(1), KiB(64));
  capture_t cap = {0};
  mozzarella_frame_batch_t batch = {0};
  string err = {0};

  mozzarella_animation_info_t info = {
      .width = 1,
      .height = 1,
      .frame_count = 3,
      .loop_count = 5,
  };
  const u8 a[] = {1, 2, 3, 4};
  const u8 b[] = {5, 6, 7, 8};
  const u8 c[] = {9, 10, 11, 12};

  assert(mozzarella_frame_batch_init(arena, &info, 2, capture_batch, &cap,
                                     &batch, &err));
  assert(mozzarella_frame_batch_push(&batch, a, 1, 60, &err));
  assert(cap.batches == 0);
  assert(mozzarella_frame_batch_push(&batch, b, 2, 60, &err));
  assert(cap.batches == 1 && cap.counts[0] == 2);
  assert(mozzarella_frame_batch_push(&batch, c, 3, 30, &err));
  assert(cap.batches == 1);
  assert(mozzarella_frame_batch_finish(&batch, &err));
  assert(cap.batches == 2 && cap.counts[1] == 1);
  assert(cap.frames_seen == 3 && batch.emitted == 3 && batch.count == 0);

  const u8 expected[] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12};
  assert(memcmp(cap.pixels, expected, sizeof(expected)) == 0);
  assert(cap.delay_nums[0] == 1 && cap.delay_dens[0] == 60);
  assert(cap.delay_nums[1] == 2 && cap.delay_dens[1] == 60);
  assert(cap.delay_nums[2] == 3 && cap.delay_dens[2] == 30);

  mozzarella_frame_batch_t bad = {0};
  mozzarella_animation_info_t bad_info = info;
  bad_info.width = 0;
  assert(!mozzarella_frame_batch_init(arena, &bad_info, 1, capture_batch, &cap,
                                      &bad, &err));
  assert(bad.frames == null && err.len > 0);

  bad_info = info;
  bad_info.height = 0;
  err = (string){0};
  assert(!mozzarella_frame_batch_init(arena, &bad_info, 1, capture_batch, &cap,
                                      &bad, &err));
  assert(bad.frames == null && err.len > 0);

  bad_info = info;
  bad_info.frame_count = 0;
  err = (string){0};
  assert(!mozzarella_frame_batch_init(arena, &bad_info, 1, capture_batch, &cap,
                                      &bad, &err));
  assert(bad.frames == null && err.len > 0);

  err = (string){0};
  assert(!mozzarella_frame_batch_init(arena, &info, 0, capture_batch, &cap,
                                      &bad, &err));
  assert(bad.frames == null && err.len > 0);

  err = (string){0};
  assert(!mozzarella_frame_batch_init(arena, &info,
                                      MOZZARELLA_MAX_BATCH_FRAMES + 1,
                                      capture_batch, &cap, &bad, &err));
  assert(bad.frames == null && err.len > 0);

  err = (string){0};
  assert(!mozzarella_frame_batch_init(arena, &info, 1, null, &cap, &bad, &err));
  assert(bad.frames == null && err.len > 0);

  mozzarella_animation_info_t wide = {
      .width = 8000000u,
      .height = 1,
      .frame_count = 1,
      .loop_count = 1,
  };
  err = (string){0};
  assert(!mozzarella_frame_batch_init(arena, &wide, 9, capture_batch, &cap,
                                      &bad, &err));
  assert(bad.frames == null && err.len > 0);

  cap = (capture_t){0};
  info = (mozzarella_animation_info_t){
      .width = 1,
      .height = 1,
      .frame_count = 1,
      .loop_count = 1,
  };
  batch = (mozzarella_frame_batch_t){0};
  err = (string){0};
  assert(mozzarella_frame_batch_init(arena, &info, 1, capture_batch, &cap,
                                     &batch, &err));
  err = (string){0};
  assert(!mozzarella_frame_batch_push(&batch, null, 0, 1, &err));
  assert(err.len > 0 && batch.emitted == 0);

  err = (string){0};
  assert(!mozzarella_frame_batch_push(&batch, a, 0, 0, &err));
  assert(err.len > 0 && batch.emitted == 0);

  assert(mozzarella_frame_batch_push(&batch, a, 7, 10, &err));
  assert(cap.batches == 1 && cap.frames_seen == 1);
  assert(mozzarella_frame_batch_finish(&batch, &err));
  err = (string){0};
  assert(!mozzarella_frame_batch_push(&batch, a, 0, 1, &err));
  assert(err.len > 0);

  cap = (capture_t){0};
  info.frame_count = 2;
  batch = (mozzarella_frame_batch_t){0};
  err = (string){0};
  assert(mozzarella_frame_batch_init(arena, &info, 2, capture_batch, &cap,
                                     &batch, &err));
  assert(mozzarella_frame_batch_push(&batch, a, 0, 1, &err));
  err = (string){0};
  assert(!mozzarella_frame_batch_finish(&batch, &err));
  assert(err.len > 0);

  cap = (capture_t){0};
  cap.abort = true;
  batch = (mozzarella_frame_batch_t){0};
  err = (string){0};
  assert(mozzarella_frame_batch_init(arena, &info, 1, capture_batch, &cap,
                                     &batch, &err));
  assert(!mozzarella_frame_batch_push(&batch, a, 0, 1, &err));
  const cstr *generic = "animation batch callback aborted";
  assert(err.len == strlen(generic) && memcmp(err.base, generic, err.len) == 0);

  err = (string){0};
  assert(!mozzarella_frame_batch_push(&batch, a, 0, 1, &err));
  const cstr *overflow = "animation batch overflow";
  assert(err.len == strlen(overflow) &&
         memcmp(err.base, overflow, err.len) == 0);

  cap = (capture_t){0};
  cap.abort = true;
  cap.set_custom_err = true;
  batch = (mozzarella_frame_batch_t){0};
  err = (string){0};
  assert(mozzarella_frame_batch_init(arena, &info, 1, capture_batch, &cap,
                                     &batch, &err));
  assert(!mozzarella_frame_batch_push(&batch, a, 0, 1, &err));
  const cstr *custom = "callback stopped";
  assert(err.len == strlen(custom) && memcmp(err.base, custom, err.len) == 0);

  arena_free(arena);
  return 0;
}
