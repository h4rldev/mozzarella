/***********************************/

#include <assert.h>
#include <stdio.h>
#include <string.h>

#include <htils/basictypes.h>
#include <htils/string.h>

#include <mozzarella/animation.h>
#include <mozzarella/error.h>
#include <mozzarella/file.h>
#include <mozzarella/types.h>

/***********************************/

static const u8 fixture[] = {
    0x47, 0x49, 0x46, 0x38, 0x39, 0x61, 0x02, 0x00, 0x01, 0x00, 0x81, 0x00,
    0x00, 0xff, 0x00, 0x00, 0x00, 0xff, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff,
    0x00, 0x21, 0xff, 0x0b, 0x4e, 0x45, 0x54, 0x53, 0x43, 0x41, 0x50, 0x45,
    0x32, 0x2e, 0x30, 0x03, 0x01, 0x02, 0x00, 0x00, 0x21, 0xf9, 0x04, 0x04,
    0x0a, 0x00, 0x00, 0x00, 0x2c, 0x00, 0x00, 0x00, 0x00, 0x02, 0x00, 0x01,
    0x00, 0x00, 0x02, 0x02, 0x44, 0x0a, 0x00, 0x21, 0xf9, 0x04, 0x04, 0x14,
    0x00, 0x00, 0x00, 0x2c, 0x01, 0x00, 0x00, 0x00, 0x01, 0x00, 0x01, 0x00,
    0x00, 0x02, 0x02, 0x54, 0x01, 0x00, 0x21, 0xf9, 0x04, 0x05, 0x1e, 0x00,
    0x03, 0x00, 0x2c, 0x00, 0x00, 0x00, 0x00, 0x02, 0x00, 0x01, 0x00, 0x00,
    0x02, 0x02, 0xcc, 0x0a, 0x00, 0x3b,
};

static const cstr *test_path = "/tmp/mozzarella-animation-file-test.gif";

//
//
//

typedef struct capture {
  mozzarella_animation_info_t info;
  u32 batches;
  u32 frames;
  u32 counts[4];
  b32 abort;
} capture_t;

//
//
//

/**
 * @brief Record batches delivered while decoding an animation file.
 *
 * @param context The test capture state.
 * @param info Animation metadata.
 * @param frames Delivered frame batch.
 * @param frame_count Number of frames in @p frames.
 * @param err Optional error string, or null.
 *
 * @return False when the test requests an abort, true otherwise.
 */
static b32 on_batch(void *context, const mozzarella_animation_info_t *info,
                    const mozzarella_frame_t *frames, u32 frame_count,
                    string *err) {
  (void)frames;
  capture_t *cap = context;
  assert(cap->batches < 4);
  cap->info = *info;
  cap->counts[cap->batches++] = frame_count;
  cap->frames += frame_count;
  if (cap->abort) {
    mozzarella_error_set(err, "animation aborted");
    return false;
  }
  return true;
}

//
//
//

/**
 * @brief Write test bytes to the fixed temporary test path.
 *
 * @param bytes Bytes to write.
 * @param size Number of bytes to write.
 */
static void write_file(const u8 *bytes, u64 size) {
  FILE *file = fopen(test_path, "wb");
  assert(file != null);
  if (size > 0)
    assert(fwrite(bytes, 1, (size_t)size, file) == (size_t)size);
  assert(fclose(file) == 0);
}

//
//
//

int main(void) {
  write_file(fixture, sizeof(fixture));

  capture_t cap = {0};
  string err = {0};
  assert(mozzarella_decode_animation_file(test_path, 2, on_batch, &cap, &err));
  assert(cap.batches == 2 && cap.counts[0] == 2 && cap.counts[1] == 1);
  assert(cap.frames == 3);
  assert(cap.info.width == 2 && cap.info.height == 1);
  assert(cap.info.frame_count == 3 && cap.info.loop_count == 3);
  assert(remove(test_path) == 0);

  cap = (capture_t){0};
  err = (string){0};
  assert(!mozzarella_decode_animation_file(null, 2, on_batch, &cap, &err));
  assert(cap.batches == 0 && err.len > 0);

  err = (string){0};
  assert(!mozzarella_decode_animation_file("/definitely/not/here.gif", 2,
                                           on_batch, &cap, &err));
  assert(cap.batches == 0 && err.len > 0);

  write_file(null, 0);
  err = (string){0};
  assert(!mozzarella_decode_animation_file(test_path, 2, on_batch, &cap, &err));
  assert(cap.batches == 0 && err.len > 0);
  assert(remove(test_path) == 0);

  write_file(fixture, 20);
  err = (string){0};
  assert(!mozzarella_decode_animation_file(test_path, 2, on_batch, &cap, &err));
  assert(cap.batches == 0 && err.len > 0);
  assert(remove(test_path) == 0);

  write_file(fixture, sizeof(fixture));
  cap = (capture_t){.abort = true};
  err = (string){0};
  assert(!mozzarella_decode_animation_file(test_path, 2, on_batch, &cap, &err));
  const cstr *aborted = "animation aborted";
  assert(cap.batches == 1 && err.len == strlen(aborted) &&
         memcmp(err.base, aborted, err.len) == 0);
  assert(remove(test_path) == 0);
  return 0;
}
