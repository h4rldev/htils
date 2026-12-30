# json_write_options Struct Reference

Formatting options for json_write_opts().

`#include <json.h>`

## Data Fields

- b32 pretty

- b32 jsonc

- json_indent_kind_t indent_kind

- u32 indent_width

- json_newline_kind_t newline

- json_colon_style_t colon_style

- b32 trailing_newline

## Detailed Description

Formatting options for json_write_opts().

A zero-initialized struct writes compact strict JSON, the same as json_write(). Set `pretty` to enable newlines and indentation, and `jsonc` to emit attached comments. When `pretty` is true, the zero values of the other fields select two-space indentation, LF line endings, `": "` key/value spacing, and no trailing newline.

> [!NOTE]
> `indent_kind`, `indent_width`, `newline`, and `colon_style` are ignored while `pretty` is false, except that `newline` selects the line ending for `trailing_newline`.

## Field Documentation

### colon_style

`json_colon_style_t json_write_options::colon_style`

Spacing after a key's colon.

### indent_kind

`json_indent_kind_t json_write_options::indent_kind`

Indentation unit per level.

### indent_width

`u32 json_write_options::indent_width`

Spaces per level, or `0` for two; ignored for tabs.

### jsonc

`b32 json_write_options::jsonc`

Emit attached JSONC comments.

### newline

`json_newline_kind_t json_write_options::newline`

Line ending for pretty output.

### pretty

`b32 json_write_options::pretty`

Enable newlines and indentation; false writes compact.

### trailing_newline

`b32 json_write_options::trailing_newline`

Append one newline after the root value.

The documentation for this struct was generated from the following file:

include/htils/json.h
