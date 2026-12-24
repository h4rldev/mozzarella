# include/mozzarella/error.h File Reference

Static error message helper.

    #include <htils/basictypes.h>
    #include <htils/string.h>

## Functions

- void mozzarella_error_set (string \*err, const cstr \*message)

  Set an error to a static ASCII message.

## Detailed Description

Static error message helper.

## Function Documentation

### mozzarella_error_set()

`void mozzarella_error_set (string * err, const cstr * message)`

Set an error to a static ASCII message.

Does not allocate. If `err` is null or `message` is null, does nothing. The caller must ensure `message` outlives `err`.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| err     | The error string to set, or null. |
| message | The static message, or null.      |

