# quat Struct Reference

quat

A rotation quaternion of `f32`.

`#include <math.h>`

## Data Fields

- f32 x

- f32 y

- f32 z

- f32 w

## Detailed Description

A rotation quaternion of `f32`.

Stored as `(x, y, z, w)`, where `w` is the scalar part. Unit length rotations only; quat_normalize() restores that after repeated products.

<div class="formalpara">

<div class="title">

See also

</div>

quat_axis_angle(), quat_to_mat4()

</div>

## Field Documentation

### w

w

quat

quat

w

`f32 quat::w`

The scalar part.

### x

x

quat

quat

x

`f32 quat::x`

The x component of the vector part.

### y

y

quat

quat

y

`f32 quat::y`

The y component of the vector part.

### z

z

quat

quat

z

`f32 quat::z`

The z component of the vector part.

The documentation for this struct was generated from the following file:

include/htils/math.h
