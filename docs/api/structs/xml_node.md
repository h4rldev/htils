# xml_node Struct Reference

An XML node with a tagged union payload.

`#include <xml.h>`

## Data Fields

- xml_node_type_t type

- union {

  -    struct {

    -       string name

    -       xml_attr_t \* attrs

    -       u64 attr_len

    -       xml_node_t \*\* children

    -       u64 child_len

  -    } element

  -    string text

- } as

## Detailed Description

An XML node with a tagged union payload.

Read `type` first, then the matching member of `as`. Nodes, attribute arrays, child arrays, and string bytes are allocated in the arena passed to xml_parse(), so the tree is valid until the arena is reset or freed.

> [!NOTE]
> Children mix element and text nodes in document order. Text nodes are coalesced, so two text nodes are never adjacent and an empty document fragment produces no text node. Text nodes always have a positive length.

## Field Documentation

### \[union\]

`union { ... } xml_node::as`

Payload selected by `type`.

### attr_len

`u64 xml_node::attr_len`

Number of attributes.

### attrs

`xml_attr_t* xml_node::attrs`

Attributes in input order, or `null`.

### child_len

`u64 xml_node::child_len`

Number of child nodes.

### children

`xml_node_t** xml_node::children`

Child nodes in order, or `null`.

### \[struct\]

`struct { ... } xml_node::element`

Payload for XML_NODE_ELEMENT.

### name

`string xml_node::name`

Raw element name.

### text

`string xml_node::text`

Payload for XML_NODE_TEXT.

### type

`xml_node_type_t xml_node::type`

The active member of `as`.

The documentation for this struct was generated from the following file:

include/htils/xml.h
