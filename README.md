# mozzarella

Mozzarella is a small image decoder. It decodes encoded image bytes into a 
flat RGBA8 pixel buffer that a consumer can upload as a texture.

## Pixel contract

Decoded images are `mozzarella_image_t` values:

- `pixels`: `width * height * 4` bytes, RGBA8, non-premultiplied, row-major,
  top-left origin, with no padding or stride.
- `width`, `height`: nonzero pixel dimensions.
- Storage is allocated from the caller's arena.

The fixed decode limit is 64,000,000 pixels. Zero dimensions, overflow, invalid
or truncated input, and oversized images fail with a false return and a short
static error string when `err` is non-null. On failure `out` is zeroed.

## Supported formats

The format is sniffed from the bytes; callers do not pass a format enum.

- Wuffs: PNG, GIF (first frame only), BMP, WBMP, NIE, TGA
- libjpeg-turbo: JPEG
- libwebp: WebP still images; the current single-image API returns the first
  frame, and animated WebP is planned for the animation API
- resvg: SVG with a barebones vector-only policy; text, embedded raster
  images, and external resources are rejected
- In-tree: ICO and CUR over PNG or BMP payloads, QOI, PNM (P1-P6), PAM (P7)

An animation API is planned for animated GIF, APNG, and WebP; the current
single-image decoders return only the first frame. EXIF orientation, color
management, scaling, cropping, and rotation are out of scope.

## API

```c
#include <mozzarella.h>

b32 mozzarella_decode(arena_t *arena, const u8 *bytes, u64 size,
                      mozzarella_image_t *out, string *err);

b32 mozzarella_decode_file(arena_t *arena, const cstr *path,
                           mozzarella_image_t *out, string *err);

const cstr *mozzarella_codec_name(const u8 *bytes, u64 size);
```

`mozzarella_codec_name` uses the same sniff path as `mozzarella_decode` and
returns a static format name such as `"png"` or `"jpeg"`, or null when nothing
matches. There is no teardown call; decoded pixels live in the caller's arena.

## Build and tests

Mozzarella builds with Conjure and a GNU11 C compiler. The Nix flake is one
convenient way to get the toolchain and libraries, but it is not required:
install the packages below with your system package manager and make sure
`pkg-config` can find them.

```sh
# Optional Nix dev shell
nix develop

conjure as debug build
conjure as debug test png
```

Tests live in `src/tests/` with embedded byte fixtures. The debug profile enables
ASan, UBSan, and LSan.

## Dependencies

Build tools:

- [Conjure](https://codeberg.org/h4rl/conjure)
- C compiler with GNU11 support
- mold linker
- pkg-config

Libraries, with their pkg-config module names:

- [htils](https://github.com/h4rldev/htils) (`htils-threadsafe`)
- [Wuffs](https://github.com/google/wuffs) (`wuffs`)
- [libjpeg-turbo](https://github.com/libjpeg-turbo/libjpeg-turbo) (`libturbojpeg`)
- [libwebp](https://chromium.googlesource.com/webm/libwebp) (`libwebpdecoder`)
- [resvg](https://github.com/linebender/resvg) (`resvg`)

The Nix flake provides these packages in its dev shell.

## License

Mozzarella is licensed under the BSD-3 Clause License - See [LICENSE](LICENSE) for more details.
