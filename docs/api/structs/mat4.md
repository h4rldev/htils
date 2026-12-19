# mat4 Struct Reference

mat4

A 4x4 matrix of `f32` in column-major order.

`#include <math.h>`

## Data Fields

- f32 m \[16\]

## Detailed Description

A 4x4 matrix of `f32` in column-major order.

Element `(row, column)` lives at `m[column * 4 + row]`, the layout OpenGL and Vulkan expect when a matrix is uploaded as sixteen floats. The constructors and mat4_mul() follow that order, so `mat4_mul(a, b)` applies `b` first and then `a`.

<div class="formalpara">

<div class="title">

See also

</div>

mat4_identity(), mat4_mul()

</div>

## Field Documentation

### m

m

mat4

mat4

m

`f32 mat4::m[16]`

The sixteen elements, column by column.

The documentation for this struct was generated from the following file:

include/htils/math.h
