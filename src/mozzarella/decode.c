/***********************************/

#include <htils/arena.h>
#include <htils/basictypes.h>
#include <htils/string.h>

#include <mozzarella/decode.h>
#include <mozzarella/error.h>
#include <mozzarella/sniff.h>
#include <mozzarella/types.h>

/***********************************/

b32 mozzarella_decode(arena_t *arena, const u8 *bytes, u64 size,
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

  const mozzarella_codec_t *codec = mozzarella_sniff(bytes, size);
  if (!codec) {
    mozzarella_error_set(err, "unrecognized image format");
    return false;
  }

  if (!codec->decode(arena, bytes, size, out, err)) {
    *out = (mozzarella_image_t){0};
    return false;
  }

  return true;
}

//
//
//

const cstr *mozzarella_codec_name(const u8 *bytes, u64 size) {
  if (!bytes || size == 0)
    return null;

  const mozzarella_codec_t *codec = mozzarella_sniff(bytes, size);
  return codec ? codec->name : null;
}
