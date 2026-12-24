# mozzarella

A small C image decoder that turns encoded bytes into non-premultiplied RGBA8
pixels. It has no rendering, windowing, texture, or GUI dependency, and no
global state or teardown call.

## Pixel contract

\ref mozzarella_image_t holds `pixels`, `width`, and `height`. Pixels are
straight RGBA8, row-major, top-left origin, exactly `width * height * 4` bytes
with no padding or stride. Decoded output lives in the caller's arena.

The decode limit is \ref MOZZARELLA_MAX_PIXELS. Invalid, truncated, or oversized
input returns false, zeroes the output, and sets a short static error when
non-null.

## Public headers

### Umbrella (\ref mozzarella.h "mozzarella.h")

Include `<mozzarella.h>` to pull in every public header. It includes
\ref mozzarella/animation.h "animation.h", \ref mozzarella/codecs.h "codecs.h",
\ref mozzarella/decode.h "decode.h", \ref mozzarella/error.h "error.h",
\ref mozzarella/file.h "file.h", \ref mozzarella/ico.h "ico.h",
\ref mozzarella/limits.h "limits.h", \ref mozzarella/probe.h "probe.h",
\ref mozzarella/sniff.h "sniff.h", and \ref mozzarella/types.h "types.h".

### Types (\ref mozzarella/types.h "mozzarella/types.h")

Defines \ref mozzarella_image_t, \ref mozzarella_metadata_t,
\ref mozzarella_animation_info_t, \ref mozzarella_frame_t,
\ref mozzarella_ico_entry_t, \ref mozzarella_ico_format_t,
\ref mozzarella_codec_t, \ref mozzarella_codec_decode_fn, and
\ref mozzarella_batch_fn.

### Decoding (\ref mozzarella/decode.h "mozzarella/decode.h")

Decode encoded bytes with \ref mozzarella_decode and read the sniffed format
name with \ref mozzarella_codec_name.

### File decoding (\ref mozzarella/file.h "mozzarella/file.h")

Decode a file with \ref mozzarella_decode_file or one animation cycle with
\ref mozzarella_decode_animation_file. Both release their temporary file
buffers before returning.

### Metadata probing (\ref mozzarella/probe.h "mozzarella/probe.h")

Read header and animation metadata without allocating pixels using
\ref mozzarella_probe. Parse an EXIF-style orientation with
\ref mozzarella_probe_exif_orientation.

### Animation (\ref mozzarella/animation.h "mozzarella/animation.h")

Decode one complete animation cycle in caller-sized batches with
\ref mozzarella_decode_animation and the \ref mozzarella_batch_fn callback.
Frame pixels are borrowed and valid only during the callback.

### ICO and CUR directories (\ref mozzarella/ico.h "mozzarella/ico.h")

List directory entries with \ref mozzarella_ico_list, decode one entry by index
with \ref mozzarella_ico_decode_index, or decode the first entry matching exact
dimensions with \ref mozzarella_ico_decode_size.

### Errors (\ref mozzarella/error.h "mozzarella/error.h")

Set a static error string with \ref mozzarella_error_set.

### Limits (\ref mozzarella/limits.h "mozzarella/limits.h")

Defines \ref MOZZARELLA_MAX_PIXELS and the shared dimension and allocation
check \ref mozzarella_image_prepare.

### Sniffing (\ref mozzarella/sniff.h "mozzarella/sniff.h")

Select a codec descriptor with \ref mozzarella_sniff. The same sniff path
drives decoding, probing, and \ref mozzarella_codec_name.

## Codec headers (\ref mozzarella/codecs.h "mozzarella/codecs.h")

Codec-specific entry points are grouped under `codecs.h`:

- \ref mozzarella/codecs/wuffs.h "mozzarella/codecs/wuffs.h" for PNG, APNG,
  GIF, BMP, WBMP, NIE, and TGA.
- \ref mozzarella/codecs/jpeg.h "mozzarella/codecs/jpeg.h" for JPEG.
- \ref mozzarella/codecs/webp.h "mozzarella/codecs/webp.h" for WebP and
  animated WebP.
- \ref mozzarella/codecs/tiff.h "mozzarella/codecs/tiff.h" for TIFF.
- \ref mozzarella/codecs/avif.h "mozzarella/codecs/avif.h" for still AVIF.
- \ref mozzarella/codecs/heif.h "mozzarella/codecs/heif.h" for still HEIF.
- \ref mozzarella/codecs/jxl.h "mozzarella/codecs/jxl.h" for still JPEG XL.
- \ref mozzarella/codecs/svg.h "mozzarella/codecs/svg.h" for SVG.
- \ref mozzarella/codecs/ico.h "mozzarella/codecs/ico.h" for ICO and CUR
  payloads.
- \ref mozzarella/codecs/qoi.h "mozzarella/codecs/qoi.h" for QOI.
- \ref mozzarella/codecs/pnm.h "mozzarella/codecs/pnm.h" for PNM.
- \ref mozzarella/codecs/pam.h "mozzarella/codecs/pam.h" for PAM.
