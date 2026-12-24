/***********************************/

#include <assert.h>
#include <string.h>

#include <htils/arena.h>
#include <htils/basictypes.h>
#include <htils/string.h>

#include <mozzarella/decode.h>
#include <mozzarella/types.h>

/***********************************/

static const u8 fixture[] = {
    0x71, 0x6f, 0x69, 0x66, 0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0x02,
    0x04, 0x00, 0xfe, 0x10, 0x20, 0x30, 0x7f, 0xaa, 0x4d, 0x15, 0xff, 0xc8,
    0x64, 0x32, 0x80, 0xc2, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01,
};

//
//
//

int main(void) {
  arena_t *arena = arena_new(MiB(4), MiB(1));
  mozzarella_image_t image = {0};
  string err = {0};

  assert(strcmp(mozzarella_codec_name(fixture, sizeof(fixture)), "qoi") == 0);
  assert(mozzarella_decode(arena, fixture, sizeof(fixture), &image, &err));
  assert(image.pixels != null);
  assert(image.width == 4 && image.height == 2);

  assert(image.pixels[0] == 16 && image.pixels[1] == 32 &&
         image.pixels[2] == 48 && image.pixels[3] == 255);
  assert(image.pixels[4] == 17 && image.pixels[5] == 33 &&
         image.pixels[6] == 49 && image.pixels[7] == 255);
  assert(image.pixels[8] == 23 && image.pixels[9] == 43 &&
         image.pixels[10] == 64 && image.pixels[11] == 255);
  assert(image.pixels[12] == 16 && image.pixels[13] == 32 &&
         image.pixels[14] == 48 && image.pixels[15] == 255);

  for (u32 i = 4; i < 8; i++) {
    const u8 *pixel = image.pixels + i * 4u;
    assert(pixel[0] == 200 && pixel[1] == 100 && pixel[2] == 50 &&
           pixel[3] == 128);
  }

  mozzarella_image_t bad = {0};
  string bad_err = {0};
  assert(!mozzarella_decode(arena, fixture, 25, &bad, &bad_err));
  assert(bad.pixels == null && bad.width == 0 && bad.height == 0);
  assert(bad_err.len > 0);

  u8 bad_case[sizeof(fixture)];
  memcpy(bad_case, fixture, sizeof(bad_case));
  bad_case[12] = 2;
  bad = (mozzarella_image_t){0};
  bad_err = (string){0};
  assert(!mozzarella_decode(arena, bad_case, sizeof(bad_case), &bad, &bad_err));
  assert(bad.pixels == null && bad_err.len > 0);

  memcpy(bad_case, fixture, sizeof(bad_case));
  bad_case[13] = 2;
  bad = (mozzarella_image_t){0};
  bad_err = (string){0};
  assert(!mozzarella_decode(arena, bad_case, sizeof(bad_case), &bad, &bad_err));
  assert(bad.pixels == null && bad_err.len > 0);

  static const u8 run_overflow[] = {
      0x71, 0x6f, 0x69, 0x66, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x01,
      0x04, 0x00, 0xc1, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01,
  };
  bad = (mozzarella_image_t){0};
  bad_err = (string){0};
  assert(!mozzarella_decode(arena, run_overflow, sizeof(run_overflow), &bad,
                            &bad_err));
  assert(bad.pixels == null && bad_err.len > 0);

  static const u8 truncated_rgba[] = {
      0x71, 0x6f, 0x69, 0x66, 0x00, 0x00, 0x00, 0x01, 0x00,
      0x00, 0x00, 0x01, 0x04, 0x00, 0xff, 0x01, 0x02,
  };
  bad = (mozzarella_image_t){0};
  bad_err = (string){0};
  assert(!mozzarella_decode(arena, truncated_rgba, sizeof(truncated_rgba), &bad,
                            &bad_err));
  assert(bad.pixels == null && bad_err.len > 0);

  arena_free(arena);
  return 0;
}
