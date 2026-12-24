# include/mozzarella/types.h File Reference

Unified header for mozzarella's types.

    #include <htils/arena.h>
    #include <htils/basictypes.h>
    #include <htils/string.h>

## Data Structures

- struct mozzarella_image

  A decoded RGBA8 image.

- struct mozzarella_metadata

  Header-only image metadata returned by mozzarella_probe.

- struct mozzarella_codec

  Descriptor returned by the sniffer.

- struct mozzarella_animation_info

  Animation metadata shared by all batches of one call.

- struct mozzarella_frame

  One composited frame in a callback batch.

- struct mozzarella_ico_entry

  Metadata for one ICO or CUR directory entry.

## Macros

- \#define MOZZARELLA_MAX_BATCH_FRAMES   16u

## Typedefs

- typedef struct mozzarella_image mozzarella_image_t

  A decoded RGBA8 image.

- typedef struct mozzarella_metadata mozzarella_metadata_t

  Header-only image metadata returned by mozzarella_probe.

- typedef b32(\* mozzarella_codec_decode_fn) (arena_t \*arena, const u8 \*bytes, u64 size, mozzarella_image_t \*out, string \*err)

  Decode function signature for one codec backend.

- typedef struct mozzarella_codec mozzarella_codec_t

  Descriptor returned by the sniffer.

- typedef struct mozzarella_animation_info mozzarella_animation_info_t

  Animation metadata shared by all batches of one call.

- typedef struct mozzarella_frame mozzarella_frame_t

  One composited frame in a callback batch.

- typedef b32(\* mozzarella_batch_fn) (void \*context, const mozzarella_animation_info_t \*info, const mozzarella_frame_t \*frames, u32 frame_count, string \*err)

  Receive one batch of decoded animation frames.

- typedef enum mozzarella_ico_format mozzarella_ico_format_t

- typedef struct mozzarella_ico_entry mozzarella_ico_entry_t

  Metadata for one ICO or CUR directory entry.

## Enumerations

- enum mozzarella_ico_format { MOZZARELLA_ICO_FORMAT_BMP = 0 , MOZZARELLA_ICO_FORMAT_PNG = 1 }

## Detailed Description

Unified header for mozzarella's types.

## Macro Definition Documentation

### MOZZARELLA_MAX_BATCH_FRAMES

`#define MOZZARELLA_MAX_BATCH_FRAMES 16u`

Maximum number of frames delivered in one callback batch.

## Typedef Documentation

### mozzarella_animation_info_t

`typedef struct mozzarella_animation_info mozzarella_animation_info_t`

Animation metadata shared by all batches of one call.

### mozzarella_batch_fn

`typedef b32(* mozzarella_batch_fn) (void *context, const mozzarella_animation_info_t *info, const mozzarella_frame_t *frames, u32 frame_count, string *err)`

Receive one batch of decoded animation frames.

Frames are in playback order and their pixels remain valid only for the duration of the callback. Returning false aborts decoding; any error set through `err` is preserved by mozzarella_decode_animation.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| context     | Caller-supplied context.                           |
| info        | Decoded animation metadata.                        |
| frames      | Contiguous frames, valid only during the callback. |
| frame_count | Number of frames in `frames`, nonzero.             |
| err         | Optional error string, or null.                    |

**Returns**

True to continue, false to abort.

### mozzarella_codec_decode_fn

`typedef b32(* mozzarella_codec_decode_fn) (arena_t *arena, const u8 *bytes, u64 size, mozzarella_image_t *out, string *err)`

Decode function signature for one codec backend.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena | The arena that owns the returned pixels.                  |
| bytes | The encoded image bytes.                                  |
| size  | The size of `bytes` in bytes.                             |
| out   | Receives the decoded image, or a zeroed value on failure. |
| err   | Optional error string, or null.                           |

**Returns**

True on success, false on invalid or truncated input.

### mozzarella_codec_t

`typedef struct mozzarella_codec mozzarella_codec_t`

Descriptor returned by the sniffer.

### mozzarella_frame_t

`typedef struct mozzarella_frame mozzarella_frame_t`

One composited frame in a callback batch.

### mozzarella_ico_entry_t

`typedef struct mozzarella_ico_entry mozzarella_ico_entry_t`

Metadata for one ICO or CUR directory entry.

### mozzarella_ico_format_t

`typedef enum mozzarella_ico_format mozzarella_ico_format_t`

Payload encoding of one ICO or CUR directory entry.

### mozzarella_image_t

`typedef struct mozzarella_image mozzarella_image_t`

A decoded RGBA8 image.

### mozzarella_metadata_t

`typedef struct mozzarella_metadata mozzarella_metadata_t`

Header-only image metadata returned by mozzarella_probe.

## Enumeration Type Documentation

### mozzarella_ico_format

`enum mozzarella_ico_format`

Payload encoding of one ICO or CUR directory entry.

**Enumerator**

| Enumerator | Description |
|------------|-------------|
| MOZZARELLA_ICO_FORMAT_BMP | BMP or DIB payload. |
| MOZZARELLA_ICO_FORMAT_PNG | PNG payload.        |
