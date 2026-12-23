/***********************************/

#include <assert.h>
#include <string.h>

#include <htils/arena.h>
#include <htils/basictypes.h>
#include <htils/string.h>

#include <mozzarella/decode.h>
#include <mozzarella/types.h>

/***********************************/

static const u8 rgba[] = {
    'P', '7',  '\n', '#',  ' ', 'p', 'a',  'm', '\n', '\n', 'W', 'I', 'D',  'T',
    'H', ' ',  '2',  '\n', 'H', 'E', 'I',  'G', 'H',  'T',  ' ', '1', '\n', 'D',
    'E', 'P',  'T',  'H',  ' ', '4', '\n', 'M', 'A',  'X',  'V', 'A', 'L',  ' ',
    '2', '5',  '5',  '\n', 'T', 'U', 'P',  'L', 'T',  'Y',  'P', 'E', ' ',  'R',
    'G', 'B',  '_',  'A',  'L', 'P', 'H',  'A', '\n', 'E',  'N', 'D', 'H',  'D',
    'R', '\n', 255,  0,    0,   255, 0,    255, 0,    128,
};

static const u8 gray16[] = {
    'P',  '7',  '\n', 'W', 'I', 'D', 'T',  'H',  ' ',  '2',  '\n', 'H',  'E',
    'I',  'G',  'H',  'T', ' ', '1', '\n', 'D',  'E',  'P',  'T',  'H',  ' ',
    '1',  '\n', 'M',  'A', 'X', 'V', 'A',  'L',  ' ',  '1',  '0',  '0',  '0',
    '\n', 'E',  'N',  'D', 'H', 'D', 'R',  '\n', 0x03, 0xe8, 0x01, 0xf4,
};

//
//
//

int main(void) {
  arena_t *arena = arena_new(MiB(4), MiB(1));
  mozzarella_image_t image = {0};
  string err = {0};

  assert(strcmp(mozzarella_codec_name(rgba, sizeof(rgba)), "pam") == 0);
  assert(mozzarella_decode(arena, rgba, sizeof(rgba), &image, &err));
  assert(image.pixels != null && image.width == 2 && image.height == 1);
  assert(image.pixels[0] == 255 && image.pixels[1] == 0 &&
         image.pixels[2] == 0 && image.pixels[3] == 255);
  assert(image.pixels[4] == 0 && image.pixels[5] == 255 &&
         image.pixels[6] == 0 && image.pixels[7] == 128);

  assert(strcmp(mozzarella_codec_name(gray16, sizeof(gray16)), "pam") == 0);
  assert(mozzarella_decode(arena, gray16, sizeof(gray16), &image, &err));
  assert(image.width == 2 && image.height == 1);
  assert(image.pixels[0] == 255 && image.pixels[1] == 255 &&
         image.pixels[2] == 255 && image.pixels[3] == 255);
  assert(image.pixels[4] == 128 && image.pixels[5] == 128 &&
         image.pixels[6] == 128 && image.pixels[7] == 255);

  mozzarella_image_t bad = {0};
  string bad_err = {0};
  assert(!mozzarella_decode(arena, rgba, sizeof(rgba) - 1, &bad, &bad_err));
  assert(bad.pixels == null && bad.width == 0 && bad.height == 0);
  assert(bad_err.len > 0);

  bad = (mozzarella_image_t){0};
  bad_err = (string){0};
  static const char bad_sample[] =
      "P7\nWIDTH 1\nHEIGHT 1\nDEPTH 3\nMAXVAL 15\nENDHDR\n\x10\x08\x00";
  assert(!mozzarella_decode(arena, (const u8 *)bad_sample,
                            sizeof(bad_sample) - 1, &bad, &bad_err));
  assert(bad.pixels == null && bad.width == 0 && bad.height == 0);
  assert(bad_err.len > 0);

  bad = (mozzarella_image_t){0};
  bad_err = (string){0};
  static const char bad_tuple[] = "P7\nWIDTH 1\nHEIGHT 1\nDEPTH 4\nMAXVAL 255\n"
                                  "TUPLTYPE RGB\nENDHDR\n";
  assert(!mozzarella_decode(arena, (const u8 *)bad_tuple, sizeof(bad_tuple) - 1,
                            &bad, &bad_err));
  assert(bad.pixels == null && bad.width == 0 && bad.height == 0);
  assert(bad_err.len > 0);

  arena_free(arena);
  return 0;
}
