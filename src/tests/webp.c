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
    0x52, 0x49, 0x46, 0x46, 0x30, 0x00, 0x00, 0x00, 0x57, 0x45, 0x42, 0x50,
    0x56, 0x50, 0x38, 0x4c, 0x23, 0x00, 0x00, 0x00, 0x2f, 0x01, 0x40, 0x00,
    0x10, 0x1f, 0x30, 0xff, 0x02, 0x82, 0x22, 0xff, 0x47, 0xdb, 0x7f, 0x01,
    0x41, 0xd1, 0x75, 0xcb, 0x05, 0x37, 0x25, 0x41, 0x4d, 0xdb, 0x06, 0x2c,
    0x7e, 0x93, 0x8e, 0x88, 0xfe, 0xc7, 0x01, 0x00,
};

//
//
//

int main(void) {
  arena_t *arena = arena_new(MiB(4), MiB(1));
  mozzarella_image_t image = {0};
  string err = {0};

  assert(strcmp(mozzarella_codec_name(fixture, sizeof(fixture)), "webp") == 0);
  assert(mozzarella_decode(arena, fixture, sizeof(fixture), &image, &err));
  assert(image.pixels != null);
  assert(image.width == 2 && image.height == 2);
  assert(image.pixels[0] == 255 && image.pixels[1] == 0 &&
         image.pixels[2] == 0 && image.pixels[3] == 255);
  assert(image.pixels[4] == 0 && image.pixels[5] == 255 &&
         image.pixels[6] == 0 && image.pixels[7] == 128);
  assert(image.pixels[8] == 0 && image.pixels[9] == 0 &&
         image.pixels[10] == 255 && image.pixels[11] == 255);
  assert(image.pixels[12] == 255 && image.pixels[13] == 255 &&
         image.pixels[14] == 255 && image.pixels[15] == 255);

  mozzarella_image_t bad = {0};
  string bad_err = {0};
  assert(!mozzarella_decode(arena, fixture, 20, &bad, &bad_err));
  assert(bad.pixels == null && bad.width == 0 && bad.height == 0);
  assert(bad_err.len > 0);

  arena_free(arena);
  return 0;
}
