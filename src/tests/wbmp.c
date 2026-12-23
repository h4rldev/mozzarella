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
    0x00, 0x00, 0x02, 0x02, 0x80, 0x40,
};

//
//
//

int main(void) {
  arena_t *arena = arena_new(MiB(4), MiB(1));
  mozzarella_image_t image = {0};
  string err = {0};

  assert(strcmp(mozzarella_codec_name(fixture, sizeof(fixture)), "wbmp") == 0);
  assert(mozzarella_decode(arena, fixture, sizeof(fixture), &image, &err));
  assert(image.pixels != null);
  assert(image.width == 2);
  assert(image.height == 2);
  assert(image.pixels[0] == 255 && image.pixels[1] == 255 &&
         image.pixels[2] == 255 && image.pixels[3] == 255);
  assert(image.pixels[4] == 0 && image.pixels[5] == 0 && image.pixels[6] == 0 &&
         image.pixels[7] == 255);
  assert(image.pixels[8] == 0 && image.pixels[9] == 0 &&
         image.pixels[10] == 0 && image.pixels[11] == 255);
  assert(image.pixels[12] == 255 && image.pixels[13] == 255 &&
         image.pixels[14] == 255 && image.pixels[15] == 255);

  mozzarella_image_t bad = {0};
  string bad_err = {0};
  assert(!mozzarella_decode(arena, fixture, 5, &bad, &bad_err));
  assert(bad.pixels == null && bad.width == 0 && bad.height == 0);
  assert(bad_err.len > 0);

  arena_free(arena);
  return 0;
}
