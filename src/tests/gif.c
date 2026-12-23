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
    0x47, 0x49, 0x46, 0x38, 0x39, 0x61, 0x01, 0x00, 0x01, 0x00, 0x80,
    0x00, 0x00, 0xff, 0x00, 0x00, 0x00, 0x00, 0x00, 0x21, 0xf9, 0x04,
    0x01, 0x00, 0x00, 0x01, 0x00, 0x2c, 0x00, 0x00, 0x00, 0x00, 0x01,
    0x00, 0x01, 0x00, 0x00, 0x02, 0x02, 0x4c, 0x01, 0x00, 0x3b,
};

//
//
//

int main(void) {
  arena_t *arena = arena_new(MiB(4), MiB(1));
  mozzarella_image_t image = {0};
  string err = {0};

  assert(strcmp(mozzarella_codec_name(fixture, sizeof(fixture)), "gif") == 0);
  assert(mozzarella_decode(arena, fixture, sizeof(fixture), &image, &err));
  assert(image.pixels != null);
  assert(image.width == 1);
  assert(image.height == 1);
  assert(image.pixels[0] == 0 && image.pixels[1] == 0 && image.pixels[2] == 0 &&
         image.pixels[3] == 0);

  mozzarella_image_t bad = {0};
  string bad_err = {0};
  assert(!mozzarella_decode(arena, fixture, 30, &bad, &bad_err));
  assert(bad.pixels == null && bad.width == 0 && bad.height == 0);
  assert(bad_err.len > 0);

  arena_free(arena);
  return 0;
}
