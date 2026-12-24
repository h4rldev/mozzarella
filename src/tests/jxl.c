/***********************************/

#include <assert.h>
#include <string.h>

#include <htils/arena.h>
#include <htils/basictypes.h>
#include <htils/string.h>

#include <mozzarella/decode.h>
#include <mozzarella/limits.h>
#include <mozzarella/probe.h>
#include <mozzarella/types.h>

/***********************************/

static const u8 fixture_opaque[] = {
    0xff, 0x0a, 0x08, 0x10, 0x10, 0x50, 0x5c, 0x08, 0x08, 0x00, 0x01,
    0x00, 0x4c, 0x00, 0x4b, 0x18, 0x8b, 0x15, 0xc2, 0x49, 0x17, 0x5a,
    0xbe, 0x40, 0x04, 0x00, 0x08, 0xa1, 0x14, 0x03, 0x81, 0x1e, 0x04,
};

static const u8 fixture_container[] = {
    0x00, 0x00, 0x00, 0x0c, 0x4a, 0x58, 0x4c, 0x20, 0x0d, 0x0a, 0x87,
    0x0a, 0x00, 0x00, 0x00, 0x14, 0x66, 0x74, 0x79, 0x70, 0x6a, 0x78,
    0x6c, 0x20, 0x00, 0x00, 0x00, 0x00, 0x6a, 0x78, 0x6c, 0x20, 0x00,
    0x00, 0x00, 0x29, 0x6a, 0x78, 0x6c, 0x63, 0xff, 0x0a, 0x08, 0x10,
    0x10, 0x50, 0x5c, 0x08, 0x08, 0x00, 0x01, 0x00, 0x4c, 0x00, 0x4b,
    0x18, 0x8b, 0x15, 0xc2, 0x49, 0x17, 0x5a, 0xbe, 0x40, 0x04, 0x00,
    0x08, 0xa1, 0x14, 0x03, 0x81, 0x1e, 0x04,
};

static const u8 fixture_alpha[] = {
    0xff, 0x0a, 0x08, 0x10, 0xb0, 0xa0, 0xb8, 0x10, 0x08, 0x00, 0x10, 0x00,
    0x7c, 0x00, 0x4b, 0x18, 0x8b, 0x15, 0xc2, 0x11, 0x6c, 0x5b, 0x33, 0x4e,
    0x7e, 0x01, 0x19, 0x00, 0x20, 0xe6, 0x05, 0x60, 0x32, 0xd8, 0x6f, 0xc4,
    0x85, 0xd4, 0x5c, 0x9c, 0x2e, 0xcb, 0xa8, 0xd4, 0x34,
};

static const u8 fixture_premul[] = {
    0xff, 0x0a, 0x00, 0x10, 0x30, 0x00, 0x82, 0xe2, 0x42, 0x08,
    0x00, 0x10, 0x00, 0x3c, 0x00, 0x4b, 0x18, 0x8b, 0x15, 0xc2,
    0x49, 0x97, 0x61, 0x3a, 0xc0, 0x9e, 0x92, 0xcb, 0x32, 0x00,
};

static const u8 fixture_icc[] = {
    0x00, 0x00, 0x00, 0x0c, 0x4a, 0x58, 0x4c, 0x20, 0x0d, 0x0a, 0x87, 0x0a,
    0x00, 0x00, 0x00, 0x14, 0x66, 0x74, 0x79, 0x70, 0x6a, 0x78, 0x6c, 0x20,
    0x00, 0x00, 0x00, 0x00, 0x6a, 0x78, 0x6c, 0x20, 0x00, 0x00, 0x00, 0xed,
    0x6a, 0x78, 0x6c, 0x63, 0xff, 0x0a, 0x08, 0x10, 0x10, 0xc2, 0x2b, 0x83,
    0x19, 0x04, 0x9c, 0x05, 0x08, 0x08, 0x70, 0x70, 0x80, 0x78, 0x6c, 0x0a,
    0x8e, 0xea, 0x15, 0xbe, 0x3c, 0xb8, 0xcf, 0x8a, 0x66, 0xa0, 0x41, 0x3c,
    0x4b, 0x43, 0x38, 0xe6, 0x97, 0xc7, 0xb2, 0x7f, 0xa7, 0x11, 0xc1, 0x40,
    0x22, 0x4b, 0xcc, 0x3c, 0xcb, 0x66, 0x9e, 0x23, 0x5a, 0x63, 0xb5, 0xa4,
    0xd5, 0x6a, 0x0d, 0xd5, 0x32, 0x38, 0xf6, 0xc6, 0x6b, 0x6f, 0x76, 0x00,
    0x00, 0xf0, 0x8f, 0x5a, 0xd3, 0x20, 0x1e, 0x9b, 0xe1, 0x02, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x5c, 0xa9, 0x0a,
    0x00, 0xa0, 0x34, 0xb9, 0xa6, 0x06, 0x1b, 0x26, 0x39, 0x08, 0x03, 0x44,
    0xb5, 0x14, 0x8b, 0x5e, 0x93, 0x72, 0xc3, 0x95, 0xaa, 0x00, 0x00, 0x00,
    0xa0, 0x34, 0xb9, 0xa6, 0x16, 0x36, 0xcc, 0xf1, 0x0e, 0x18, 0xbd, 0x60,
    0x39, 0x59, 0xea, 0x84, 0xa2, 0xc7, 0x06, 0xd4, 0x66, 0xe5, 0x00, 0x93,
    0xac, 0x54, 0x62, 0xe5, 0x89, 0xfd, 0xad, 0x0a, 0x32, 0x5d, 0x53, 0x00,
    0x80, 0x02, 0x00, 0x14, 0xa4, 0xb4, 0xcb, 0x55, 0x83, 0xf9, 0xff, 0x2f,
    0x3b, 0x18, 0x69, 0x1f, 0x27, 0xb9, 0x37, 0xb2, 0x4e, 0x46, 0x38, 0x4f,
    0x63, 0xe2, 0x51, 0xa0, 0xc2, 0xfc, 0xe6, 0x8d, 0x50, 0xb2, 0x36, 0x78,
    0x43, 0x46, 0x7f, 0xe5, 0x28, 0x7b, 0xb6, 0xfe, 0x30, 0xa9, 0xfd, 0x90,
    0x35, 0xcc, 0xf4, 0x71, 0x08, 0x00, 0x01, 0x00, 0x4c, 0x00, 0x4b, 0x18,
    0x8b, 0x15, 0xc2, 0x49, 0x17, 0x5a, 0xbe, 0x40, 0x04, 0x00, 0x08, 0xa1,
    0x14, 0x03, 0x81, 0x1e, 0x04,
};

static const u8 fixture_animated[] = {
    0xff, 0x0a, 0x00, 0x70, 0x41, 0x00, 0x16, 0x14, 0x97, 0x04, 0x08, 0x00,
    0xa0, 0x82, 0x00, 0x00, 0x60, 0x00, 0x4b, 0x18, 0x8b, 0x15, 0xc2, 0x11,
    0x63, 0xdc, 0x06, 0xf7, 0x05, 0x44, 0x00, 0xe0, 0xaf, 0xdf, 0x36, 0x7f,
    0x1f, 0x96, 0xce, 0x6a, 0xcc, 0x14, 0x08, 0x80, 0x08, 0x00, 0x40, 0x00,
    0x01, 0x32, 0x91, 0x14, 0x02, 0x00, 0x2c, 0x00, 0x4b, 0x18, 0x8b, 0x15,
    0xc2, 0x49, 0x41, 0x0e, 0xfd, 0xfb, 0x03, 0x08, 0x00, 0x32, 0x91, 0x1e,
    0x01, 0x00, 0x48, 0x00, 0x4b, 0x18, 0x8b, 0x15, 0xc2, 0x51, 0x03, 0xa6,
    0xba, 0x80, 0x04, 0x00, 0xe4, 0x5f, 0xff, 0xe6, 0x50, 0x00,
};

static const u8 fixture_lossy[] = {
    0xff, 0x0a, 0x18, 0x10, 0x90, 0x50, 0x5c, 0x08, 0x00, 0x13, 0x88,
    0x02, 0x00, 0x20, 0x01, 0xb5, 0x9f, 0xe0, 0x25, 0x8c, 0xcd, 0xf6,
    0xc2, 0x20, 0x21, 0xe1, 0x0c, 0x36, 0x2e, 0x74, 0x70, 0x73, 0xa4,
    0x02, 0x7e, 0x68, 0x30, 0xa0, 0x92, 0x44, 0x4a, 0xe2, 0x7f, 0x72,
    0xf7, 0xf6, 0x37, 0x23, 0x95, 0x91, 0x94, 0xa7, 0xbf, 0xde, 0xdf,
    0xaf, 0xbe, 0x9d, 0xe7, 0x51, 0xbd, 0xe6, 0xd8, 0xb7, 0x54, 0xf4,
    0x90, 0xc8, 0x00, 0xb2, 0x7a, 0xf5, 0x7c, 0xd5, 0xed, 0x9e, 0xaa,
    0x96, 0x90, 0x26, 0x1a, 0x00, 0x90, 0xde, 0xd6, 0x13, 0x04,
};

static const u8 fixture_gray[] = {
    0xff, 0x0a, 0x08, 0x10, 0x10, 0x14, 0x17, 0x02, 0x08,
    0x00, 0x01, 0x00, 0x2c, 0x00, 0x4b, 0x18, 0x8b, 0x15,
    0xc2, 0x41, 0x01, 0x8e, 0xfe, 0x92, 0x7e,
};

static const u8 fixture_gray_alpha[] = {
    0xff, 0x0a, 0x08, 0x10, 0xb0, 0x28, 0x6e, 0x04, 0x08, 0x00,
    0x10, 0x00, 0x64, 0x00, 0x4b, 0x18, 0x8b, 0x15, 0xc2, 0x09,
    0xaa, 0x37, 0x3f, 0x34, 0x17, 0x38, 0x00, 0x30, 0x00, 0xe4,
    0x3f, 0xf9, 0x67, 0xb3, 0x0c, 0x3b, 0x75, 0xaa, 0x1e,
};

static const u8 fixture_orient[] = {
    0xff, 0x0a, 0x08, 0x10, 0x03, 0xc4, 0x04, 0x08, 0x00, 0x01, 0x00,
    0x4c, 0x00, 0x4b, 0x18, 0x8b, 0x15, 0xc2, 0x49, 0x17, 0x5a, 0xbe,
    0x40, 0x04, 0x00, 0x08, 0xa1, 0x14, 0x03, 0x81, 0x1e, 0x04,
};

//
//
//

/**
 * @brief Assert that decoding rejects input and zeroes the image.
 *
 * @param arena The arena used for decoding.
 * @param bytes The invalid bytes.
 * @param size The size of @p bytes in bytes.
 */
static void expect_decode_reject(arena_t *arena, const u8 *bytes, u64 size) {
  mozzarella_image_t image = {0};
  image.pixels = (u8 *)1;
  image.width = 99;
  image.height = 99;
  string err = {0};

  assert(!mozzarella_decode(arena, bytes, size, &image, &err));
  assert(image.pixels == null && image.width == 0 && image.height == 0);
  assert(err.len > 0);
}

//
//
//

/**
 * @brief Assert that probing rejects input and zeroes metadata.
 *
 * @param bytes The invalid bytes.
 * @param size The size of @p bytes in bytes.
 */
static void expect_probe_reject(const u8 *bytes, u64 size) {
  mozzarella_metadata_t meta = {0};
  meta.codec = "stale";
  string err = {0};

  assert(!mozzarella_probe(bytes, size, &meta, &err));
  assert(meta.codec == null && meta.width == 0 && meta.height == 0);
  assert(err.len > 0);
}

//
//
//

/**
 * @brief Assert JPEG XL probe metadata for a fixture.
 *
 * @param bytes The JPEG XL fixture bytes.
 * @param size The fixture size in bytes.
 * @param width Expected width in pixels.
 * @param height Expected height in pixels.
 * @param orientation Expected EXIF orientation.
 */
static void expect_probe(const u8 *bytes, u64 size, u32 width, u32 height,
                         u8 orientation) {
  mozzarella_metadata_t meta = {0};
  string err = {0};

  assert(mozzarella_probe(bytes, size, &meta, &err));
  assert(strcmp(meta.codec, "jxl") == 0);
  assert(meta.width == width && meta.height == height);
  assert(meta.frame_count == 1 && meta.loop_count == 1);
  assert(meta.orientation == orientation);
  assert(err.len == 0);
}

//
//
//

/**
 * @brief Exercise every prefix length of a JPEG XL fixture.
 *
 * @param arena The arena used for decoding.
 * @param bytes The JPEG XL fixture bytes.
 * @param size The fixture size in bytes.
 */
static void check_truncations(arena_t *arena, const u8 *bytes, u64 size) {
  for (u64 len = 0; len < size; len++) {
    mozzarella_image_t image = {0};
    string err = {0};
    if (mozzarella_decode(arena, bytes, len, &image, &err)) {
      assert(image.pixels != null && image.width > 0 && image.height > 0);
      assert((u64)image.width * (u64)image.height <=
             (u64)MOZZARELLA_MAX_PIXELS);
    } else {
      assert(image.pixels == null && image.width == 0 && image.height == 0);
      assert(err.len > 0);
    }

    mozzarella_metadata_t meta = {0};
    err = (string){0};
    if (mozzarella_probe(bytes, len, &meta, &err)) {
      assert(meta.codec != null);
      assert(meta.width > 0 && meta.height > 0);
      assert((u64)meta.width * (u64)meta.height <= (u64)MOZZARELLA_MAX_PIXELS);
      assert(meta.frame_count > 0 && meta.orientation <= 8);
    } else {
      assert(meta.codec == null && meta.width == 0 && meta.height == 0);
      assert(err.len > 0);
    }
  }
}

//
//
//

int main(void) {
  arena_t *arena = arena_new(MiB(8), MiB(1));
  mozzarella_image_t image = {0};
  string err = {0};

  static const u8 opaque_expected[16] = {
      255, 0, 0, 255, 0, 255, 0, 255, 0, 0, 255, 255, 10, 20, 30, 255,
  };

  assert(strcmp(mozzarella_codec_name(fixture_opaque, sizeof(fixture_opaque)),
                "jxl") == 0);
  assert(mozzarella_decode(arena, fixture_opaque, sizeof(fixture_opaque),
                           &image, &err));
  assert(image.pixels != null);
  assert(image.width == 2 && image.height == 2);
  assert(memcmp(image.pixels, opaque_expected, sizeof(opaque_expected)) == 0);

  mozzarella_metadata_t meta = {0};
  err = (string){0};
  assert(mozzarella_probe(fixture_opaque, sizeof(fixture_opaque), &meta, &err));
  assert(strcmp(meta.codec, "jxl") == 0);
  assert(meta.width == 2 && meta.height == 2);
  assert(meta.frame_count == 1 && meta.loop_count == 1);
  assert(meta.orientation == 1);
  assert(err.len == 0);

  image = (mozzarella_image_t){0};
  err = (string){0};
  assert(strcmp(mozzarella_codec_name(fixture_container,
                                      sizeof(fixture_container)),
                "jxl") == 0);
  assert(mozzarella_decode(arena, fixture_container, sizeof(fixture_container),
                           &image, &err));
  assert(image.pixels != null);
  assert(image.width == 2 && image.height == 2);
  assert(memcmp(image.pixels, opaque_expected, sizeof(opaque_expected)) == 0);

  meta = (mozzarella_metadata_t){0};
  err = (string){0};
  assert(mozzarella_probe(fixture_container, sizeof(fixture_container), &meta,
                          &err));
  assert(strcmp(meta.codec, "jxl") == 0);
  assert(meta.width == 2 && meta.height == 2);
  assert(meta.frame_count == 1 && meta.loop_count == 1);
  assert(meta.orientation == 1);
  assert(err.len == 0);

  image = (mozzarella_image_t){0};
  err = (string){0};
  assert(mozzarella_decode(arena, fixture_alpha, sizeof(fixture_alpha), &image,
                           &err));
  assert(image.pixels != null);
  assert(image.width == 2 && image.height == 2);
  static const u8 alpha_expected[16] = {
      255, 0, 0, 255, 0, 255, 0, 128, 0, 0, 255, 0, 10, 20, 30, 64,
  };
  assert(memcmp(image.pixels, alpha_expected, sizeof(alpha_expected)) == 0);

  image = (mozzarella_image_t){0};
  err = (string){0};
  assert(mozzarella_decode(arena, fixture_premul, sizeof(fixture_premul),
                           &image, &err));
  assert(image.pixels != null);
  assert(image.width == 1 && image.height == 1);
  static const u8 premul_expected[4] = {199, 100, 49, 128};
  assert(memcmp(image.pixels, premul_expected, sizeof(premul_expected)) == 0);

  image = (mozzarella_image_t){0};
  err = (string){0};
  assert(
      mozzarella_decode(arena, fixture_icc, sizeof(fixture_icc), &image, &err));
  assert(image.pixels != null);
  assert(image.width == 2 && image.height == 2);
  static const u8 icc_expected[16] = {
      255, 20, 30, 255, 0, 255, 0, 255, 0, 0, 255, 255, 0, 26, 40, 255,
  };
  assert(memcmp(image.pixels, icc_expected, sizeof(icc_expected)) == 0);

  image = (mozzarella_image_t){0};
  err = (string){0};
  assert(mozzarella_decode(arena, fixture_lossy, sizeof(fixture_lossy), &image,
                           &err));
  assert(image.pixels != null);
  assert(image.width == 4 && image.height == 4);
  for (u32 i = 0; i < 16u; i++)
    assert(image.pixels[i * 4u + 3u] == 255);

  expect_probe(fixture_alpha, sizeof(fixture_alpha), 2, 2, 1);
  expect_probe(fixture_premul, sizeof(fixture_premul), 1, 1, 1);
  expect_probe(fixture_icc, sizeof(fixture_icc), 2, 2, 1);
  expect_probe(fixture_lossy, sizeof(fixture_lossy), 4, 4, 1);

  image = (mozzarella_image_t){0};
  err = (string){0};
  assert(mozzarella_decode(arena, fixture_gray, sizeof(fixture_gray), &image,
                           &err));
  assert(image.pixels != null);
  assert(image.width == 2 && image.height == 2);
  static const u8 gray_expected[16] = {
      0, 0, 0, 255, 127, 127, 127, 255, 128, 128, 128, 255, 255, 255, 255, 255,
  };
  assert(memcmp(image.pixels, gray_expected, sizeof(gray_expected)) == 0);
  expect_probe(fixture_gray, sizeof(fixture_gray), 2, 2, 1);

  image = (mozzarella_image_t){0};
  err = (string){0};
  assert(mozzarella_decode(arena, fixture_gray_alpha,
                           sizeof(fixture_gray_alpha), &image, &err));
  assert(image.pixels != null);
  assert(image.width == 2 && image.height == 2);
  static const u8 gray_alpha_expected[16] = {
      0, 0, 0, 255, 127, 127, 127, 128, 128, 128, 128, 0, 255, 255, 255, 64,
  };
  assert(memcmp(image.pixels, gray_alpha_expected,
                sizeof(gray_alpha_expected)) == 0);
  expect_probe(fixture_gray_alpha, sizeof(fixture_gray_alpha), 2, 2, 1);

  for (u32 orientation = 1; orientation <= 8u; orientation++) {
    u8 orient_case[sizeof(fixture_orient)];
    const u8 *bytes = fixture_opaque;
    u64 size = sizeof(fixture_opaque);
    if (orientation > 1u) {
      memcpy(orient_case, fixture_orient, sizeof(orient_case));
      orient_case[4] = (u8)(orientation * 2u - 1u);
      bytes = orient_case;
      size = sizeof(orient_case);
    }
    image = (mozzarella_image_t){0};
    err = (string){0};
    assert(mozzarella_decode(arena, bytes, size, &image, &err));
    assert(image.pixels != null);
    assert(image.width == 2 && image.height == 2);
    assert(memcmp(image.pixels, opaque_expected, sizeof(opaque_expected)) == 0);
    expect_probe(bytes, size, 2, 2, (u8)orientation);
  }

  assert(
      strcmp(mozzarella_codec_name(fixture_animated, sizeof(fixture_animated)),
             "jxl") == 0);
  expect_decode_reject(arena, fixture_animated, sizeof(fixture_animated));
  expect_probe_reject(fixture_animated, sizeof(fixture_animated));

  u8 sniff_case[sizeof(fixture_container)];
  memcpy(sniff_case, fixture_container, sizeof(sniff_case));
  sniff_case[11] ^= 0x01u;
  assert(mozzarella_codec_name(sniff_case, sizeof(sniff_case)) == null);
  expect_decode_reject(arena, sniff_case, sizeof(sniff_case));
  expect_probe_reject(sniff_case, sizeof(sniff_case));

  expect_decode_reject(arena, fixture_opaque, 4);
  expect_probe_reject(fixture_opaque, 4);

  u8 corrupt[sizeof(fixture_opaque)];
  memcpy(corrupt, fixture_opaque, sizeof(corrupt));
  corrupt[8] ^= 0x55u;
  expect_decode_reject(arena, corrupt, sizeof(corrupt));

  u8 oversized[sizeof(fixture_opaque)];
  memcpy(oversized, fixture_opaque, sizeof(oversized));
  oversized[2] ^= 0x02u;
  expect_decode_reject(arena, oversized, sizeof(oversized));
  expect_probe_reject(oversized, sizeof(oversized));

  u8 corrupt_container[sizeof(fixture_container)];
  memcpy(corrupt_container, fixture_container, sizeof(corrupt_container));
  corrupt_container[48] ^= 0x55u;
  expect_decode_reject(arena, corrupt_container, sizeof(corrupt_container));

  u8 oversized_container[sizeof(fixture_container)];
  memcpy(oversized_container, fixture_container, sizeof(oversized_container));
  oversized_container[42] ^= 0x02u;
  expect_decode_reject(arena, oversized_container, sizeof(oversized_container));
  expect_probe_reject(oversized_container, sizeof(oversized_container));

  u8 raw_sniff[sizeof(fixture_opaque)];
  memcpy(raw_sniff, fixture_opaque, sizeof(raw_sniff));
  raw_sniff[1] ^= 0x01u;
  assert(mozzarella_codec_name(raw_sniff, sizeof(raw_sniff)) == null);
  expect_decode_reject(arena, raw_sniff, sizeof(raw_sniff));
  expect_probe_reject(raw_sniff, sizeof(raw_sniff));

  check_truncations(arena, fixture_opaque, sizeof(fixture_opaque));
  check_truncations(arena, fixture_container, sizeof(fixture_container));
  check_truncations(arena, fixture_alpha, sizeof(fixture_alpha));
  check_truncations(arena, fixture_premul, sizeof(fixture_premul));
  check_truncations(arena, fixture_icc, sizeof(fixture_icc));
  check_truncations(arena, fixture_lossy, sizeof(fixture_lossy));
  check_truncations(arena, fixture_gray, sizeof(fixture_gray));
  check_truncations(arena, fixture_gray_alpha, sizeof(fixture_gray_alpha));
  check_truncations(arena, fixture_orient, sizeof(fixture_orient));

  arena_free(arena);
  return 0;
}
