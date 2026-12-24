/***********************************/

#include <assert.h>
#include <string.h>

#include <htils/basictypes.h>
#include <htils/string.h>

#include <mozzarella/animation.h>
#include <mozzarella/error.h>
#include <mozzarella/types.h>

/***********************************/

typedef struct capture {
  u32 batches;
  u32 frames;
  mozzarella_animation_info_t info;
  u8 pixels[16];
  u32 delay_num;
  u32 delay_den;
  b32 abort;
} capture_t;

//
//
//

/**
 * @brief Copy animation metadata and the first frame from a callback.
 *
 * @param context The test capture state.
 * @param info Animation metadata.
 * @param frames Delivered frame batch.
 * @param frame_count Number of frames in @p frames.
 * @param err Optional error string, or null.
 *
 * @return False when the test requests an abort, true otherwise.
 */
static b32 capture_animation(void *context,
                             const mozzarella_animation_info_t *info,
                             const mozzarella_frame_t *frames, u32 frame_count,
                             string *err) {
  capture_t *cap = context;

  assert(frame_count > 0 && frames != null);
  cap->batches++;
  cap->frames = frame_count;
  cap->info = *info;

  u64 bytes = (u64)info->width * (u64)info->height * 4u;
  assert(bytes <= sizeof(cap->pixels));
  memcpy(cap->pixels, frames[0].pixels, (size_t)bytes);
  cap->delay_num = frames[0].delay_num;
  cap->delay_den = frames[0].delay_den;

  if (cap->abort) {
    mozzarella_error_set(err, "animation aborted");
    return false;
  }

  return true;
}

//
//
//

int main(void) {
  static const u8 ppm[] = {
      'P', '6',  '\n', '2', ' ', '1', '\n', '2', '5',
      '5', '\n', 255,  0,   0,   0,   255,  0,
  };
  static const u8 expected[] = {
      255, 0, 0, 255, 0, 255, 0, 255,
  };

  capture_t cap = {0};
  string err = {0};

  assert(mozzarella_decode_animation(ppm, sizeof(ppm), 4, capture_animation,
                                     &cap, &err));
  assert(cap.batches == 1 && cap.frames == 1);
  assert(cap.info.width == 2 && cap.info.height == 1);
  assert(cap.info.frame_count == 1 && cap.info.loop_count == 1);
  assert(cap.delay_num == 0 && cap.delay_den == 1);
  assert(memcmp(cap.pixels, expected, sizeof(expected)) == 0);

  cap = (capture_t){0};
  err = (string){0};
  assert(!mozzarella_decode_animation(null, sizeof(ppm), 4, capture_animation,
                                      &cap, &err));
  assert(cap.batches == 0 && err.len > 0);

  err = (string){0};
  assert(
      !mozzarella_decode_animation(ppm, 0, 4, capture_animation, &cap, &err));
  assert(cap.batches == 0 && err.len > 0);

  err = (string){0};
  assert(!mozzarella_decode_animation(ppm, sizeof(ppm), 0, capture_animation,
                                      &cap, &err));
  assert(cap.batches == 0 && err.len > 0);

  err = (string){0};
  assert(!mozzarella_decode_animation(ppm, sizeof(ppm),
                                      MOZZARELLA_MAX_BATCH_FRAMES + 1,
                                      capture_animation, &cap, &err));
  assert(cap.batches == 0 && err.len > 0);

  err = (string){0};
  assert(!mozzarella_decode_animation(ppm, sizeof(ppm), 4, null, &cap, &err));
  assert(cap.batches == 0 && err.len > 0);

  static const u8 unknown[] = {1, 2, 3, 4};
  err = (string){0};
  assert(!mozzarella_decode_animation(unknown, sizeof(unknown), 4,
                                      capture_animation, &cap, &err));
  assert(cap.batches == 0 && err.len > 0);

  static const u8 bad_ppm[] = {'P',  '6', '\n', '0', ' ', '1',
                               '\n', '2', '5',  '5', '\n'};
  err = (string){0};
  assert(!mozzarella_decode_animation(bad_ppm, sizeof(bad_ppm), 4,
                                      capture_animation, &cap, &err));
  assert(cap.batches == 0 && err.len > 0);

  cap = (capture_t){.abort = true};
  err = (string){0};
  assert(!mozzarella_decode_animation(ppm, sizeof(ppm), 4, capture_animation,
                                      &cap, &err));
  const cstr *aborted = "animation aborted";
  assert(cap.batches == 1 && err.len == strlen(aborted) &&
         memcmp(err.base, aborted, err.len) == 0);

  return 0;
}
