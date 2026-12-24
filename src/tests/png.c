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
    0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a, 0x00, 0x00, 0x00,
    0x0d, 0x49, 0x48, 0x44, 0x52, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00,
    0x00, 0x02, 0x08, 0x06, 0x00, 0x00, 0x00, 0x72, 0xb6, 0x0d, 0x24,
    0x00, 0x00, 0x00, 0x14, 0x49, 0x44, 0x41, 0x54, 0x78, 0x9c, 0x63,
    0xf8, 0xcf, 0xc0, 0xf0, 0x1f, 0x08, 0x1b, 0x18, 0xc0, 0x34, 0x10,
    0x00, 0x00, 0x3f, 0xd7, 0x08, 0x79, 0x8f, 0x13, 0x8a, 0x8a, 0x00,
    0x00, 0x00, 0x00, 0x49, 0x45, 0x4e, 0x44, 0xae, 0x42, 0x60, 0x82,
};

static const u8 png_exif_tiff_template[] = {
    0x49, 0x49, 0x2a, 0x00, 0x08, 0x00, 0x00, 0x00, 0x01,
    0x00, 0x12, 0x01, 0x03, 0x00, 0x01, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};

//
//
//

/**
 * @brief Compute a PNG CRC-32 over test chunk bytes.
 *
 * @param bytes The chunk type and data bytes.
 * @param size The byte count to include.
 *
 * @return The computed CRC.
 */
static u32 png_crc32(const u8 *bytes, u64 size) {
  u32 crc = 0xffffffffu;
  for (u64 i = 0; i < size; i++) {
    crc ^= bytes[i];
    for (int bit = 0; bit < 8; bit++)
      crc = (crc >> 1) ^ (0xedb88320u & (0u - (crc & 1u)));
  }
  return ~crc;
}

//
//
//

/**
 * @brief Write the CRC for the embedded PNG eXIf chunk.
 *
 * @param png The mutable PNG fixture bytes.
 */
static void png_write_exif_crc(u8 *png) {
  u32 crc = png_crc32(png + 37, 30);
  png[67] = (u8)(crc >> 24);
  png[68] = (u8)(crc >> 16);
  png[69] = (u8)(crc >> 8);
  png[70] = (u8)crc;
}

//
//
//

/**
 * @brief Insert an eXIf chunk with an orientation into a PNG fixture.
 *
 * @param out Destination fixture buffer.
 * @param orientation The orientation value to write.
 *
 * @return The total fixture size in bytes.
 */
static u64 make_png_with_exif(u8 *out, u8 orientation) {
  static const u8 chunk_prefix[] = {0x00, 0x00, 0x00, 0x1a, 'e', 'X', 'I', 'f'};
  memcpy(out, fixture, 33);
  memcpy(out + 33, chunk_prefix, sizeof(chunk_prefix));
  memcpy(out + 41, png_exif_tiff_template, sizeof(png_exif_tiff_template));
  out[41 + 18] = orientation;
  png_write_exif_crc(out);
  memcpy(out + 71, fixture + 33, sizeof(fixture) - 33);
  return sizeof(fixture) + 38;
}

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

  mozzarella_metadata_t meta = {0};
  err = (string){0};
  assert(mozzarella_probe(fixture, sizeof(fixture), &meta, &err));
  assert(strcmp(meta.codec, "png") == 0);
  assert(meta.width == 2 && meta.height == 2);
  assert(meta.frame_count == 1 && meta.loop_count == 1);
  assert(meta.orientation == 0);

  u8 base_pixels[16];
  memcpy(base_pixels, image.pixels, sizeof(base_pixels));
  u8 with_exif[sizeof(fixture) + 38];
  for (u8 orientation = 1; orientation <= 8; orientation++) {
    u64 size = make_png_with_exif(with_exif, orientation);
    assert(size == sizeof(with_exif));

    mozzarella_metadata_t exif_meta = {0};
    err = (string){0};
    assert(mozzarella_probe(with_exif, size, &exif_meta, &err));
    assert(strcmp(exif_meta.codec, "png") == 0);
    assert(exif_meta.width == 2 && exif_meta.height == 2);
    assert(exif_meta.frame_count == 1 && exif_meta.loop_count == 1);
    assert(exif_meta.orientation == orientation);

    mozzarella_image_t oriented = {0};
    err = (string){0};
    assert(mozzarella_decode(arena, with_exif, size, &oriented, &err));
    assert(oriented.width == 2 && oriented.height == 2);
    assert(memcmp(oriented.pixels, base_pixels, sizeof(base_pixels)) == 0);
  }

  u64 malformed_size = make_png_with_exif(with_exif, 9);
  meta = (mozzarella_metadata_t){0};
  err = (string){0};
  assert(mozzarella_probe(with_exif, malformed_size, &meta, &err));
  assert(strcmp(meta.codec, "png") == 0);
  assert(meta.orientation == 0);
  mozzarella_image_t malformed_decode = {0};
  err = (string){0};
  assert(mozzarella_decode(arena, with_exif, malformed_size, &malformed_decode,
                           &err));
  assert(memcmp(malformed_decode.pixels, base_pixels, sizeof(base_pixels)) ==
         0);

  with_exif[41] = 'X';
  with_exif[42] = 'X';
  png_write_exif_crc(with_exif);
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
  assert(!mozzarella_decode(arena, fixture, 50, &bad, &bad_err));
  assert(bad.pixels == null && bad.width == 0 && bad.height == 0);
  assert(bad_err.len > 0);

  arena_free(arena);
  return 0;
}
