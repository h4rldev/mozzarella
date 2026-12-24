/***********************************/

#include <assert.h>
#include <string.h>

#include <htils/arena.h>
#include <htils/basictypes.h>
#include <htils/string.h>

#include <mozzarella/decode.h>
#include <mozzarella/types.h>

/***********************************/

static const char fixture[] =
    "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"2\" height=\"2\" "
    "viewBox=\"0 0 2 2\">"
    "<rect width=\"1\" height=\"1\" fill=\"#ff0000\"/>"
    "<rect x=\"1\" width=\"1\" height=\"1\" fill=\"#00ff00\"/>"
    "<rect y=\"1\" width=\"1\" height=\"1\" fill=\"#0000ff\"/>"
    "<rect x=\"1\" y=\"1\" width=\"1\" height=\"1\" fill=\"#ffffff\" "
    "fill-opacity=\"0.5\"/>"
    "</svg>";

//
//
//

int main(void) {
  arena_t *arena = arena_new(MiB(4), MiB(1));
  mozzarella_image_t image = {0};
  string err = {0};

  assert(strcmp(mozzarella_codec_name((const u8 *)fixture, strlen(fixture)),
                "svg") == 0);
  assert(mozzarella_decode(arena, (const u8 *)fixture, strlen(fixture), &image,
                           &err));
  assert(image.pixels != null);
  assert(image.width == 2 && image.height == 2);
  assert(image.pixels[0] == 255 && image.pixels[1] == 0 &&
         image.pixels[2] == 0 && image.pixels[3] == 255);
  assert(image.pixels[4] == 0 && image.pixels[5] == 255 &&
         image.pixels[6] == 0 && image.pixels[7] == 255);
  assert(image.pixels[8] == 0 && image.pixels[9] == 0 &&
         image.pixels[10] == 255 && image.pixels[11] == 255);
  assert(image.pixels[12] >= 250 && image.pixels[13] >= 250 &&
         image.pixels[14] >= 250 && image.pixels[15] >= 120 &&
         image.pixels[15] <= 135);

  mozzarella_image_t bad = {0};
  string bad_err = {0};
  const char *with_text =
      "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"1\" height=\"1\">"
      "<text>hi</text></svg>";
  assert(!mozzarella_decode(arena, (const u8 *)with_text, strlen(with_text),
                            &bad, &bad_err));
  assert(bad.pixels == null && bad.width == 0 && bad.height == 0);
  assert(bad_err.len > 0);

  bad = (mozzarella_image_t){0};
  bad_err = (string){0};
  const char *with_image =
      "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"1\" height=\"1\">"
      "<image href=\"data:image/png;base64,AAAA\"/></svg>";
  assert(!mozzarella_decode(arena, (const u8 *)with_image, strlen(with_image),
                            &bad, &bad_err));
  assert(bad.pixels == null && bad.width == 0 && bad.height == 0);

  static const char *const banned[] = {
      "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"1\" height=\"1\">"
      "<foreignObject/></svg>",
      "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"1\" height=\"1\">"
      "<feImage/></svg>",
      "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"1\" height=\"1\">"
      "<style>@import url(x);</style></svg>",
      "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"1\" height=\"1\">"
      "<script>alert(1)</script></svg>",
      "<?xml-stylesheet href=\"x\"?><svg "
      "xmlns=\"http://www.w3.org/2000/svg\" width=\"1\" height=\"1\"/>",
  };
  for (u32 i = 0; i < sizeof(banned) / sizeof(banned[0]); i++) {
    bad = (mozzarella_image_t){0};
    bad_err = (string){0};
    assert(!mozzarella_decode(arena, (const u8 *)banned[i], strlen(banned[i]),
                              &bad, &bad_err));
    assert(bad.pixels == null && bad.width == 0 && bad.height == 0);
    assert(bad_err.len > 0);
  }

  static const char with_comment[] =
      "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"1\" height=\"1\">"
      "<!-- <image href=\"x\"/> -->"
      "<rect width=\"1\" height=\"1\" fill=\"#ff0000\"/></svg>";
  image = (mozzarella_image_t){0};
  err = (string){0};
  assert(mozzarella_decode(arena, (const u8 *)with_comment,
                           strlen(with_comment), &image, &err));
  assert(image.pixels != null && image.width == 1 && image.height == 1);
  assert(image.pixels[0] == 255 && image.pixels[3] == 255);

  bad = (mozzarella_image_t){0};
  bad_err = (string){0};
  assert(!mozzarella_decode(arena, (const u8 *)fixture, 20, &bad, &bad_err));
  assert(bad.pixels == null && bad.width == 0 && bad.height == 0);

  arena_free(arena);
  return 0;
}
