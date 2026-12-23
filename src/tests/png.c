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
    0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a, 0x00, 0x00, 0x00,
    0x0d, 0x49, 0x48, 0x44, 0x52, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00,
    0x00, 0x02, 0x08, 0x06, 0x00, 0x00, 0x00, 0x72, 0xb6, 0x0d, 0x24,
    0x00, 0x00, 0x00, 0x14, 0x49, 0x44, 0x41, 0x54, 0x78, 0x9c, 0x63,
    0xf8, 0xcf, 0xc0, 0xf0, 0x1f, 0x08, 0x1b, 0x18, 0xc0, 0x34, 0x10,
    0x00, 0x00, 0x3f, 0xd7, 0x08, 0x79, 0x8f, 0x13, 0x8a, 0x8a, 0x00,
    0x00, 0x00, 0x00, 0x49, 0x45, 0x4e, 0x44, 0xae, 0x42, 0x60, 0x82,
};

//
//
//

int main(void) {
  arena_t *arena = arena_new(MiB(4), MiB(1));
  mozzarella_image_t image = {0};
  string err = {0};

  assert(strcmp(mozzarella_codec_name(fixture, sizeof(fixture)), "png") == 0);
  assert(mozzarella_decode(arena, fixture, sizeof(fixture), &image, &err));
  assert(image.pixels != null);
  assert(image.width == 2);
  assert(image.height == 2);
  assert(image.pixels[0] == 255 && image.pixels[1] == 0 &&
         image.pixels[2] == 0 && image.pixels[3] == 255);
  assert(image.pixels[4] == 0 && image.pixels[5] == 255 &&
         image.pixels[6] == 0 && image.pixels[7] == 128);
  assert(image.pixels[8] == 0 && image.pixels[9] == 0 &&
         image.pixels[10] == 255 && image.pixels[11] == 0);
  assert(image.pixels[12] == 255 && image.pixels[13] == 255 &&
         image.pixels[14] == 255 && image.pixels[15] == 255);

  mozzarella_image_t bad = {0};
  string bad_err = {0};
  assert(!mozzarella_decode(arena, fixture, 50, &bad, &bad_err));
  assert(bad.pixels == null && bad.width == 0 && bad.height == 0);
  assert(bad_err.len > 0);

  arena_free(arena);
  return 0;
}
