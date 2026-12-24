/***********************************/

#include <assert.h>
#include <string.h>

#include <htils/arena.h>
#include <htils/basictypes.h>
#include <htils/string.h>

#include <mozzarella/decode.h>
#include <mozzarella/types.h>

/***********************************/

static const char p1[] = "P1\n2 2\n0 1\n1 0\n";
static const char p2[] = "P2 # comment\n2 1\n15\n0 8\n";
static const char p3[] = "P3\n2 1\n255\n255 0 0 0 128 255\n";
static const u8 p4[] = {'P', '4', '\n', '2', ' ', '2', '\n', 0x40, 0x80};
static const u8 p5[] = {'P', '5', '\n', '2',  ' ',  '1', '\n',
                        '2', '5', '5',  '\n', 0x00, 0x80};
static const u8 p6[] = {'P', '6',  '\n', '2', ' ', '1', '\n', '2', '5',
                        '5', '\n', 255,  0,   0,   0,   128,  255};
static const u8 p5_16[] = {'P', '5', '\n', '2',  ' ',  '1',  '\n', '1',
                           '0', '0', '0',  '\n', 0x03, 0xe8, 0x01, 0xf4};

//
//
//

int main(void) {
  arena_t *arena = arena_new(MiB(4), MiB(1));
  mozzarella_image_t image = {0};
  string err = {0};

  assert(strcmp(mozzarella_codec_name((const u8 *)p1, strlen(p1)), "pnm") == 0);
  assert(mozzarella_decode(arena, (const u8 *)p1, strlen(p1), &image, &err));
  assert(image.pixels != null && image.width == 2 && image.height == 2);
  assert(image.pixels[0] == 255 && image.pixels[3] == 255);
  assert(image.pixels[4] == 0 && image.pixels[7] == 255);
  assert(image.pixels[8] == 0 && image.pixels[11] == 255);
  assert(image.pixels[12] == 255 && image.pixels[15] == 255);

  assert(strcmp(mozzarella_codec_name((const u8 *)p2, strlen(p2)), "pnm") == 0);
  assert(mozzarella_decode(arena, (const u8 *)p2, strlen(p2), &image, &err));
  assert(image.width == 2 && image.height == 1);
  assert(image.pixels[0] == 0 && image.pixels[3] == 255);
  assert(image.pixels[4] == 136 && image.pixels[5] == 136 &&
         image.pixels[6] == 136 && image.pixels[7] == 255);

  assert(strcmp(mozzarella_codec_name((const u8 *)p3, strlen(p3)), "pnm") == 0);
  assert(mozzarella_decode(arena, (const u8 *)p3, strlen(p3), &image, &err));
  assert(image.width == 2 && image.height == 1);
  assert(image.pixels[0] == 255 && image.pixels[1] == 0 &&
         image.pixels[2] == 0 && image.pixels[3] == 255);
  assert(image.pixels[4] == 0 && image.pixels[5] == 128 &&
         image.pixels[6] == 255 && image.pixels[7] == 255);

  assert(strcmp(mozzarella_codec_name(p4, sizeof(p4)), "pnm") == 0);
  assert(mozzarella_decode(arena, p4, sizeof(p4), &image, &err));
  assert(image.width == 2 && image.height == 2);
  assert(image.pixels[0] == 255 && image.pixels[4] == 0 &&
         image.pixels[8] == 0 && image.pixels[12] == 255);

  assert(strcmp(mozzarella_codec_name(p5, sizeof(p5)), "pnm") == 0);
  assert(mozzarella_decode(arena, p5, sizeof(p5), &image, &err));
  assert(image.width == 2 && image.height == 1);
  assert(image.pixels[0] == 0 && image.pixels[3] == 255);
  assert(image.pixels[4] == 128 && image.pixels[5] == 128 &&
         image.pixels[6] == 128 && image.pixels[7] == 255);

  assert(strcmp(mozzarella_codec_name(p6, sizeof(p6)), "pnm") == 0);
  assert(mozzarella_decode(arena, p6, sizeof(p6), &image, &err));
  assert(image.width == 2 && image.height == 1);
  assert(image.pixels[0] == 255 && image.pixels[1] == 0 &&
         image.pixels[2] == 0 && image.pixels[3] == 255);
  assert(image.pixels[4] == 0 && image.pixels[5] == 128 &&
         image.pixels[6] == 255 && image.pixels[7] == 255);

  assert(mozzarella_decode(arena, p5_16, sizeof(p5_16), &image, &err));
  assert(image.width == 2 && image.height == 1);
  assert(image.pixels[0] == 255 && image.pixels[3] == 255);
  assert(image.pixels[4] == 128 && image.pixels[7] == 255);

  static const u8 p4_odd[] = {'P', '4', '\n', '3', ' ', '1', '\n', 0xa0};
  assert(mozzarella_decode(arena, p4_odd, sizeof(p4_odd), &image, &err));
  assert(image.width == 3 && image.height == 1);
  assert(image.pixels[0] == 0 && image.pixels[4] == 255 &&
         image.pixels[8] == 0);

  static const u8 p5_max1[] = {'P',  '5', '\n', '2',  ' ', '1',
                               '\n', '1', '\n', 0x00, 0x01};
  assert(mozzarella_decode(arena, p5_max1, sizeof(p5_max1), &image, &err));
  assert(image.pixels[0] == 0 && image.pixels[4] == 255);

  static const u8 p6_16[] = {'P',  '6',  '\n', '1',  ' ', '1',  '\n',
                             '6',  '5',  '5',  '3',  '5', '\n', 0xff,
                             0xff, 0x80, 0x00, 0x00, 0x00};
  assert(mozzarella_decode(arena, p6_16, sizeof(p6_16), &image, &err));
  assert(image.pixels[0] == 255 && image.pixels[1] == 128 &&
         image.pixels[2] == 0 && image.pixels[3] == 255);

  static const char p2_comment[] = "P2\n2 1\n15\n0 # comment\n15\n";
  assert(mozzarella_decode(arena, (const u8 *)p2_comment, strlen(p2_comment),
                           &image, &err));
  assert(image.pixels[0] == 0 && image.pixels[4] == 255);

  mozzarella_image_t bad = {0};
  string bad_err = {0};
  assert(!mozzarella_decode(arena, p6, sizeof(p6) - 1, &bad, &bad_err));
  assert(bad.pixels == null && bad.width == 0 && bad.height == 0);
  assert(bad_err.len > 0);

  bad = (mozzarella_image_t){0};
  bad_err = (string){0};
  static const char bad_sample[] = "P2\n1 1\n15\n16\n";
  assert(!mozzarella_decode(arena, (const u8 *)bad_sample, strlen(bad_sample),
                            &bad, &bad_err));
  assert(bad.pixels == null && bad.width == 0 && bad.height == 0);
  assert(bad_err.len > 0);

  bad = (mozzarella_image_t){0};
  bad_err = (string){0};
  static const char bad_bit[] = "P1\n1 1\n2\n";
  assert(!mozzarella_decode(arena, (const u8 *)bad_bit, strlen(bad_bit), &bad,
                            &bad_err));
  assert(bad.pixels == null && bad.width == 0 && bad.height == 0);
  assert(bad_err.len > 0);

  static const u8 bad_sample_bin[] = {'P',  '5', '\n', '1',  ' ', '1',
                                      '\n', '1', '5',  '\n', 16};
  bad = (mozzarella_image_t){0};
  bad_err = (string){0};
  assert(!mozzarella_decode(arena, bad_sample_bin, sizeof(bad_sample_bin), &bad,
                            &bad_err));
  assert(bad.pixels == null && bad.width == 0 && bad.height == 0 &&
         bad_err.len > 0);

  static const u8 bad_odd[] = {'P', '4', '\n', '3', ' ', '1', '\n'};
  bad = (mozzarella_image_t){0};
  bad_err = (string){0};
  assert(!mozzarella_decode(arena, bad_odd, sizeof(bad_odd), &bad, &bad_err));
  assert(bad.pixels == null && bad_err.len > 0);

  arena_free(arena);
  return 0;
}
