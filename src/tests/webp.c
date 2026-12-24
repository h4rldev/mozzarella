/***********************************/

#include <assert.h>
#include <string.h>

#include <htils/arena.h>
#include <htils/basictypes.h>
#include <htils/string.h>

#include <mozzarella/decode.h>
#include <mozzarella/probe.h>
#include <mozzarella/types.h>

/***********************************/

static const u8 fixture[] = {
    0x52, 0x49, 0x46, 0x46, 0x30, 0x00, 0x00, 0x00, 0x57, 0x45, 0x42, 0x50,
    0x56, 0x50, 0x38, 0x4c, 0x23, 0x00, 0x00, 0x00, 0x2f, 0x01, 0x40, 0x00,
    0x10, 0x1f, 0x30, 0xff, 0x02, 0x82, 0x22, 0xff, 0x47, 0xdb, 0x7f, 0x01,
    0x41, 0xd1, 0x75, 0xcb, 0x05, 0x37, 0x25, 0x41, 0x4d, 0xdb, 0x06, 0x2c,
    0x7e, 0x93, 0x8e, 0x88, 0xfe, 0xc7, 0x01, 0x00,
};

static const u8 webp_vp8x[] = {
    0x56, 0x50, 0x38, 0x58, 0x0a, 0x00, 0x00, 0x00, 0x08,
    0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x01, 0x00, 0x00,
};

static const u8 webp_exif_tiff_template[] = {
    0x49, 0x49, 0x2a, 0x00, 0x08, 0x00, 0x00, 0x00, 0x01,
    0x00, 0x12, 0x01, 0x03, 0x00, 0x01, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};

//
//
//

/**
 * @brief Insert an EXIF orientation chunk into a WebP fixture.
 *
 * @param out Destination fixture buffer.
 * @param orientation The orientation value to write.
 *
 * @return The total fixture size in bytes.
 */
static u64 make_webp_with_exif(u8 *out, u8 orientation) {
  static const u8 exif_prefix[] = {0x45, 0x58, 0x49, 0x46,
                                   0x1a, 0x00, 0x00, 0x00};
  memcpy(out, fixture, 12);
  memcpy(out + 12, webp_vp8x, sizeof(webp_vp8x));
  memcpy(out + 30, fixture + 12, sizeof(fixture) - 12);
  u64 exif_pos = 12 + sizeof(webp_vp8x) + (sizeof(fixture) - 12);
  memcpy(out + exif_pos, exif_prefix, sizeof(exif_prefix));
  memcpy(out + exif_pos + 8, webp_exif_tiff_template,
         sizeof(webp_exif_tiff_template));
  out[exif_pos + 8 + 18] = orientation;
  u64 total = exif_pos + 8 + sizeof(webp_exif_tiff_template);
  u32 riff_size = (u32)(total - 8);
  out[4] = (u8)riff_size;
  out[5] = (u8)(riff_size >> 8);
  out[6] = (u8)(riff_size >> 16);
  out[7] = (u8)(riff_size >> 24);
  return total;
}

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

  mozzarella_metadata_t meta = {0};
  err = (string){0};
  assert(mozzarella_probe(fixture, sizeof(fixture), &meta, &err));
  assert(strcmp(meta.codec, "webp") == 0);
  assert(meta.width == 2 && meta.height == 2);
  assert(meta.frame_count == 1 && meta.loop_count == 1);
  assert(meta.orientation == 0);

  u8 base_pixels[16];
  memcpy(base_pixels, image.pixels, sizeof(base_pixels));
  u8 with_exif[sizeof(fixture) + sizeof(webp_vp8x) + 8 +
               sizeof(webp_exif_tiff_template)];
  for (u8 orientation = 1; orientation <= 8; orientation++) {
    u64 size = make_webp_with_exif(with_exif, orientation);
    assert(size == sizeof(with_exif));

    mozzarella_metadata_t exif_meta = {0};
    err = (string){0};
    assert(mozzarella_probe(with_exif, size, &exif_meta, &err));
    assert(strcmp(exif_meta.codec, "webp") == 0);
    assert(exif_meta.width == 2 && exif_meta.height == 2);
    assert(exif_meta.frame_count == 1 && exif_meta.loop_count == 1);
    assert(exif_meta.orientation == orientation);

    mozzarella_image_t oriented = {0};
    err = (string){0};
    assert(mozzarella_decode(arena, with_exif, size, &oriented, &err));
    assert(oriented.width == 2 && oriented.height == 2);
    assert(memcmp(oriented.pixels, base_pixels, sizeof(base_pixels)) == 0);
  }

  u64 malformed_size = make_webp_with_exif(with_exif, 9);
  meta = (mozzarella_metadata_t){0};
  err = (string){0};
  assert(mozzarella_probe(with_exif, malformed_size, &meta, &err));
  assert(strcmp(meta.codec, "webp") == 0);
  assert(meta.orientation == 0);
  mozzarella_image_t malformed_decode = {0};
  err = (string){0};
  assert(mozzarella_decode(arena, with_exif, malformed_size, &malformed_decode,
                           &err));
  assert(memcmp(malformed_decode.pixels, base_pixels, sizeof(base_pixels)) ==
         0);

  u64 tiff_pos = 12 + sizeof(webp_vp8x) + (sizeof(fixture) - 12) + 8;
  with_exif[tiff_pos] = 'X';
  with_exif[tiff_pos + 1] = 'X';
  meta = (mozzarella_metadata_t){0};
  err = (string){0};
  assert(mozzarella_probe(with_exif, malformed_size, &meta, &err));
  assert(meta.orientation == 0);
  malformed_decode = (mozzarella_image_t){0};
  err = (string){0};
  assert(mozzarella_decode(arena, with_exif, malformed_size, &malformed_decode,
                           &err));
  assert(memcmp(malformed_decode.pixels, base_pixels, sizeof(base_pixels)) ==
         0);

  static const u8 trailing_exif[] = {
      0x45, 0x58, 0x49, 0x46, 0x22, 0x00, 0x00, 0x00, 0x45, 0x58, 0x49,
      0x46, 0x1a, 0x00, 0x00, 0x00, 0x49, 0x49, 0x2a, 0x00, 0x08, 0x00,
      0x00, 0x00, 0x01, 0x00, 0x12, 0x01, 0x03, 0x00, 0x01, 0x00, 0x00,
      0x00, 0x06, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  };
  u8 with_trailing[sizeof(fixture) + sizeof(trailing_exif)];
  memcpy(with_trailing, fixture, sizeof(fixture));
  memcpy(with_trailing + sizeof(fixture), trailing_exif, sizeof(trailing_exif));
  meta = (mozzarella_metadata_t){0};
  err = (string){0};
  assert(mozzarella_probe(with_trailing, sizeof(with_trailing), &meta, &err));
  assert(strcmp(meta.codec, "webp") == 0);
  assert(meta.orientation == 0);

  mozzarella_image_t bad = {0};
  string bad_err = {0};
  assert(!mozzarella_decode(arena, fixture, 20, &bad, &bad_err));
  assert(bad.pixels == null && bad.width == 0 && bad.height == 0);
  assert(bad_err.len > 0);

  arena_free(arena);
  return 0;
}
