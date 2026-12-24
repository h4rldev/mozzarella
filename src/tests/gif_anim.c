/***********************************/

#include <assert.h>
#include <string.h>

#include <htils/arena.h>
#include <htils/basictypes.h>
#include <htils/string.h>

#include <mozzarella/animation.h>
#include <mozzarella/probe.h>
#include <mozzarella/types.h>

/***********************************/

static const u8 basic_gif[] = {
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

static const u8 disposal_gif[] = {
    0x47, 0x49, 0x46, 0x38, 0x39, 0x61, 0x02, 0x00, 0x01, 0x00, 0x81, 0x00,
    0x00, 0xff, 0x00, 0x00, 0x00, 0xff, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff,
    0x00, 0x21, 0xf9, 0x04, 0x04, 0x05, 0x00, 0x00, 0x00, 0x2c, 0x00, 0x00,
    0x00, 0x00, 0x02, 0x00, 0x01, 0x00, 0x00, 0x02, 0x02, 0x44, 0x0a, 0x00,
    0x21, 0xf9, 0x04, 0x08, 0x06, 0x00, 0x00, 0x00, 0x2c, 0x00, 0x00, 0x00,
    0x00, 0x01, 0x00, 0x01, 0x00, 0x00, 0x02, 0x02, 0x54, 0x01, 0x00, 0x21,
    0xf9, 0x04, 0x0c, 0x07, 0x00, 0x00, 0x00, 0x2c, 0x01, 0x00, 0x00, 0x00,
    0x01, 0x00, 0x01, 0x00, 0x00, 0x02, 0x02, 0x5c, 0x01, 0x00, 0x21, 0xf9,
    0x04, 0x04, 0x08, 0x00, 0x00, 0x00, 0x2c, 0x00, 0x00, 0x00, 0x00, 0x01,
    0x00, 0x01, 0x00, 0x00, 0x02, 0x02, 0x44, 0x01, 0x00, 0x3b,
};

static const u8 single_gif[] = {
    0x47, 0x49, 0x46, 0x38, 0x39, 0x61, 0x01, 0x00, 0x01, 0x00, 0x80,
    0x00, 0x00, 0xff, 0x00, 0x00, 0x00, 0x00, 0x00, 0x21, 0xf9, 0x04,
    0x01, 0x00, 0x00, 0x01, 0x00, 0x2c, 0x00, 0x00, 0x00, 0x00, 0x01,
    0x00, 0x01, 0x00, 0x00, 0x02, 0x02, 0x4c, 0x01, 0x00, 0x3b,
};

//
//
//

typedef struct capture {
  mozzarella_animation_info_t info;
  u32 batches;
  u32 counts[4];
  u32 frames;
  u32 delay_nums[4];
  u32 delay_dens[4];
  u32 frame_bytes;
  u8 pixels[4 * 8];
} capture_t;

//
//
//

/**
 * @brief Record GIF animation frames and delays delivered to a callback.
 *
 * @param context The test capture state.
 * @param info Animation metadata.
 * @param frames Delivered frame batch.
 * @param frame_count Number of frames in @p frames.
 * @param err Optional error string, or null.
 *
 * @return Always true.
 */
static b32 on_batch(void *context, const mozzarella_animation_info_t *info,
                    const mozzarella_frame_t *frames, u32 frame_count,
                    string *err) {
  (void)err;
  capture_t *cap = context;
  assert(cap->batches < 4);
  cap->info = *info;
  cap->counts[cap->batches++] = frame_count;

  for (u32 i = 0; i < frame_count; i++) {
    u32 index = cap->frames++;
    assert(index < 4);
    memcpy(cap->pixels + (u64)index * cap->frame_bytes, frames[i].pixels,
           cap->frame_bytes);
    cap->delay_nums[index] = frames[i].delay_num;
    cap->delay_dens[index] = frames[i].delay_den;
  }
  return true;
}

//
//
//

int main(void) {
  capture_t cap = {0};
  string err = {0};

  cap.frame_bytes = 8;
  assert(mozzarella_decode_animation(basic_gif, sizeof(basic_gif), 2, on_batch,
                                     &cap, &err));
  assert(cap.batches == 2 && cap.counts[0] == 2 && cap.counts[1] == 1);
  assert(cap.frames == 3);
  assert(cap.info.width == 2 && cap.info.height == 1);
  assert(cap.info.frame_count == 3 && cap.info.loop_count == 3);

  mozzarella_metadata_t meta = {0};
  err = (string){0};
  assert(mozzarella_probe(basic_gif, sizeof(basic_gif), &meta, &err));
  assert(strcmp(meta.codec, "gif") == 0);
  assert(meta.width == 2 && meta.height == 1);
  assert(meta.frame_count == 3 && meta.loop_count == 3);
  assert(meta.orientation == 0);

  assert(cap.delay_nums[0] == 10 && cap.delay_dens[0] == 100);
  assert(cap.delay_nums[1] == 20 && cap.delay_dens[1] == 100);
  assert(cap.delay_nums[2] == 30 && cap.delay_dens[2] == 100);

  const u8 basic_expected[] = {
      255, 0, 0,   255, 0, 255, 0, 255, 255, 0, 0,   255,
      0,   0, 255, 255, 0, 255, 0, 255, 0,   0, 255, 255,
  };
  assert(memcmp(cap.pixels, basic_expected, sizeof(basic_expected)) == 0);

  cap = (capture_t){0};
  cap.frame_bytes = 8;
  err = (string){0};
  assert(mozzarella_decode_animation(disposal_gif, sizeof(disposal_gif), 2,
                                     on_batch, &cap, &err));
  assert(cap.batches == 2 && cap.counts[0] == 2 && cap.counts[1] == 2);
  assert(cap.frames == 4);
  assert(cap.info.frame_count == 4 && cap.info.loop_count == 1);

  meta = (mozzarella_metadata_t){0};
  err = (string){0};
  assert(mozzarella_probe(disposal_gif, sizeof(disposal_gif), &meta, &err));
  assert(meta.frame_count == 4 && meta.loop_count == 1);

  assert(cap.delay_nums[0] == 5 && cap.delay_dens[0] == 100);
  assert(cap.delay_nums[1] == 6 && cap.delay_dens[1] == 100);
  assert(cap.delay_nums[2] == 7 && cap.delay_dens[2] == 100);
  assert(cap.delay_nums[3] == 8 && cap.delay_dens[3] == 100);

  const u8 disposal_expected[] = {
      255, 0, 0, 255, 0,   255, 0, 255, 0,   0, 255, 255, 0, 255, 0, 255,
      0,   0, 0, 0,   255, 255, 0, 255, 255, 0, 0,   255, 0, 255, 0, 255,
  };
  assert(memcmp(cap.pixels, disposal_expected, sizeof(disposal_expected)) == 0);

  cap = (capture_t){0};
  cap.frame_bytes = 4;
  err = (string){0};
  assert(mozzarella_decode_animation(single_gif, sizeof(single_gif), 1,
                                     on_batch, &cap, &err));
  assert(cap.batches == 1 && cap.counts[0] == 1 && cap.frames == 1);
  assert(cap.info.width == 1 && cap.info.height == 1);
  assert(cap.info.frame_count == 1 && cap.info.loop_count == 1);
  assert(cap.delay_nums[0] == 0 && cap.delay_dens[0] == 1);

  meta = (mozzarella_metadata_t){0};
  err = (string){0};
  assert(mozzarella_probe(single_gif, sizeof(single_gif), &meta, &err));
  assert(meta.width == 1 && meta.height == 1);
  assert(meta.frame_count == 1 && meta.loop_count == 1);
  const u8 transparent[] = {0, 0, 0, 0};
  assert(memcmp(cap.pixels, transparent, sizeof(transparent)) == 0);
  return 0;
}
