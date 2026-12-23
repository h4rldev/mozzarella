# mozzarella

A small C image decoder that turns encoded bytes into non-premultiplied RGBA8
pixels. It is codec-only: no rendering, windowing, texture objects, or GUI
dependency.

## Table of contents

- [Pixel contract](#pixel-contract)
- [Supported formats](#supported-formats)
- [API](#api)
  - [Animation](#animation)
- [Planned TODOs](#todos)
- [Build and tests](#build-and-tests)
- [Dependencies](#dependencies)
- [License](#license)

## Pixel contract

`mozzarella_image_t` holds `pixels`, `width`, and `height`. Pixels are RGBA8,
non-premultiplied, row-major, top-left origin, exactly `width * height * 4`
bytes with no padding or stride.

The decode limit is 64,000,000 pixels. Invalid, truncated, or oversized input
returns false, zeroes `out`, and sets a short static error when `err` is
non-null.

Static output lives in the caller's arena. Animation frame pixels are borrowed,
full-canvas RGBA8 images valid only until the batch callback returns.

## Supported formats

The format is sniffed from the input bytes.

- PNG, APNG, GIF, BMP, WBMP, NIE, TGA (Wuffs)
- JPEG (libjpeg-turbo)
- WebP and animated WebP (libwebp)
- SVG (resvg, barebones vector-only; text, embedded rasters, and external
  resources are rejected)
- ICO and CUR over PNG or BMP payloads (largest directory entry), QOI, PNM
  (P1-P6), PAM (P7) (in-tree)

Static decoding returns the first frame of animated GIF, APNG, and WebP. The
animation API decodes one complete cycle for those formats; other formats
produce a one-frame cycle. SVG animation is not evaluated.

## API

```c
#include <mozzarella.h>

b32 mozzarella_decode(arena_t *arena, const u8 *bytes, u64 size,
                      mozzarella_image_t *out, string *err);

b32 mozzarella_decode_file(arena_t *arena, const cstr *path,
                           mozzarella_image_t *out, string *err);

const cstr *mozzarella_codec_name(const u8 *bytes, u64 size);

b32 mozzarella_decode_animation(const u8 *bytes, u64 size, u32 batch_size,
                                mozzarella_batch_fn on_batch, void *context,
                                string *err);
```

`mozzarella_codec_name` uses the same sniff path as decoding and returns a
static name such as `"png"` or `"jpeg"`, or null. There is no global state and
no teardown call. `mozzarella_decode_file` releases its temporary file buffer
before returning.

### Animation

```c
typedef b32 (*mozzarella_batch_fn)(void *context,
                                   const mozzarella_animation_info_t *info,
                                   const mozzarella_frame_t *frames,
                                   u32 frame_count, string *err);
```

`mozzarella_decode_animation` decodes one complete cycle in playback order and
never repeats it. `info->loop_count` is the total cycle count, with `0` meaning
infinite; the caller applies the repeat policy.

- `batch_size` is 1 to `MOZZARELLA_MAX_BATCH_FRAMES` (16). Every callback
  receives exactly `batch_size` frames except the final partial batch.
  `width * height * batch_size` must stay within the 64,000,000-pixel limit.
- Frame delay is `delay_num / delay_den` seconds with a nonzero denominator;
  static inputs produce one frame with delay `0/1` and `loop_count` 1.
- Frame pixels are valid only during the callback. Returning false aborts
  decoding, preserving a callback-set error or setting a generic abort error.
- Temporary decode and batch storage is released before the call returns.

## TODOs

- [ ] Extend documentation.
- [ ] Metadata probe API exposing format name, dimensions, frame count, loop
  count, and basic orientation metadata without decoding pixels.
- [ ] EXIF orientation handling, exposing orientation metadata so consumers can
  orient pixels or textures without forcing a transform in the decoder.
- [ ] Animation file helper matching `mozzarella_decode_file`, so callers can
  decode an animation from a path without buffering the file themselves.
- [ ] ICO/CUR directory listing and per-size decoding instead of always
  choosing the largest entry.
- [ ] ICC color profile handling.
- [ ] TIFF decoding.
- [ ] AVIF/HEIF decoding.
- [ ] JPEG XL decoding.

## Build and tests

Install the [dependencies](#dependencies) so `pkg-config` can find them, then
build and test with Conjure:

```sh
conjure as debug build
conjure as debug test png
```

The repo has direnv enabled, so Nix users can load the shell automatically
when entering the directory. If you are not using direnv, run `nix develop`
instead.

Tests live in `src/tests/` with embedded fixtures. The debug profile enables
ASan, UBSan, and LSan.

## Dependencies

Build tools:

- [Conjure](https://codeberg.org/h4rl/conjure)
- C compiler with GNU11 support
- mold linker
- pkg-config

Libraries, with pkg-config module names:

- [htils](https://github.com/h4rldev/htils) (`htils-threadsafe`)
- [Wuffs](https://github.com/google/wuffs) (`wuffs`)
- [libjpeg-turbo](https://github.com/libjpeg-turbo/libjpeg-turbo) (`libturbojpeg`)
- [libwebp](https://chromium.googlesource.com/webm/libwebp) (`libwebpdecoder`,
  `libwebpdemux`)
- [resvg](https://github.com/linebender/resvg) (`resvg`)

## License

mozzarella is licensed under the BSD-3-Clause License - See [LICENSE](LICENSE) for details.
