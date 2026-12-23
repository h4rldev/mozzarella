/***********************************/

#include <stdint.h>
#include <string.h>

#include <resvg.h>

#include <htils/arena.h>
#include <htils/basictypes.h>
#include <htils/string.h>

#include <mozzarella/codecs/svg.h>
#include <mozzarella/error.h>
#include <mozzarella/limits.h>
#include <mozzarella/types.h>

/***********************************/

static const cstr *svg_banned_tags[] = {
    "text",     "tspan",     "textPath", "tref",
    "altGlyph", "image",     "feImage",  "foreignObject",
    "font",     "font-face", "glyph",    "missing-glyph",
    null,
};

//
//
//

static u8 svg_ascii_lower(u8 c) {
  return (c >= 'A' && c <= 'Z') ? (u8)(c + 32u) : c;
}

//
//
//

static b32 svg_name_char(u8 c) {
  return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
         (c >= '0' && c <= '9') || c == ':' || c == '-' || c == '_';
}

//
//
//

static b32 svg_local_is(const u8 *name, u64 len, const cstr *literal) {
  u64 start = 0;
  for (u64 i = 0; i < len; i++) {
    if (name[i] == ':')
      start = i + 1;
  }
  u64 literal_len = strlen(literal);
  return len - start == literal_len &&
         memcmp(name + start, literal, literal_len) == 0;
}

//
//
//

static b32 svg_has_ci(const u8 *bytes, u64 size, const cstr *needle) {
  u64 needle_len = strlen(needle);
  if (size < needle_len)
    return false;

  for (u64 i = 0; i + needle_len <= size; i++) {
    b32 match = true;
    for (u64 j = 0; j < needle_len; j++) {
      if (svg_ascii_lower(bytes[i + j]) != (u8)needle[j]) {
        match = false;
        break;
      }
    }
    if (match)
      return true;
  }
  return false;
}

//
//
//

static b32 svg_policy_ok(const u8 *bytes, u64 size) {
  if (svg_has_ci(bytes, size, "@import") ||
      svg_has_ci(bytes, size, "<?xml-stylesheet"))
    return false;

  for (u64 pos = 0; pos < size; pos++) {
    if (bytes[pos] != '<')
      continue;
    u64 at = pos + 1;
    if (at < size && bytes[at] == '/')
      at++;
    u64 start = at;
    while (at < size && svg_name_char(bytes[at]))
      at++;
    if (at == start)
      continue;
    for (u32 i = 0; svg_banned_tags[i]; i++) {
      if (svg_local_is(bytes + start, at - start, svg_banned_tags[i]))
        return false;
    }
  }
  return true;
}

//
//
//

static b32 svg_dimension(float value, u32 *out) {
  if (!(value > 0.0f) || value > (float)MOZZARELLA_MAX_PIXELS)
    return false;

  u32 whole = (u32)value;
  if ((float)whole < value)
    whole++;
  if (whole == 0)
    return false;

  *out = whole;
  return true;
}

//
//
//

static void svg_unpremultiply(mozzarella_image_t *image) {
  u64 pixels = (u64)image->width * (u64)image->height;
  u8 *pixel = image->pixels;

  for (u64 i = 0; i < pixels; i++, pixel += 4) {
    u32 alpha = pixel[3];
    if (alpha == 255)
      continue;
    if (alpha == 0) {
      pixel[0] = 0;
      pixel[1] = 0;
      pixel[2] = 0;
      continue;
    }

    pixel[0] = (u8)(((u32)pixel[0] * 255u + alpha / 2u) / alpha);
    pixel[1] = (u8)(((u32)pixel[1] * 255u + alpha / 2u) / alpha);
    pixel[2] = (u8)(((u32)pixel[2] * 255u + alpha / 2u) / alpha);
  }
}

//
//
//

b32 mozzarella_codec_svg_decode(arena_t *arena, const u8 *bytes, u64 size,
                                mozzarella_image_t *out, string *err) {
  if (!out) {
    mozzarella_error_set(err, "output image is null");
    return false;
  }

  *out = (mozzarella_image_t){0};

  if (!arena || !bytes || size == 0 || size > (u64)UINTPTR_MAX) {
    mozzarella_error_set(err, "invalid SVG input");
    return false;
  }

  if (!svg_policy_ok(bytes, size)) {
    mozzarella_error_set(err, "SVG contains unsupported elements");
    return false;
  }

  resvg_options *options = resvg_options_create();
  if (!options) {
    mozzarella_error_set(err, "out of memory");
    return false;
  }

  resvg_render_tree *tree = null;
  b32 ok = false;

  int32_t result = resvg_parse_tree_from_data((const char *)bytes,
                                              (uintptr_t)size, options, &tree);
  if (result != RESVG_OK) {
    mozzarella_error_set(err, "invalid SVG data");
    goto cleanup;
  }

  resvg_size viewport = resvg_get_image_size(tree);
  u32 width = 0;
  u32 height = 0;
  if (!svg_dimension(viewport.width, &width) ||
      !svg_dimension(viewport.height, &height)) {
    mozzarella_error_set(err, "invalid SVG dimensions");
    goto cleanup;
  }

  if (!mozzarella_image_prepare(arena, width, height, out, err))
    goto cleanup;

  u64 pixel_bytes = (u64)width * (u64)height * 4u;
  memset(out->pixels, 0, (size_t)pixel_bytes);

  resvg_render(tree, resvg_transform_identity(), width, height,
               (char *)out->pixels);
  svg_unpremultiply(out);
  ok = true;

cleanup:
  if (tree)
    resvg_tree_destroy(tree);
  resvg_options_destroy(options);
  if (!ok)
    *out = (mozzarella_image_t){0};
  return ok;
}
