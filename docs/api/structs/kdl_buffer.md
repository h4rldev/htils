# kdl_buffer Struct Reference

A growable byte buffer used while decoding strings.

## Data Fields

- u8 \* base

- u64 len

- u64 cap

- arena_t \* arena

## Detailed Description

A growable byte buffer used while decoding strings.

Starts on caller-provided stack storage when available, then grows by allocating from `arena` and copying the current contents. The arena may be a scratch arena whose lifetime the caller manages.

## Field Documentation

### arena

`arena_t* kdl_buffer::arena`

Arena used when growth is needed.

### base

`u8* kdl_buffer::base`

Current bytes.

### cap

`u64 kdl_buffer::cap`

Bytes available in `base`.

### len

`u64 kdl_buffer::len`

Bytes used.

The documentation for this struct was generated from the following file:

src/htils/kdl.c
