# mozzarella_frame_batch Struct Reference

Batch accumulator and callback state.

`#include <batch.h>`

## Data Fields

- mozzarella_animation_info_t info

- mozzarella_batch_fn on_batch

- void \* context

- mozzarella_frame_t \* frames

- u8 \* pixels

- u32 batch_size

- u32 count

- u32 emitted

- u64 frame_bytes

## Detailed Description

Batch accumulator and callback state.

## Field Documentation

### batch_size

`u32 mozzarella_frame_batch::batch_size`

Maximum frames per callback.

### context

`void* mozzarella_frame_batch::context`

Callback context.

### count

`u32 mozzarella_frame_batch::count`

Frames in the current batch.

### emitted

`u32 mozzarella_frame_batch::emitted`

Frames pushed so far.

### frame_bytes

`u64 mozzarella_frame_batch::frame_bytes`

RGBA8 bytes per full canvas.

### frames

`mozzarella_frame_t* mozzarella_frame_batch::frames`

Batch descriptor array.

### info

`mozzarella_animation_info_t mozzarella_frame_batch::info`

Shared animation metadata.

### on_batch

`mozzarella_batch_fn mozzarella_frame_batch::on_batch`

Callback to invoke.

### pixels

`u8* mozzarella_frame_batch::pixels`

Copied batch pixel storage.

The documentation for this struct was generated from the following file:

include/mozzarella/batch.h
