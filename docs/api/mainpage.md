# mozzarella

A small C image decoder that turns encoded bytes into non-premultiplied RGBA8 pixels. It has no rendering, windowing, texture, or GUI dependency, and no global state or teardown call.

## Pixel contract

mozzarella_image_t holds `pixels`, `width`, and `height`. Pixels are straight RGBA8, row-major, top-left origin, exactly `width * height * 4` bytes with no padding or stride. Decoded output lives in the caller's arena.

The decode limit is MOZZARELLA_MAX_PIXELS. Invalid, truncated, or oversized input returns false, zeroes the output, and sets a short static error when non-null.

## Public headers

### Umbrella (mozzarella.h)

Include `<mozzarella.h>` to pull in every public header. It includes animation.h, codecs.h, decode.h, error.h, file.h, ico.h, limits.h, probe.h, sniff.h, and types.h.

### Types (mozzarella/types.h)

Defines mozzarella_image_t, mozzarella_metadata_t, mozzarella_animation_info_t, mozzarella_frame_t, mozzarella_ico_entry_t, mozzarella_ico_format_t, mozzarella_codec_t, mozzarella_codec_decode_fn, and mozzarella_batch_fn.

### Decoding (mozzarella/decode.h)

Decode encoded bytes with mozzarella_decode and read the sniffed format name with mozzarella_codec_name.

### File decoding (mozzarella/file.h)

Decode a file with mozzarella_decode_file or one animation cycle with mozzarella_decode_animation_file. Both release their temporary file buffers before returning.

### Metadata probing (mozzarella/probe.h)

Read header and animation metadata without allocating pixels using mozzarella_probe. Parse an EXIF-style orientation with mozzarella_probe_exif_orientation.

### Animation (mozzarella/animation.h)

Decode one complete animation cycle in caller-sized batches with mozzarella_decode_animation and the mozzarella_batch_fn callback. Frame pixels are borrowed and valid only during the callback.

### ICO and CUR directories (mozzarella/ico.h)

List directory entries with mozzarella_ico_list, decode one entry by index with mozzarella_ico_decode_index, or decode the first entry matching exact dimensions with mozzarella_ico_decode_size.

### Errors (mozzarella/error.h)

Set a static error string with mozzarella_error_set.

### Limits (mozzarella/limits.h)

Defines MOZZARELLA_MAX_PIXELS and the shared dimension and allocation check mozzarella_image_prepare.

### Sniffing (mozzarella/sniff.h)

Select a codec descriptor with mozzarella_sniff. The same sniff path drives decoding, probing, and mozzarella_codec_name.

## Codec headers (mozzarella/codecs.h)

Codec-specific entry points are grouped under `codecs.h`:

- mozzarella/codecs/wuffs.h for PNG, APNG, GIF, BMP, WBMP, NIE, and TGA.

- mozzarella/codecs/jpeg.h for JPEG.

- mozzarella/codecs/webp.h for WebP and animated WebP.

- mozzarella/codecs/tiff.h for TIFF.

- mozzarella/codecs/avif.h for still AVIF.

- mozzarella/codecs/heif.h for still HEIF.

- mozzarella/codecs/jxl.h for still JPEG XL.

- mozzarella/codecs/svg.h for SVG.

- mozzarella/codecs/ico.h for ICO and CUR payloads.

- mozzarella/codecs/qoi.h for QOI.

- mozzarella/codecs/pnm.h for PNM.

- mozzarella/codecs/pam.h for PAM.
