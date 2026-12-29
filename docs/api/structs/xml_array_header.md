# xml_array_header Struct Reference

The hidden capacity of an attribute or child array.

## Data Fields

- u64 cap

- u64 pad

## Detailed Description

The hidden capacity of an attribute or child array.

Sits immediately before the public array in an arena allocation so xml_node_t stays small and friendly to inspect.

## Field Documentation

### cap

`u64 xml_array_header::cap`

Allocated element slots.

### pad

`u64 xml_array_header::pad`

Keeps the payload aligned like an arena allocation.

The documentation for this struct was generated from the following file:

src/htils/xml.c
