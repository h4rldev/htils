# json_comments Struct Reference

Comments attached to a json_value_t.

`#include <json.h>`

## Data Fields

- json_comment_list_t leading

- json_comment_list_t trailing

- json_comment_list_t inner

## Detailed Description

Comments attached to a json_value_t.

Allocated only for values that have at least one attached comment. `leading` holds comments before the value, `trailing` holds comments after it, and `inner` holds comments before a container's closing delimiter. In an object, comments before a key attach to that entry's value.

## Field Documentation

### inner

`json_comment_list_t json_comments::inner`

Comments before a close delimiter.

### leading

`json_comment_list_t json_comments::leading`

Comments before the value.

### trailing

`json_comment_list_t json_comments::trailing`

Comments after the value.

The documentation for this struct was generated from the following file:

include/htils/json.h
