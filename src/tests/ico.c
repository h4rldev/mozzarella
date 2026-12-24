/***********************************/

#include <assert.h>
#include <string.h>

#include <htils/arena.h>
#include <htils/basictypes.h>
#include <htils/string.h>

#include <mozzarella/decode.h>
#include <mozzarella/ico.h>
#include <mozzarella/types.h>

/***********************************/

static const u8 ico_png[] = {
    0x00, 0x00, 0x01, 0x00, 0x01, 0x00, 0x02, 0x02, 0x00, 0x00, 0x01,
    0x00, 0x20, 0x00, 0x4d, 0x00, 0x00, 0x00, 0x16, 0x00, 0x00, 0x00,
    0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a, 0x00, 0x00, 0x00,
    0x0d, 0x49, 0x48, 0x44, 0x52, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00,
    0x00, 0x02, 0x08, 0x06, 0x00, 0x00, 0x00, 0x72, 0xb6, 0x0d, 0x24,
    0x00, 0x00, 0x00, 0x14, 0x49, 0x44, 0x41, 0x54, 0x78, 0x9c, 0x63,
    0xf8, 0xcf, 0xc0, 0xf0, 0x1f, 0x08, 0x1b, 0x18, 0xc0, 0x34, 0x10,
    0x00, 0x00, 0x3f, 0xd7, 0x08, 0x79, 0x8f, 0x13, 0x8a, 0x8a, 0x00,
    0x00, 0x00, 0x00, 0x49, 0x45, 0x4e, 0x44, 0xae, 0x42, 0x60, 0x82,
};

static const u8 ico_bmp[] = {
    0x00, 0x00, 0x01, 0x00, 0x01, 0x00, 0x02, 0x02, 0x00, 0x00, 0x01,
    0x00, 0x20, 0x00, 0x40, 0x00, 0x00, 0x00, 0x16, 0x00, 0x00, 0x00,
    0x28, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x04, 0x00, 0x00,
    0x00, 0x01, 0x00, 0x20, 0x00, 0x00, 0x00, 0x00, 0x00, 0x10, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0x00, 0x00, 0xff,
    0xff, 0xff, 0xff, 0xff, 0x00, 0x00, 0xff, 0xff, 0x00, 0xff, 0x00,
    0xff, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};

static const u8 cur_bmp[] = {
    0x00, 0x00, 0x02, 0x00, 0x01, 0x00, 0x02, 0x02, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x40, 0x00, 0x00, 0x00, 0x16, 0x00, 0x00, 0x00,
    0x28, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x04, 0x00, 0x00,
    0x00, 0x01, 0x00, 0x18, 0x00, 0x00, 0x00, 0x00, 0x00, 0x10, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0x00, 0x00, 0xff,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xff, 0x00, 0xff, 0x00, 0x00,
    0x00, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};

//
//
//

/**
 * @brief Write a little-endian 32-bit integer.
 *
 * @param dst Destination bytes.
 * @param value The value to write.
 */
static void put32(u8 *dst, u32 value) {
  dst[0] = (u8)value;
  dst[1] = (u8)(value >> 8);
  dst[2] = (u8)(value >> 16);
  dst[3] = (u8)(value >> 24);
}

//
//
//

/**
 * @brief Build a multi-entry ICO or CUR fixture.
 *
 * @param out Destination fixture buffer.
 * @param type The ICO type field, 1 for ICO or 2 for CUR.
 *
 * @return The total fixture size in bytes.
 */
static u64 make_multi_ico(u8 *out, u16 type) {
  u32 png_size = (u32)sizeof(ico_png) - 22u;
  u32 bmp_size = (u32)sizeof(ico_bmp) - 22u;
  u32 png_offset = 38u;
  u32 bmp_offset = 38u + png_size;

  memset(out, 0, 38u);
  out[2] = (u8)type;
  out[4] = 2;

  out[6] = 2;
  out[7] = 2;
  out[6 + 4] = 1;
  out[6 + 6] = 32;
  put32(out + 6 + 8, png_size);
  put32(out + 6 + 12, png_offset);

  out[22] = 2;
  out[23] = 2;
  out[22 + 4] = 1;
  out[22 + 6] = 32;
  put32(out + 22 + 8, bmp_size);
  put32(out + 22 + 12, bmp_offset);

  memcpy(out + png_offset, ico_png + 22, png_size);
  memcpy(out + bmp_offset, ico_bmp + 22, bmp_size);
  return (u64)bmp_offset + bmp_size;
}

/**
 * @brief Write a little-endian 16-bit integer.
 *
 * @param dst Destination bytes.
 * @param value The value to write.
 */
static void put16(u8 *dst, u16 value) {
  dst[0] = (u8)value;
  dst[1] = (u8)(value >> 8);
}

//
//
//

/**
 * @brief Build an ICO fixture with a single embedded DIB entry.
 *
 * @param out Destination fixture buffer.
 * @param width Directory width byte.
 * @param height Directory height byte.
 * @param bpp Bits per pixel.
 * @param palette_count Number of palette entries.
 * @param palette Palette bytes, or null.
 * @param xor_data Bitmap xor payload bytes.
 * @param xor_size Bitmap xor payload size.
 * @param mask_data Transparency mask bytes.
 * @param mask_size Transparency mask size.
 *
 * @return The total fixture size in bytes.
 */
static u64 make_bmp_ico(u8 *out, u8 width, u8 height, u16 bpp,
                        u32 palette_count, const u8 *palette,
                        const u8 *xor_data, u32 xor_size, const u8 *mask_data,
                        u32 mask_size) {
  u32 dib_size = 40u + palette_count * 4u;
  u32 payload_size = dib_size + xor_size + mask_size;
  memset(out, 0, 22u);
  out[2] = 1;
  out[4] = 1;
  out[6] = width;
  out[7] = height;
  out[12] = (u8)bpp;
  put32(out + 14, payload_size);
  put32(out + 18, 22u);
  u8 *dib = out + 22u;
  put32(dib, 40u);
  put32(dib + 4, width);
  put32(dib + 8, (u32)height * 2u);
  put16(dib + 12, 1);
  put16(dib + 14, bpp);
  put32(dib + 32, palette_count);
  if (palette_count)
    memcpy(dib + 40u, palette, palette_count * 4u);
  if (xor_size)
    memcpy(dib + dib_size, xor_data, xor_size);
  if (mask_size)
    memcpy(dib + dib_size + xor_size, mask_data, mask_size);
  return 22u + payload_size;
}

//
//
//

int main(void) {
  arena_t *arena = arena_new(MiB(4), MiB(1));
  mozzarella_image_t image = {0};
  string err = {0};

  assert(strcmp(mozzarella_codec_name(ico_png, sizeof(ico_png)), "ico") == 0);
  assert(mozzarella_decode(arena, ico_png, sizeof(ico_png), &image, &err));
  assert(image.width == 2 && image.height == 2);
  assert(image.pixels[0] == 255 && image.pixels[1] == 0 &&
         image.pixels[2] == 0 && image.pixels[3] == 255);
  assert(image.pixels[4] == 0 && image.pixels[5] == 255 &&
         image.pixels[6] == 0 && image.pixels[7] == 128);
  assert(image.pixels[8] == 0 && image.pixels[9] == 0 &&
         image.pixels[10] == 255 && image.pixels[11] == 0);
  assert(image.pixels[12] == 255 && image.pixels[13] == 255 &&
         image.pixels[14] == 255 && image.pixels[15] == 255);
  u8 png_pixels[16];
  memcpy(png_pixels, image.pixels, sizeof(png_pixels));

  assert(mozzarella_decode(arena, ico_bmp, sizeof(ico_bmp), &image, &err));
  assert(image.width == 2 && image.height == 2);
  assert(image.pixels[0] == 255 && image.pixels[1] == 0 &&
         image.pixels[2] == 0 && image.pixels[3] == 255);
  assert(image.pixels[4] == 0 && image.pixels[5] == 255 &&
         image.pixels[6] == 0 && image.pixels[7] == 255);
  assert(image.pixels[8] == 0 && image.pixels[9] == 0 &&
         image.pixels[10] == 255 && image.pixels[11] == 255);
  assert(image.pixels[12] == 255 && image.pixels[13] == 255 &&
         image.pixels[14] == 255 && image.pixels[15] == 255);
  u8 bmp_pixels[16];
  memcpy(bmp_pixels, image.pixels, sizeof(bmp_pixels));

  assert(strcmp(mozzarella_codec_name(cur_bmp, sizeof(cur_bmp)), "cur") == 0);
  assert(mozzarella_decode(arena, cur_bmp, sizeof(cur_bmp), &image, &err));
  assert(image.width == 2 && image.height == 2);
  assert(image.pixels[0] == 255 && image.pixels[1] == 0 &&
         image.pixels[2] == 0 && image.pixels[3] == 255);
  assert(image.pixels[4] == 0 && image.pixels[5] == 255 &&
         image.pixels[6] == 0 && image.pixels[7] == 255);
  assert(image.pixels[8] == 0 && image.pixels[9] == 0 &&
         image.pixels[10] == 0 && image.pixels[11] == 0);
  assert(image.pixels[12] == 0 && image.pixels[13] == 0 &&
         image.pixels[14] == 255 && image.pixels[15] == 255);

  u8 multi[38 + sizeof(ico_png) - 22 + sizeof(ico_bmp) - 22];
  mozzarella_ico_entry_t entries[2] = {0};
  u32 count = 0;
  for (u16 type = 1; type <= 2; type++) {
    u64 size = make_multi_ico(multi, type);
    assert(size == sizeof(multi));

    err = (string){0};
    assert(mozzarella_ico_list(multi, size, null, 0, &count, &err));
    assert(count == 2);

    memset(entries, 0, sizeof(entries));
    err = (string){0};
    assert(mozzarella_ico_list(multi, size, entries, 2, &count, &err));
    assert(count == 2);
    assert(entries[0].width == 2 && entries[0].height == 2);
    assert(entries[0].format == MOZZARELLA_ICO_FORMAT_PNG);
    assert(entries[1].width == 2 && entries[1].height == 2);
    assert(entries[1].format == MOZZARELLA_ICO_FORMAT_BMP);

    mozzarella_ico_entry_t one = {0};
    count = 0;
    err = (string){0};
    assert(!mozzarella_ico_list(multi, size, &one, 1, &count, &err));
    assert(count == 0 && err.len > 0);

    mozzarella_image_t selected = {0};
    err = (string){0};
    assert(mozzarella_ico_decode_index(arena, multi, size, 0, &selected, &err));
    assert(selected.width == 2 && selected.height == 2);
    assert(memcmp(selected.pixels, png_pixels, sizeof(png_pixels)) == 0);

    selected = (mozzarella_image_t){0};
    err = (string){0};
    assert(mozzarella_ico_decode_index(arena, multi, size, 1, &selected, &err));
    assert(selected.width == 2 && selected.height == 2);
    assert(memcmp(selected.pixels, bmp_pixels, sizeof(bmp_pixels)) == 0);

    selected = (mozzarella_image_t){0};
    err = (string){0};
    assert(
        !mozzarella_ico_decode_index(arena, multi, size, 2, &selected, &err));
    assert(selected.pixels == null && selected.width == 0 &&
           selected.height == 0);
    assert(err.len > 0);

    selected = (mozzarella_image_t){0};
    err = (string){0};
    assert(
        mozzarella_ico_decode_size(arena, multi, size, 2, 2, &selected, &err));
    assert(selected.width == 2 && selected.height == 2);
    assert(memcmp(selected.pixels, png_pixels, sizeof(png_pixels)) == 0);

    selected = (mozzarella_image_t){0};
    err = (string){0};
    assert(
        !mozzarella_ico_decode_size(arena, multi, size, 3, 3, &selected, &err));
    assert(selected.pixels == null && selected.width == 0 &&
           selected.height == 0);
    assert(err.len > 0);

    selected = (mozzarella_image_t){0};
    err = (string){0};
    assert(mozzarella_decode(arena, multi, size, &selected, &err));
    assert(selected.width == 2 && selected.height == 2);
    assert(memcmp(selected.pixels, png_pixels, sizeof(png_pixels)) == 0);
  }

  u64 broken_size = make_multi_ico(multi, 1);
  put32(multi + 22 + 8, 0);
  mozzarella_image_t broken = {0};
  err = (string){0};
  assert(!mozzarella_ico_decode_index(arena, multi, broken_size, 0, &broken,
                                      &err));
  assert(broken.pixels == null && broken.width == 0 && broken.height == 0);
  assert(err.len > 0);
  broken = (mozzarella_image_t){0};
  err = (string){0};
  assert(!mozzarella_ico_decode_size(arena, multi, broken_size, 2, 2, &broken,
                                     &err));
  assert(broken.pixels == null && broken.width == 0 && broken.height == 0);
  assert(err.len > 0);

  err = (string){0};
  assert(
      !mozzarella_ico_list(ico_png, sizeof(ico_png), entries, 2, null, &err));
  assert(err.len > 0);

  count = 0;
  err = (string){0};
  assert(!mozzarella_ico_list(ico_png, 20, null, 0, &count, &err));
  assert(count == 0 && err.len > 0);

  mozzarella_image_t bad = {0};
  string bad_err = {0};
  assert(!mozzarella_decode(arena, ico_png, 20, &bad, &bad_err));
  assert(bad.pixels == null && bad.width == 0 && bad.height == 0);
  assert(bad_err.len > 0);

  assert(!mozzarella_decode(arena, ico_bmp, 60, &bad, &bad_err));
  assert(bad.pixels == null && bad.width == 0 && bad.height == 0);
  assert(bad_err.len > 0);

  static const u8 palette4[] = {
      0, 0, 255, 0, 0, 255, 0, 0, 255, 0, 0, 0, 0, 0, 0, 0,
  };
  static const u8 xor32_legacy[] = {255, 0, 0, 0, 0, 255, 0, 0};
  static const u8 mask_one_transparent[] = {0x40, 0, 0, 0};
  u8 bmp_case[22 + 40 + 8 + 4];
  u64 bmp_case_size = make_bmp_ico(bmp_case, 2, 1, 32, 0, null, xor32_legacy,
                                   sizeof(xor32_legacy), mask_one_transparent,
                                   sizeof(mask_one_transparent));
  assert(bmp_case_size == sizeof(bmp_case));
  assert(mozzarella_decode(arena, bmp_case, bmp_case_size, &bad, &bad_err));
  assert(bad.pixels[0] == 0 && bad.pixels[1] == 0 && bad.pixels[2] == 255 &&
         bad.pixels[3] == 255);
  assert(bad.pixels[4] == 0 && bad.pixels[5] == 0 && bad.pixels[6] == 0 &&
         bad.pixels[7] == 0);

  static const u8 xor16[] = {0x00, 0x7c, 0xe0, 0x03};
  static const u8 mask_zero[] = {0, 0, 0, 0};
  u8 case16[22 + 40 + 4 + 4];
  u64 case16_size = make_bmp_ico(case16, 2, 1, 16, 0, null, xor16,
                                 sizeof(xor16), mask_zero, sizeof(mask_zero));
  assert(case16_size == sizeof(case16));
  bad = (mozzarella_image_t){0};
  bad_err = (string){0};
  assert(mozzarella_decode(arena, case16, case16_size, &bad, &bad_err));
  assert(bad.pixels[0] == 255 && bad.pixels[1] == 0 && bad.pixels[2] == 0 &&
         bad.pixels[3] == 255);
  assert(bad.pixels[4] == 0 && bad.pixels[5] == 255 && bad.pixels[6] == 0 &&
         bad.pixels[7] == 255);

  static const u8 xor2[] = {0x40, 0, 0, 0};
  u8 case2[22 + 40 + 16 + 4 + 4];
  u64 case2_size = make_bmp_ico(case2, 2, 1, 2, 4, palette4, xor2, sizeof(xor2),
                                mask_zero, sizeof(mask_zero));
  assert(case2_size == sizeof(case2));
  bad = (mozzarella_image_t){0};
  bad_err = (string){0};
  assert(mozzarella_decode(arena, case2, case2_size, &bad, &bad_err));
  assert(bad.pixels[0] == 0 && bad.pixels[1] == 255 && bad.pixels[2] == 0 &&
         bad.pixels[3] == 255);
  assert(bad.pixels[4] == 255 && bad.pixels[5] == 0 && bad.pixels[6] == 0 &&
         bad.pixels[7] == 255);

  arena_free(arena);
  return 0;
}
