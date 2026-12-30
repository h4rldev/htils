# kdl_frame Struct Reference

One open node on the parser's iterative frame stack.

## Data Fields

- kdl_frame_state_t state

- kdl_frame_state_t prev

- b32 mute

- b32 have_sep

## Detailed Description

One open node on the parser's iterative frame stack.

## Field Documentation

### have_sep

`b32 kdl_frame::have_sep`

Separator already consumed after an entry.

### mute

`b32 kdl_frame::mute`

Suppress events for this node and children.

### prev

`kdl_frame_state_t kdl_frame::prev`

State restored after a skipped block.

### state

`kdl_frame_state_t kdl_frame::state`

Which part of the node is being scanned.

The documentation for this struct was generated from the following file:

src/htils/kdl.c
