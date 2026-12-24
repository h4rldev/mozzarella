# include/mozzarella/file.h File Reference

File-backed image decoding.

    #include <htils/arena.h>
    #include <htils/basictypes.h>
    #include <htils/string.h>
    #include <mozzarella/types.h>

## Functions

- b32 mozzarella_decode_file (arena_t \*arena, const cstr \*path, mozzarella_image_t \*out, string \*err)

  Read a file and decode it as an image.

- b32 mozzarella_decode_animation_file (const cstr \*path, u32 batch_size, mozzarella_batch_fn on_batch, void \*context, string \*err)

  Read a file and decode one complete animation cycle.

## Detailed Description

File-backed image decoding.

## Function Documentation

### mozzarella_decode_animation_file()

`b32 mozzarella_decode_animation_file (const cstr * path, u32 batch_size, mozzarella_batch_fn on_batch, void * context, string * err)`

Read a file and decode one complete animation cycle.

Reads the complete file with the same explicit stdio error handling as mozzarella_decode_file, invokes mozzarella_decode_animation, and releases the temporary file buffer before returning, including callback abort and decode failure. On failure `err` receives a short static ASCII message when non-null.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| path       | The file path.                                               |
| batch_size | Frames per callback batch, 1 to MOZZARELLA_MAX_BATCH_FRAMES. |
| on_batch   | Batch callback, called at least once on success.             |
| context    | Caller context passed to `on_batch`.                         |
| err        | Optional error string, or null.                              |

**Returns**

True when every frame was delivered, false on file read, invalid input, unsupported format, abort, or callback failure.

### mozzarella_decode_file()

`b32 mozzarella_decode_file (arena_t * arena, const cstr * path, mozzarella_image_t * out, string * err)`

Read a file and decode it as an image.

Reads the file with explicit stdio error handling, decodes the bytes with mozzarella_decode, and frees its temporary file buffer before returning.

**Precondition**

`out` must be valid and cannot be null.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena | The arena that owns the returned pixels.                  |
| path  | The file path.                                            |
| out   | Receives the decoded image, or a zeroed value on failure. |
| err   | Optional error string, or null.                           |

**Returns**

True on success, false on read, decoding, or unsupported-format failure.

