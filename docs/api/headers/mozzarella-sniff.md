# include/mozzarella/sniff.h File Reference

Byte format sniffing.

    #include <htils/basictypes.h>
    #include <mozzarella/types.h>

## Functions

- const mozzarella_codec_t \* mozzarella_sniff (const u8 \*bytes, u64 size)

  Select a codec descriptor from encoded bytes.

## Detailed Description

Byte format sniffing.

## Function Documentation

### mozzarella_sniff()

`const mozzarella_codec_t * mozzarella_sniff (const u8 * bytes, u64 size)`

Select a codec descriptor from encoded bytes.

Formats with magic signatures are checked first. Weak formats such as TGA run last with conservative header validation.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| bytes | The encoded image bytes.      |
| size  | The size of `bytes` in bytes. |

**Returns**

The matching codec descriptor, or null.

