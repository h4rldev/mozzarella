/***********************************/

#include <htils/basictypes.h>
#include <htils/string.h>

#include <mozzarella/codecs/ico.h>
#include <mozzarella/error.h>
#include <mozzarella/ico.h>
#include <mozzarella/types.h>

/***********************************/

b32 mozzarella_ico_list(const u8 *bytes, u64 size,
                        mozzarella_ico_entry_t *entries, u32 capacity,
                        u32 *entry_count, string *err) {
  if (!entry_count) {
    mozzarella_error_set(err, "ICO entry count is null");
    return false;
  }

  *entry_count = 0;

  if (!bytes) {
    mozzarella_error_set(err, "input bytes are null");
    return false;
  }

  if (size == 0) {
    mozzarella_error_set(err, "input is empty");
    return false;
  }

  return mozzarella_codec_ico_list(bytes, size, entries, capacity, entry_count,
                                   err);
}

b32 mozzarella_ico_decode_index(arena_t *arena, const u8 *bytes, u64 size,
                                u32 index, mozzarella_image_t *out,
                                string *err) {
  return mozzarella_codec_ico_decode_index(arena, bytes, size, index, out, err);
}

b32 mozzarella_ico_decode_size(arena_t *arena, const u8 *bytes, u64 size,
                               u32 width, u32 height, mozzarella_image_t *out,
                               string *err) {
  return mozzarella_codec_ico_decode_size(arena, bytes, size, width, height,
                                          out, err);
}
