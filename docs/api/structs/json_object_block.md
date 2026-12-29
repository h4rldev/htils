# json_object_block Struct Reference

One arena block holding an object header and its entries.

## Data Fields

- json_object_header_t header

- json_object_entry_t entries \[1\]

## Detailed Description

One arena block holding an object header and its entries.

## Field Documentation

### entries

`json_object_entry_t json_object_block::entries[1]`

First entry, followed by the rest.

### header

`json_object_header_t json_object_block::header`

Hidden object metadata.

The documentation for this struct was generated from the following file:

src/htils/json.c
