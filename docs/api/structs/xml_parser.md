# xml_parser Struct Reference

Mutable state for one parse call.

## Data Fields

- arena_t \* arena

- const u8 \* base

- u64 len

- u64 pos

- const u8 \* raw

- u64 raw_len

- u64 bom_len

- xml_encoding_t encoding

- b32 decoded

- b32 saw_encoding

- const cstr \* message

- u64 offset

- u64 raw_offset

- b32 raw_offset_set

- xml_node_t \* node_block

- u64 node_used

- u8 \* str_cursor

- u64 str_left

- u8 \* text_base

- u64 text_len

- u64 text_cap

## Detailed Description

Mutable state for one parse call.

## Field Documentation

### arena

`arena_t* xml_parser::arena`

Arena all result allocations come from.

### base

`const u8* xml_parser::base`

Decoded UTF-8 text being parsed.

### bom_len

`u64 xml_parser::bom_len`

Byte order mark length in `raw`.

### decoded

`b32 xml_parser::decoded`

Whether `base` is a decoded copy.

### encoding

`xml_encoding_t xml_parser::encoding`

Detected input encoding.

### len

`u64 xml_parser::len`

Length of `base` in bytes.

### message

`const cstr* xml_parser::message`

First error message, or `null`.

### node_block

`xml_node_t* xml_parser::node_block`

Current node block.

### node_used

`u64 xml_parser::node_used`

Nodes used in the current block.

### offset

`u64 xml_parser::offset`

First error offset in `base`.

### pos

`u64 xml_parser::pos`

Current read offset in `base`.

### raw

`const u8* xml_parser::raw`

Original input bytes.

### raw_len

`u64 xml_parser::raw_len`

Original input length in bytes.

### raw_offset

`u64 xml_parser::raw_offset`

Raw failure offset for decode errors.

### raw_offset_set

`b32 xml_parser::raw_offset_set`

Whether `raw_offset` overrides mapping.

### saw_encoding

`b32 xml_parser::saw_encoding`

Whether the XML declaration named an encoding.

### str_cursor

`u8* xml_parser::str_cursor`

Current string slab cursor.

### str_left

`u64 xml_parser::str_left`

Bytes left in the current string slab.

### text_base

`u8* xml_parser::text_base`

Pending coalesced text buffer.

### text_cap

`u64 xml_parser::text_cap`

Bytes allocated for the pending text buffer.

### text_len

`u64 xml_parser::text_len`

Bytes used in the pending text buffer.

The documentation for this struct was generated from the following file:

src/htils/xml.c
