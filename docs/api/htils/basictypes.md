# include/htils/basictypes.h File Reference

include/htils/basictypes.h

Fixed-width integer, boolean, and string type aliases.

    #include <stddef.h>
    #include <stdint.h>

## Macros

- \#define true   (1)

- \#define false   (0)

- \#define thread_local   \_Thread_local

- \#define HTILS_ALIGNMENT   (\_Alignof(max_align_t))

  Alignment of the strictest fundamental type.

- \#define null   NULL

## Typedefs

- typedef uint8_t u8

- typedef uint16_t u16

- typedef uint32_t u32

- typedef uint64_t u64

- typedef int8_t i8

- typedef int16_t i16

- typedef int32_t i32

- typedef int64_t i64

- typedef float f32

- typedef double f64

- typedef u32 b32

- typedef char cstr

- typedef unsigned char ucstr

## Detailed Description

Fixed-width integer, boolean, and string type aliases.

## Macro Definition Documentation

### false

false

basictypes.h

basictypes.h

false

`#define false (0)`

Defines false as 0.

### HTILS_ALIGNMENT

HTILS_ALIGNMENT

basictypes.h

basictypes.h

HTILS_ALIGNMENT

`#define HTILS_ALIGNMENT (_Alignof(max_align_t))`

Alignment of the strictest fundamental type.

`_Alignof(max_align_t)` where the C library exposes it (GCC and Clang). MSVC's C mode has no `max_align_t`, so `_Alignof(long double)` stands in, the strictest fundamental alignment there.

### null

null

basictypes.h

basictypes.h

null

`#define null NULL`

Make NULL lower-case.

### thread_local

thread_local

basictypes.h

basictypes.h

thread_local

`#define thread_local _Thread_local`

Borrow thread_local from threads.h without using threads.h

### true

true

basictypes.h

basictypes.h

true

`#define true (1)`

Defines true as 1.

## Typedef Documentation

### b32

b32

basictypes.h

basictypes.h

b32

`typedef u32 b32`

Boolean, stored as a 32-bit int (cheaper to pass/return than `_Bool`).

### cstr

cstr

basictypes.h

basictypes.h

cstr

`typedef char cstr`

Character; htils' char alias.

### f32

f32

basictypes.h

basictypes.h

f32

`typedef float f32`

Alias of float for better naming conventions.

### f64

f64

basictypes.h

basictypes.h

f64

`typedef double f64`

Alias of double for better naming conventions.

### i16

i16

basictypes.h

basictypes.h

i16

`typedef int16_t i16`

Alias of int16_t for better naming conventions.

### i32

i32

basictypes.h

basictypes.h

i32

`typedef int32_t i32`

Alias of int32_t for better naming conventions.

### i64

i64

basictypes.h

basictypes.h

i64

`typedef int64_t i64`

Alias of int64_t for better naming conventions.

### i8

i8

basictypes.h

basictypes.h

i8

`typedef int8_t i8`

Alias of int8_t for better naming conventions.

### u16

u16

basictypes.h

basictypes.h

u16

`typedef uint16_t u16`

Alias of uint16_t for better naming conventions.

### u32

u32

basictypes.h

basictypes.h

u32

`typedef uint32_t u32`

Alias of uint32_t for better naming conventions.

### u64

u64

basictypes.h

basictypes.h

u64

`typedef uint64_t u64`

Alias of uint64_t for better naming conventions.

### u8

u8

basictypes.h

basictypes.h

u8

`typedef uint8_t u8`

Alias of uint8_t for better naming conventions.

### ucstr

ucstr

basictypes.h

basictypes.h

ucstr

`typedef unsigned char ucstr`

Unsigned character; htils' unsigned char alias.
