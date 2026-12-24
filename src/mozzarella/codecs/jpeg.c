/***********************************/

#include <limits.h>
#include <stddef.h>

#include <turbojpeg.h>

#include <htils/arena.h>
#include <htils/basictypes.h>
#include <htils/string.h>

#include <mozzarella/codecs/jpeg.h>
#include <mozzarella/error.h>
#include <mozzarella/icc.h>
#include <mozzarella/limits.h>
#include <mozzarella/types.h>

/***********************************/

/**
 * @brief Extract and reassemble an ICC profile from JPEG APP2 chunks.
 *
 * @details The returned pointer lives in @p scratch_out and must be freed by
 * freeing that arena.
 *
 * @param bytes The JPEG bytes.
 * @param size The size of @p bytes in bytes.
 * @param scratch_out Receives the arena owning the result, or null.
 * @param profile_size_out Receives the profile size in bytes.
 *
 * @return The profile bytes, or null when absent or malformed.
 */
static u8 *jpeg_icc_extract(const u8 *bytes, u64 size, arena_t **scratch_out,
                            u64 *profile_size_out) {
  *scratch_out = null;
  *profile_size_out = 0;

  if (size < 2u || bytes[0] != 0xff || bytes[1] != 0xd8)
    return null;

  arena_t *scratch = null;
  u8 *profile = null;
  u32 total_chunks = 0;
  u32 got_chunks = 0;
  u32 total_size = 0;
  u64 pos = 2u;

  while (pos < size) {
    if (bytes[pos] != 0xff)
      goto fail;

    while (pos < size && bytes[pos] == 0xff)
      pos++;

    if (pos >= size)
      goto fail;

    u8 marker = bytes[pos++];
    if (marker == 0xda || marker == 0xd9)
      break;
    if (marker == 0x01 || (marker >= 0xd0 && marker <= 0xd8))
      continue;

    if (size - pos < 2u)
      goto fail;

    u32 len = ((u32)bytes[pos] << 8) | bytes[pos + 1u];
    if (len < 2u || (u64)len > size - pos)
      goto fail;

    const u8 *data = bytes + pos + 2u;
    u64 data_len = (u64)len - 2u;
    if (marker == 0xe2 && data_len >= 14u &&
        memcmp(data, "ICC_PROFILE\0", 12u) == 0) {
      u32 seq = data[12];
      u32 count = data[13];
      if (seq == 0 || count == 0 || seq > count)
        goto fail;

      if (total_chunks == 0) {
        total_chunks = count;
        scratch = arena_new(MOZZARELLA_ICC_MAX_BYTES + KiB(4), KiB(4));
        profile = arena_alloc(scratch, u8, MOZZARELLA_ICC_MAX_BYTES);
      } else if (count != total_chunks)
        goto fail;

      if (seq != got_chunks + 1u)
        goto fail;

      u64 chunk_len = data_len - 14u;
      if (chunk_len > (u64)MOZZARELLA_ICC_MAX_BYTES - total_size)
        goto fail;

      memcpy(profile + total_size, data + 14u, (size_t)chunk_len);
      total_size += (u32)chunk_len;
      got_chunks++;
    }

    pos += len;
  }

  if (total_chunks == 0 || got_chunks != total_chunks || total_size == 0)
    goto fail;

  *scratch_out = scratch;
  *profile_size_out = total_size;
  return profile;

fail:
  if (scratch)
    arena_free(scratch);

  return null;
}

//
//
//

b32 mozzarella_codec_jpeg_decode(arena_t *arena, const u8 *bytes, u64 size,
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

  if (size > (u64)ULONG_MAX) {
    mozzarella_error_set(err, "input is too large");
    return false;
  }

  tjhandle handle = tjInitDecompress();
  if (!handle) {
    mozzarella_error_set(err, "out of memory");
    return false;
  }

  b32 ok = false;
  i32 width = 0;
  i32 height = 0;
  i32 subsamp = 0;
  i32 colorspace = 0;
  i32 pitch = 0;

  if (tjDecompressHeader3(handle, bytes, (unsigned long)size, &width, &height,
                          &subsamp, &colorspace) != 0) {
    mozzarella_error_set(err, "invalid JPEG header");
    goto cleanup;
  }

  if (width <= 0 || height <= 0) {
    mozzarella_error_set(err, "invalid JPEG dimensions");
    goto cleanup;
  }

  if (!mozzarella_image_prepare(arena, (u32)width, (u32)height, out, err))
    goto cleanup;

  pitch = width * 4;
  if (tjDecompress2(handle, bytes, (unsigned long)size, out->pixels, width,
                    pitch, height, TJPF_RGBA, TJFLAG_STOPONWARNING) != 0) {
    mozzarella_error_set(err, "invalid JPEG data");
    goto cleanup;
  }

  arena_t *profile_scratch = null;
  u64 profile_size = 0;
  u8 *profile = jpeg_icc_extract(bytes, size, &profile_scratch, &profile_size);
  if (profile) {
    (void)mozzarella_icc_apply(out, profile, profile_size, null);
    arena_free(profile_scratch);
  }

  ok = true;

cleanup:
  tjDestroy(handle);
  if (!ok)
    *out = (mozzarella_image_t){0};

  return ok;
}

b32 mozzarella_codec_jpeg_probe(const u8 *bytes, u64 size,
                                mozzarella_metadata_t *out, string *err) {
  if (!bytes) {
    mozzarella_error_set(err, "input bytes are null");
    return false;
  }

  if (size == 0) {
    mozzarella_error_set(err, "input is empty");
    return false;
  }

  if (size > (u64)ULONG_MAX) {
    mozzarella_error_set(err, "input is too large");
    return false;
  }

  tjhandle handle = tjInitDecompress();
  if (!handle) {
    mozzarella_error_set(err, "out of memory");
    return false;
  }

  b32 ok = false;
  i32 width = 0;
  i32 height = 0;
  i32 subsamp = 0;
  i32 colorspace = 0;

  if (tjDecompressHeader3(handle, bytes, (unsigned long)size, &width, &height,
                          &subsamp, &colorspace) != 0) {
    mozzarella_error_set(err, "invalid JPEG header");
    goto cleanup;
  }

  if (width <= 0 || height <= 0) {
    mozzarella_error_set(err, "invalid JPEG dimensions");
    goto cleanup;
  }

  out->width = (u32)width;
  out->height = (u32)height;
  out->frame_count = 1;
  out->loop_count = 1;
  ok = true;

cleanup:
  tjDestroy(handle);
  return ok;
}
