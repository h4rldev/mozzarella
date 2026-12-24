# include/mozzarella/limits.h File Reference

Shared decode validation and pixel allocation.

    #include <htils/arena.h>
    #include <htils/basictypes.h>
    #include <htils/string.h>
    #include <mozzarella/types.h>

## Macros

- \#define MOZZARELLA_MAX_PIXELS   64000000u

## Functions

- b32 mozzarella_image_prepare (arena_t \*arena, u32 width, u32 height, mozzarella_image_t \*out, string \*err)

  Validate dimensions and allocate the destination pixel buffer.

## Detailed Description

Shared decode validation and pixel allocation.

## Macro Definition Documentation

### MOZZARELLA_MAX_PIXELS

`#define MOZZARELLA_MAX_PIXELS 64000000u`

Maximum decoded pixel count, as a fixed trust-boundary limit.

## Function Documentation

### mozzarella_image_prepare()

`b32 mozzarella_image_prepare (arena_t * arena, u32 width, u32 height, mozzarella_image_t * out, string * err)`

Validate dimensions and allocate the destination pixel buffer.

Rejects null arguments, zero dimensions, and dimensions over MOZZARELLA_MAX_PIXELS. On success, fills `out` with an arena-owned buffer of exactly `width * height * 4` bytes. On failure, zeroes `out` and fills `err` when non-null.

**Precondition**

`out` must be valid and cannot be null.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena  | The arena that owns the pixel buffer.                      |
| width  | The image width in pixels.                                 |
| height | The image height in pixels.                                |
| out    | Receives the prepared image, or a zeroed value on failure. |
| err    | Optional error string, or null.                            |

**Returns**

True on success, false on validation failure.

