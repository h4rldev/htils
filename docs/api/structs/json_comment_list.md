# json_comment_list Struct Reference

An ordered list of comments.

`#include <json.h>`

## Data Fields

- json_comment_t \* items

- u64 len

## Detailed Description

An ordered list of comments.

> [!NOTE]
> An empty list has a `null` `items` and a `len` of `0`.

## Field Documentation

### items

`json_comment_t* json_comment_list::items`

Comments in input order, or `null` when empty.

### len

`u64 json_comment_list::len`

Number of comments.

The documentation for this struct was generated from the following file:

include/htils/json.h
