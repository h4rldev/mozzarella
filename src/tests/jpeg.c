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
    0xff, 0xd8, 0xff, 0xe0, 0x00, 0x10, 0x4a, 0x46, 0x49, 0x46, 0x00, 0x01,
    0x01, 0x00, 0x00, 0x01, 0x00, 0x01, 0x00, 0x00, 0xff, 0xdb, 0x00, 0x43,
    0x00, 0x10, 0x0b, 0x0c, 0x0e, 0x0c, 0x0a, 0x10, 0x0e, 0x0d, 0x0e, 0x12,
    0x11, 0x10, 0x13, 0x18, 0x28, 0x1a, 0x18, 0x16, 0x16, 0x18, 0x31, 0x23,
    0x25, 0x1d, 0x28, 0x3a, 0x33, 0x3d, 0x3c, 0x39, 0x33, 0x38, 0x37, 0x40,
    0x48, 0x5c, 0x4e, 0x40, 0x44, 0x57, 0x45, 0x37, 0x38, 0x50, 0x6d, 0x51,
    0x57, 0x5f, 0x62, 0x67, 0x68, 0x67, 0x3e, 0x4d, 0x71, 0x79, 0x70, 0x64,
    0x78, 0x5c, 0x65, 0x67, 0x63, 0xff, 0xc0, 0x00, 0x0b, 0x08, 0x00, 0x01,
    0x00, 0x01, 0x01, 0x01, 0x11, 0x00, 0xff, 0xc4, 0x00, 0x14, 0x00, 0x01,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0xff, 0xc4, 0x00, 0x14, 0x10, 0x01, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0xff, 0xda, 0x00, 0x08, 0x01, 0x01, 0x00, 0x00, 0x3f, 0x00,
    0x3f, 0xff, 0xd9,
};

static const u8 jpeg_app1_exif_template[] = {
    0xff, 0xe1, 0x00, 0x22, 0x45, 0x78, 0x69, 0x66, 0x00, 0x00, 0x49, 0x49,
    0x2a, 0x00, 0x08, 0x00, 0x00, 0x00, 0x01, 0x00, 0x12, 0x01, 0x03, 0x00,
    0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};

//
//
//

/**
 * @brief Insert an EXIF orientation APP1 segment into a JPEG fixture.
 *
 * @param out Destination fixture buffer.
 * @param orientation The orientation value to write.
 *
 * @return The total fixture size in bytes.
 */
static u64 make_jpeg_with_exif(u8 *out, u8 orientation) {
  memcpy(out, fixture, 2);
  memcpy(out + 2, jpeg_app1_exif_template, sizeof(jpeg_app1_exif_template));
  out[2 + 28] = orientation;
  memcpy(out + 2 + sizeof(jpeg_app1_exif_template), fixture + 2,
         sizeof(fixture) - 2);
  return sizeof(fixture) + sizeof(jpeg_app1_exif_template);
}

//
//
//

int main(void) {
  arena_t *arena = arena_new(MiB(4), MiB(1));
  mozzarella_image_t image = {0};
  string err = {0};

  assert(strcmp(mozzarella_codec_name(fixture, sizeof(fixture)), "jpeg") == 0);
  assert(mozzarella_decode(arena, fixture, sizeof(fixture), &image, &err));
  assert(image.pixels != null);
  assert(image.width == 1 && image.height == 1);
  assert(image.pixels[0] > 120 && image.pixels[0] < 136);
  assert(image.pixels[0] == image.pixels[1]);
  assert(image.pixels[1] == image.pixels[2]);
  assert(image.pixels[3] == 255);

  mozzarella_metadata_t meta = {0};
  err = (string){0};
  assert(mozzarella_probe(fixture, sizeof(fixture), &meta, &err));
  assert(strcmp(meta.codec, "jpeg") == 0);
  assert(meta.width == 1 && meta.height == 1);
  assert(meta.frame_count == 1 && meta.loop_count == 1);
  assert(meta.orientation == 0);

  const u8 base_pixels[] = {image.pixels[0], image.pixels[1], image.pixels[2],
                            image.pixels[3]};
  u8 with_exif[sizeof(fixture) + sizeof(jpeg_app1_exif_template)];
  for (u8 orientation = 1; orientation <= 8; orientation++) {
    u64 size = make_jpeg_with_exif(with_exif, orientation);
    assert(size == sizeof(with_exif));

    mozzarella_metadata_t exif_meta = {0};
    err = (string){0};
    assert(mozzarella_probe(with_exif, size, &exif_meta, &err));
    assert(strcmp(exif_meta.codec, "jpeg") == 0);
    assert(exif_meta.width == 1 && exif_meta.height == 1);
    assert(exif_meta.frame_count == 1 && exif_meta.loop_count == 1);
    assert(exif_meta.orientation == orientation);

    mozzarella_image_t oriented = {0};
    err = (string){0};
    assert(mozzarella_decode(arena, with_exif, size, &oriented, &err));
    assert(oriented.width == 1 && oriented.height == 1);
    assert(memcmp(oriented.pixels, base_pixels, sizeof(base_pixels)) == 0);
  }

  u64 malformed_size = make_jpeg_with_exif(with_exif, 9);
  meta = (mozzarella_metadata_t){0};
  err = (string){0};
  assert(mozzarella_probe(with_exif, malformed_size, &meta, &err));
  assert(strcmp(meta.codec, "jpeg") == 0);
  assert(meta.orientation == 0);
  mozzarella_image_t malformed_decode = {0};
  err = (string){0};
  assert(mozzarella_decode(arena, with_exif, malformed_size, &malformed_decode,
                           &err));
  assert(memcmp(malformed_decode.pixels, base_pixels, sizeof(base_pixels)) ==
         0);

  with_exif[2 + 10] = 'X';
  with_exif[2 + 11] = 'X';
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

  mozzarella_image_t bad = {0};
  string bad_err = {0};
  assert(!mozzarella_decode(arena, fixture, 20, &bad, &bad_err));
  assert(bad.pixels == null && bad.width == 0 && bad.height == 0);
  assert(bad_err.len > 0);

  arena_free(arena);
  return 0;
}
