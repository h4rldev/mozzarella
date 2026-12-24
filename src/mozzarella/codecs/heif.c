/***********************************/

#include <stdint.h>
#include <string.h>

#include <libheif/heif.h>

#include <htils/arena.h>
#include <htils/basictypes.h>
#include <htils/string.h>

#include <mozzarella/codecs/heif.h>
#include <mozzarella/error.h>
#include <mozzarella/icc.h>
#include <mozzarella/limits.h>
#include <mozzarella/probe.h>
#include <mozzarella/types.h>

/***********************************/

/**
 * @brief Translate a libheif error into an error message.
 *
 * @param err Optional error string, or null.
 * @param error The libheif error to describe.
 */
static void heif_error_set(string *err, heif_error error) {
  if (error.code == heif_error_Memory_allocation_error)
    mozzarella_error_set(err, "out of memory");
  else
    mozzarella_error_set(err, "invalid HEIF data");
}

//
//
//

/**
 * @brief Validate HEIF dimensions and the pixel limit.
 *
 * @details Requires positive dimensions within the configured pixel limit.
 *
 * @param width The decoded width in pixels.
 * @param height The decoded height in pixels.
 * @param err Optional error string, or null.
 *
 * @return True when dimensions are positive and within the pixel limit.
 */
static b32 heif_dimensions_ok(int width, int height, string *err) {
  if (width <= 0 || height <= 0) {
    mozzarella_error_set(err, "invalid HEIF dimensions");
    return false;
  }

  if ((u64)(u32)width * (u64)(u32)height > (u64)MOZZARELLA_MAX_PIXELS) {
    mozzarella_error_set(err, "image exceeds pixel limit");
    return false;
  }

  return true;
}

//
//
//

/**
 * @brief Parse a HEIF context and open its primary image handle.
 *
 * @details Applies mozzarella security limits before parsing.
 *
 * @param bytes The encoded HEIF bytes.
 * @param size The size of @p bytes in bytes.
 * @param ctx_out Receives the owned libheif context.
 * @param handle_out Receives the owned primary image handle.
 * @param err Optional error string, or null.
 *
 * @return True on success, false on invalid data or allocation failure.
 */
static b32 heif_open(const u8 *bytes, u64 size, heif_context **ctx_out,
                     heif_image_handle **handle_out, string *err) {
  *ctx_out = null;
  *handle_out = null;

  heif_context *ctx = heif_context_alloc();
  if (!ctx) {
    mozzarella_error_set(err, "out of memory");
    return false;
  }

  heif_security_limits *limits = heif_context_get_security_limits(ctx);
  if (limits) {
    limits->max_image_size_pixels = MOZZARELLA_MAX_PIXELS;
    limits->max_number_of_tiles = 1024u;
    limits->max_bayer_pattern_pixels = MOZZARELLA_MAX_PIXELS;
    limits->max_items = 256u;
    limits->max_color_profile_size = MOZZARELLA_ICC_MAX_BYTES;
    limits->max_memory_block_size = MiB(512);
    limits->max_components = 16u;
    limits->max_iloc_extents_per_item = 64u;
    limits->max_size_entity_group = 64u;
    limits->max_children_per_box = 1024u;
    limits->max_total_memory = MiB(512);
  }

  heif_error error = heif_context_read_from_memory_without_copy(
      ctx, bytes, (size_t)size, null);
  if (error.code != heif_error_Ok) {
    heif_error_set(err, error);
    heif_context_free(ctx);
    return false;
  }

  heif_image_handle *handle = null;
  error = heif_context_get_primary_image_handle(ctx, &handle);
  if (error.code != heif_error_Ok || !handle) {
    if (handle)
      heif_image_handle_release(handle);
    if (error.code != heif_error_Ok)
      heif_error_set(err, error);
    else
      mozzarella_error_set(err, "invalid HEIF data");

    heif_context_free(ctx);
    return false;
  }

  *ctx_out = ctx;
  *handle_out = handle;
  return true;
}

//
//
//

/**
 * @brief Convert premultiplied RGBA8 pixels to straight alpha in place.
 *
 * @details Zero alpha clears all color channels, opaque pixels are unchanged,
 * and converted channels are clamped to 255.
 *
 * @param pixels RGBA8 pixels to convert.
 * @param pixel_count Number of pixels to convert.
 */
static void heif_unpremultiply(u8 *pixels, u64 pixel_count) {
  for (u64 i = 0; i < pixel_count; i++) {
    u8 *pixel = pixels + i * 4u;
    u32 alpha = pixel[3];
    if (alpha == 0) {
      pixel[0] = 0;
      pixel[1] = 0;
      pixel[2] = 0;
      continue;
    }

    if (alpha == 255)
      continue;

    for (u32 channel = 0; channel < 3u; channel++) {
      u32 value = ((u32)pixel[channel] * 255u + alpha / 2u) / alpha;
      if (value > 255u)
        value = 255u;

      pixel[channel] = (u8)value;
    }
  }
}

//
//
//

b32 mozzarella_codec_heif_decode(arena_t *arena, const u8 *bytes, u64 size,
                                 mozzarella_image_t *out, string *err) {
  if (!out) {
    mozzarella_error_set(err, "output image is null");
    return false;
  }

  *out = (mozzarella_image_t){0};

  if (!arena) {
    mozzarella_error_set(err, "arena is null");
    return false;
  }

  if (!bytes) {
    mozzarella_error_set(err, "input bytes are null");
    return false;
  }

  if (size == 0) {
    mozzarella_error_set(err, "input is empty");
    return false;
  }

  if (size > (u64)SIZE_MAX) {
    mozzarella_error_set(err, "input is too large");
    return false;
  }

  heif_context *ctx = null;
  heif_image_handle *handle = null;
  if (!heif_open(bytes, size, &ctx, &handle, err))
    return false;

  b32 ok = false;
  heif_image *image = null;
  heif_decoding_options *options = null;

  if (!heif_dimensions_ok(heif_image_handle_get_width(handle),
                          heif_image_handle_get_height(handle), err))
    goto cleanup;

  options = heif_decoding_options_alloc();
  if (!options) {
    mozzarella_error_set(err, "out of memory");
    goto cleanup;
  }

  options->convert_hdr_to_8bit = 1;
  heif_error error = heif_decode_image(handle, &image, heif_colorspace_RGB,
                                       heif_chroma_interleaved_RGBA, options);
  if (error.code != heif_error_Ok || !image) {
    if (error.code != heif_error_Ok)
      heif_error_set(err, error);
    else
      mozzarella_error_set(err, "invalid HEIF data");

    goto cleanup;
  }

  int width = heif_image_get_width(image, heif_channel_interleaved);
  int height = heif_image_get_height(image, heif_channel_interleaved);
  if (!heif_dimensions_ok(width, height, err))
    goto cleanup;

  u32 width_u = (u32)width;
  u32 height_u = (u32)height;
  if (!mozzarella_image_prepare(arena, width_u, height_u, out, err))
    goto cleanup;

  size_t stride = 0;
  const u8 *pixels =
      heif_image_get_plane_readonly2(image, heif_channel_interleaved, &stride);
  u64 row_bytes = (u64)width_u * 4u;
  if (!pixels || row_bytes > (u64)SIZE_MAX || stride < (size_t)row_bytes) {
    mozzarella_error_set(err, "invalid HEIF data");
    goto cleanup;
  }

  for (u32 y = 0; y < height_u; y++)
    memcpy(out->pixels + (u64)y * row_bytes, pixels + (u64)y * (u64)stride,
           (size_t)row_bytes);

  if (heif_image_is_premultiplied_alpha(image))
    heif_unpremultiply(out->pixels, (u64)width_u * (u64)height_u);

  heif_color_profile_type profile_type =
      heif_image_handle_get_color_profile_type(handle);
  if (profile_type == heif_color_profile_type_rICC ||
      profile_type == heif_color_profile_type_prof) {
    size_t profile_size = heif_image_handle_get_raw_color_profile_size(handle);
    if (profile_size > 0 &&
        (u64)profile_size <= (u64)MOZZARELLA_ICC_MAX_BYTES) {
      temp_arena_t temp = temp_arena_new(arena);
      u8 *profile = arena_alloc(temp.arena, u8, (u64)profile_size);

      error = heif_image_handle_get_raw_color_profile(handle, profile);
      if (error.code == heif_error_Ok)
        (void)mozzarella_icc_apply(out, profile, (u64)profile_size, null);

      temp_arena_free(temp);
    }
  }

  ok = true;

cleanup:
  if (options)
    heif_decoding_options_free(options);
  if (image)
    heif_image_release(image);

  heif_image_handle_release(handle);
  heif_context_free(ctx);
  if (!ok)
    *out = (mozzarella_image_t){0};

  return ok;
}

b32 mozzarella_codec_heif_probe(const u8 *bytes, u64 size,
                                mozzarella_metadata_t *out, string *err) {
  if (!bytes) {
    mozzarella_error_set(err, "input bytes are null");
    return false;
  }

  if (size == 0) {
    mozzarella_error_set(err, "input is empty");
    return false;
  }

  if (size > (u64)SIZE_MAX) {
    mozzarella_error_set(err, "input is too large");
    return false;
  }

  heif_context *ctx = null;
  heif_image_handle *handle = null;
  if (!heif_open(bytes, size, &ctx, &handle, err))
    return false;

  i32 width = heif_image_handle_get_width(handle);
  i32 height = heif_image_handle_get_height(handle);
  b32 ok = heif_dimensions_ok(width, height, err);
  if (ok) {
    out->width = (u32)width;
    out->height = (u32)height;
    out->frame_count = 1;
    out->loop_count = 1;

    heif_item_id metadata_id = 0;
    if (heif_image_handle_get_list_of_metadata_block_IDs(handle, "Exif",
                                                         &metadata_id, 1) > 0) {
      size_t metadata_size =
          heif_image_handle_get_metadata_size(handle, metadata_id);
      if (metadata_size >= 8u && metadata_size <= MiB(1)) {
        arena_t *scratch = arena_new((u64)metadata_size + KiB(4), KiB(4));
        u8 *metadata = arena_alloc(scratch, u8, (u64)metadata_size);
        if (heif_image_handle_get_metadata(handle, metadata_id, metadata)
                .code == heif_error_Ok)
          out->orientation =
              mozzarella_probe_exif_orientation(metadata, metadata_size);

        arena_free(scratch);
      }
    }
  }

  heif_image_handle_release(handle);
  heif_context_free(ctx);
  return ok;
}
