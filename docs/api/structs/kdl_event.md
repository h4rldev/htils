# kdl_event Struct Reference

One pull-parser event.

`#include <kdl.h>`

## Data Fields

- kdl_event_type_t type

- union {

  -    struct {

    -       string name

    -       string annotation

  -    } node

  -    struct {

    -       string name

    -       kdl_value_t value

  -    } property

  -    kdl_value_t argument

- } as

## Detailed Description

One pull-parser event.

Read `type` first, then the matching member of `as`. Child blocks produce nested KDL_EVENT_START_NODE and KDL_EVENT_END_NODE pairs without separate child begin or end events. All decoded strings are owned by the parser's scratch arena and remain valid only until the next kdl_parser_next() call.

## Field Documentation

### annotation

`string kdl_event::annotation`

Decoded node type annotation, or empty.

### argument

`kdl_value_t kdl_event::argument`

Payload for KDL_EVENT_ARGUMENT.

### \[union\]

`union { ... } kdl_event::as`

Payload selected by `type`.

### name

`string kdl_event::name`

Decoded node name.

Decoded property name.

### \[struct\]

`struct { ... } kdl_event::node`

Payload for KDL_EVENT_START_NODE.

### \[struct\]

`struct { ... } kdl_event::property`

Payload for KDL_EVENT_PROPERTY.

### type

`kdl_event_type_t kdl_event::type`

The active member of `as`.

### value

`kdl_value_t kdl_event::value`

Property value.

The documentation for this struct was generated from the following file:

include/htils/kdl.h
