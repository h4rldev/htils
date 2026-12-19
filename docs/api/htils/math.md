# include/htils/math.h File Reference

include/htils/math.h

Single-precision vectors, quaternions, and 4x4 matrices.

    #include <htils/basictypes.h>

## Data Structures

- struct vec2

  A two component vector of `f32`.

- struct vec3

  A three component vector of `f32`.

- struct vec4

  A four component vector of `f32`.

- struct quat

  A rotation quaternion of `f32`.

- struct mat4

  A 4x4 matrix of `f32` in column-major order.

## Macros

- \#define htils_min(a, b)

  Returns the smaller of two values.

- \#define htils_max(a, b)

  Returns the larger of two values.

## Functions

- f32 f32_clamp (f32 value, f32 low, f32 high)

  Clamps a value into an inclusive range.

- f32 f32_lerp (f32 from, f32 to, f32 t)

  Linearly interpolates between two values.

- f32 f32_radians (f32 degrees)

  Converts degrees to radians.

- f32 f32_degrees (f32 radians)

  Converts radians to degrees.

- vec2 vec2_add (vec2 a, vec2 b)

  Adds two 2D vectors.

- vec2 vec2_sub (vec2 a, vec2 b)

  Subtracts one 2D vector from another.

- vec2 vec2_scale (vec2 v, f32 scalar)

  Scales a 2D vector.

- f32 vec2_dot (vec2 a, vec2 b)

  Computes the dot product of two 2D vectors.

- f32 vec2_length (vec2 v)

  Computes the length of a 2D vector.

- vec2 vec2_normalize (vec2 v)

  Normalizes a 2D vector to unit length.

- vec3 vec3_add (vec3 a, vec3 b)

  Adds two 3D vectors.

- vec3 vec3_sub (vec3 a, vec3 b)

  Subtracts one 3D vector from another.

- vec3 vec3_scale (vec3 v, f32 scalar)

  Scales a 3D vector.

- f32 vec3_dot (vec3 a, vec3 b)

  Computes the dot product of two 3D vectors.

- vec3 vec3_cross (vec3 a, vec3 b)

  Computes the cross product of two 3D vectors.

- f32 vec3_length (vec3 v)

  Computes the length of a 3D vector.

- vec3 vec3_normalize (vec3 v)

  Normalizes a 3D vector to unit length.

- vec4 vec4_add (vec4 a, vec4 b)

  Adds two 4D vectors.

- vec4 vec4_sub (vec4 a, vec4 b)

  Subtracts one 4D vector from another.

- vec4 vec4_scale (vec4 v, f32 scalar)

  Scales a 4D vector.

- f32 vec4_dot (vec4 a, vec4 b)

  Computes the dot product of two 4D vectors.

- f32 vec4_length (vec4 v)

  Computes the length of a 4D vector.

- vec4 vec4_normalize (vec4 v)

  Normalizes a 4D vector to unit length.

- quat quat_identity (void)

  Returns the identity quaternion.

- quat quat_axis_angle (f32 radians, vec3 axis)

  Builds a quaternion from an axis and an angle.

- quat quat_mul (quat a, quat b)

  Multiplies two quaternions.

- quat quat_normalize (quat q)

  Normalizes a quaternion to unit length.

- vec3 quat_rotate_vec3 (quat q, vec3 v)

  Rotates a 3D vector by a unit quaternion.

- mat4 quat_to_mat4 (quat q)

  Converts a unit quaternion to a rotation matrix.

- mat4 mat4_identity (void)

  Returns the identity 4x4 matrix.

- mat4 mat4_mul (mat4 a, mat4 b)

  Multiplies two 4x4 matrices.

- mat4 mat4_translate (vec3 offset)

  Builds a translation matrix.

- mat4 mat4_scale (vec3 scale)

  Builds a scale matrix.

- mat4 mat4_rotate (f32 radians, vec3 axis)

  Builds a rotation matrix around an axis.

- mat4 mat4_transpose (mat4 m)

  Builds a transposed copy of a matrix.

- mat4 mat4_inverse (mat4 in)

  Inverts a 4x4 matrix.

- mat4 mat4_perspective (f32 fov_y, f32 aspect, f32 near, f32 far)

  Builds a right-handed perspective projection.

- mat4 mat4_ortho (f32 left, f32 right, f32 bottom, f32 top, f32 near, f32 far)

  Builds an orthographic projection.

- mat4 mat4_look_at (vec3 eye, vec3 target, vec3 up)

  Builds a right-handed view matrix.

- vec4 mat4_mul_vec4 (mat4 m, vec4 v)

  Multiplies a matrix by a 4D vector.

- vec3 mat4_mul_point (mat4 m, vec3 point)

  Transforms a 3D point by a matrix.

## Detailed Description

Single-precision vectors, quaternions, and 4x4 matrices.

## Macro Definition Documentation

### htils_max

htils_max

math.h

math.h

htils_max

`#define htils_max( a, b)`

<div data-wrapper="1" role="strong">

Value:

</div>

    ((a > b) ? a : b)

Returns the larger of two values.

Evaluates its arguments more than once, so avoid arguments with side effects.

<div class="formalpara">

<div class="title">

Parameters

</div>

|     |                   |
|-----|-------------------|
| a   | The first value.  |
| b   | The second value. |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The larger value.

</div>

<div class="formalpara">

<div class="title">

See also

</div>

htils_min

</div>

### htils_min

htils_min

math.h

math.h

htils_min

`#define htils_min( a, b)`

<div data-wrapper="1" role="strong">

Value:

</div>

    ((a < b) ? a : b)

Returns the smaller of two values.

Evaluates its arguments more than once, so avoid arguments with side effects.

<div class="formalpara">

<div class="title">

Parameters

</div>

|     |                   |
|-----|-------------------|
| a   | The first value.  |
| b   | The second value. |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The smaller value.

</div>

<div class="formalpara">

<div class="title">

See also

</div>

htils_max

</div>

## Function Documentation

### f32_clamp()

f32_clamp

math.h

math.h

f32_clamp

`f32 f32_clamp (f32 value, f32 low, f32 high)`

Clamps a value into an inclusive range.

The bounds are not compared against each other, so `low` must not exceed `high`.

<div class="formalpara">

<div class="title">

Parameters

</div>

|       |                     |
|-------|---------------------|
| value | The value to clamp. |
| low   | The lower bound.    |
| high  | The upper bound.    |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

`low` when `value` is below it, `high` when above it, the value otherwise.

</div>

### f32_degrees()

f32_degrees

math.h

math.h

f32_degrees

`f32 f32_degrees (f32 radians)`

Converts radians to degrees.

<div class="formalpara">

<div class="title">

Parameters

</div>

|         |                       |
|---------|-----------------------|
| radians | The angle in radians. |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The angle in degrees.

</div>

<div class="formalpara">

<div class="title">

See also

</div>

f32_radians()

</div>

### f32_lerp()

f32_lerp

math.h

math.h

f32_lerp

`f32 f32_lerp (f32 from, f32 to, f32 t)`

Linearly interpolates between two values.

Computed as `from + (to - from) * t`, so `t == 0` returns `from` and `t == 1` returns `to`. Values outside `[0, 1]` extrapolate.

<div class="formalpara">

<div class="title">

Parameters

</div>

|      |                           |
|------|---------------------------|
| from | The value at `t == 0`.    |
| to   | The value at `t == 1`.    |
| t    | The interpolation factor. |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The interpolated value.

</div>

<div class="formalpara">

<div class="title">

See also

</div>

f32_clamp()

</div>

### f32_radians()

f32_radians

math.h

math.h

f32_radians

`f32 f32_radians (f32 degrees)`

Converts degrees to radians.

<div class="formalpara">

<div class="title">

Parameters

</div>

|         |                       |
|---------|-----------------------|
| degrees | The angle in degrees. |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The angle in radians.

</div>

<div class="formalpara">

<div class="title">

See also

</div>

f32_degrees()

</div>

### mat4_identity()

mat4_identity

math.h

math.h

mat4_identity

`mat4 mat4_identity (void )`

Returns the identity 4x4 matrix.

<div class="formalpara">

<div class="title">

Returns

</div>

The identity matrix.

</div>

### mat4_inverse()

mat4_inverse

math.h

math.h

mat4_inverse

`mat4 mat4_inverse (mat4 in)`

Inverts a 4x4 matrix.

Uses the cofactor expansion of the full matrix, so it handles affine and projective matrices alike.

> [!NOTE]
> A singular matrix, including one whose determinant is smaller than `1e-6` in magnitude, is replaced by the identity rather than producing infinities.

<div class="formalpara">

<div class="title">

Parameters

</div>

|     |                       |
|-----|-----------------------|
| in  | The matrix to invert. |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The inverse, or the identity when `in` is singular.

</div>

### mat4_look_at()

mat4_look_at

math.h

math.h

mat4_look_at

`mat4 mat4_look_at (vec3 eye, vec3 target, vec3 up)`

Builds a right-handed view matrix.

The camera sits at `eye` and looks at `target`. `up` must not be parallel to the viewing direction, otherwise the basis degenerates.

<div class="formalpara">

<div class="title">

Parameters

</div>

|        |                                               |
|--------|-----------------------------------------------|
| eye    | The camera position.                          |
| target | The point the camera looks at.                |
| up     | The world up direction, commonly `(0, 1, 0)`. |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The view matrix.

</div>

### mat4_mul()

mat4_mul

math.h

math.h

mat4_mul

`mat4 mat4_mul (mat4 a, mat4 b)`

Multiplies two 4x4 matrices.

`mat4_mul(a, b)` returns `a * b`, so `b` is applied to a vector first and `a` second.

<div class="formalpara">

<div class="title">

Parameters

</div>

|     |                        |
|-----|------------------------|
| a   | The left hand matrix.  |
| b   | The right hand matrix. |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The product.

</div>

### mat4_mul_point()

mat4_mul_point

math.h

math.h

mat4_mul_point

`vec3 mat4_mul_point (mat4 m, vec3 point)`

Transforms a 3D point by a matrix.

Extends the point to `w == 1`, multiplies, and divides by the resulting `w` when it is not zero, so projection matrices work.

> [!NOTE]
> A result with `w == 0` is returned without the perspective divide.

<div class="formalpara">

<div class="title">

Parameters

</div>

|       |                         |
|-------|-------------------------|
| m     | The matrix.             |
| point | The point to transform. |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The transformed point.

</div>

<div class="formalpara">

<div class="title">

See also

</div>

mat4_mul_vec4()

</div>

### mat4_mul_vec4()

mat4_mul_vec4

math.h

math.h

mat4_mul_vec4

`vec4 mat4_mul_vec4 (mat4 m, vec4 v)`

Multiplies a matrix by a 4D vector.

Performs the full homogeneous product, including the `w` output.

<div class="formalpara">

<div class="title">

Parameters

</div>

|     |             |
|-----|-------------|
| m   | The matrix. |
| v   | The vector. |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

`m * v`.

</div>

<div class="formalpara">

<div class="title">

See also

</div>

mat4_mul_point()

</div>

### mat4_ortho()

mat4_ortho

math.h

math.h

mat4_ortho

`mat4 mat4_ortho (f32 left, f32 right, f32 bottom, f32 top, f32 near, f32 far)`

Builds an orthographic projection.

Produces OpenGL clip space, with `z == -near` mapping to `-1`.

<div class="formalpara">

<div class="title">

Parameters

</div>

|        |                                 |
|--------|---------------------------------|
| left   | The left edge of the box.       |
| right  | The right edge of the box.      |
| bottom | The bottom edge of the box.     |
| top    | The top edge of the box.        |
| near   | The distance to the near plane. |
| far    | The distance to the far plane.  |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The projection matrix.

</div>

### mat4_perspective()

mat4_perspective

math.h

math.h

mat4_perspective

`mat4 mat4_perspective (f32 fov_y, f32 aspect, f32 near, f32 far)`

Builds a right-handed perspective projection.

Produces OpenGL clip space, with the near plane at `z == -near` mapping to `-1` and the far plane mapping to `1`. A Vulkan renderer has to remap depth to `[0, 1]`.

<div class="formalpara">

<div class="title">

Parameters

</div>

|        |                                                     |
|--------|-----------------------------------------------------|
| fov_y  | The vertical field of view, in radians.             |
| aspect | The viewport width divided by its height.           |
| near   | The distance to the near plane, greater than zero.  |
| far    | The distance to the far plane, greater than `near`. |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The projection matrix.

</div>

### mat4_rotate()

mat4_rotate

math.h

math.h

mat4_rotate

`mat4 mat4_rotate (f32 radians, vec3 axis)`

Builds a rotation matrix around an axis.

The axis is normalized first; a zero axis returns the identity.

<div class="formalpara">

<div class="title">

Parameters

</div>

|         |                                                          |
|---------|----------------------------------------------------------|
| radians | The counter-clockwise angle around the axis, in radians. |
| axis    | The axis of rotation; a zero axis yields the identity.   |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The rotation matrix.

</div>

<div class="formalpara">

<div class="title">

See also

</div>

quat_axis_angle()

</div>

### mat4_scale()

mat4_scale

math.h

math.h

mat4_scale

`mat4 mat4_scale (vec3 scale)`

Builds a scale matrix.

<div class="formalpara">

<div class="title">

Parameters

</div>

|       |                             |
|-------|-----------------------------|
| scale | The factor along each axis. |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The scale matrix.

</div>

### mat4_translate()

mat4_translate

math.h

math.h

mat4_translate

`mat4 mat4_translate (vec3 offset)`

Builds a translation matrix.

<div class="formalpara">

<div class="title">

Parameters

</div>

|        |                                  |
|--------|----------------------------------|
| offset | The translation along each axis. |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The translation matrix.

</div>

### mat4_transpose()

mat4_transpose

math.h

math.h

mat4_transpose

`mat4 mat4_transpose (mat4 m)`

Builds a transposed copy of a matrix.

<div class="formalpara">

<div class="title">

Parameters

</div>

|     |                          |
|-----|--------------------------|
| m   | The matrix to transpose. |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The transpose.

</div>

### quat_axis_angle()

quat_axis_angle

math.h

math.h

quat_axis_angle

`quat quat_axis_angle (f32 radians, vec3 axis)`

Builds a quaternion from an axis and an angle.

The axis is normalized first; a zero axis returns the identity.

<div class="formalpara">

<div class="title">

Parameters

</div>

|         |                                                          |
|---------|----------------------------------------------------------|
| radians | The counter-clockwise angle around the axis, in radians. |
| axis    | The axis of rotation; a zero axis yields the identity.   |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The unit quaternion that performs the rotation.

</div>

<div class="formalpara">

<div class="title">

See also

</div>

quat_normalize(), quat_to_mat4()

</div>

### quat_identity()

quat_identity

math.h

math.h

quat_identity

`quat quat_identity (void )`

Returns the identity quaternion.

`(0, 0, 0, 1)`, the rotation by zero degrees.

<div class="formalpara">

<div class="title">

Returns

</div>

The identity quaternion.

</div>

### quat_mul()

quat_mul

math.h

math.h

quat_mul

`quat quat_mul (quat a, quat b)`

Multiplies two quaternions.

`quat_mul(a, b)` applies `b` first and then `a`, the same order as mat4_mul().

<div class="formalpara">

<div class="title">

Parameters

</div>

|     |                            |
|-----|----------------------------|
| a   | The left hand quaternion.  |
| b   | The right hand quaternion. |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The composed rotation.

</div>

### quat_normalize()

quat_normalize

math.h

math.h

quat_normalize

`quat quat_normalize (quat q)`

Normalizes a quaternion to unit length.

> [!NOTE]
> A zero quaternion is replaced by the identity.

<div class="formalpara">

<div class="title">

Parameters

</div>

|     |                              |
|-----|------------------------------|
| q   | The quaternion to normalize. |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The unit quaternion, or the identity when `q` has zero length.

</div>

### quat_rotate_vec3()

quat_rotate_vec3

math.h

math.h

quat_rotate_vec3

`vec3 quat_rotate_vec3 (quat q, vec3 v)`

Rotates a 3D vector by a unit quaternion.

Uses the cross product form of the rotation, which avoids building a matrix. The quaternion must already be normalized.

<div class="formalpara">

<div class="title">

Parameters

</div>

|     |                            |
|-----|----------------------------|
| q   | The rotation, unit length. |
| v   | The vector to rotate.      |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The rotated vector.

</div>

<div class="formalpara">

<div class="title">

See also

</div>

quat_axis_angle(), quat_normalize()

</div>

### quat_to_mat4()

quat_to_mat4

math.h

math.h

quat_to_mat4

`mat4 quat_to_mat4 (quat q)`

Converts a unit quaternion to a rotation matrix.

The quaternion must be normalized, otherwise the result scales and shears.

<div class="formalpara">

<div class="title">

Parameters

</div>

|     |                            |
|-----|----------------------------|
| q   | The rotation, unit length. |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The equivalent 4x4 rotation matrix.

</div>

<div class="formalpara">

<div class="title">

See also

</div>

quat_rotate_vec3(), mat4_rotate()

</div>

### vec2_add()

vec2_add

math.h

math.h

vec2_add

`vec2 vec2_add (vec2 a, vec2 b)`

Adds two 2D vectors.

<div class="formalpara">

<div class="title">

Parameters

</div>

|     |                    |
|-----|--------------------|
| a   | The first vector.  |
| b   | The second vector. |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The component-wise sum.

</div>

### vec2_dot()

vec2_dot

math.h

math.h

vec2_dot

`f32 vec2_dot (vec2 a, vec2 b)`

Computes the dot product of two 2D vectors.

<div class="formalpara">

<div class="title">

Parameters

</div>

|     |                    |
|-----|--------------------|
| a   | The first vector.  |
| b   | The second vector. |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The dot product.

</div>

### vec2_length()

vec2_length

math.h

math.h

vec2_length

`f32 vec2_length (vec2 v)`

Computes the length of a 2D vector.

Calls `sqrtf()`.

<div class="formalpara">

<div class="title">

Parameters

</div>

|     |             |
|-----|-------------|
| v   | The vector. |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The euclidean length, never negative.

</div>

<div class="formalpara">

<div class="title">

See also

</div>

vec2_normalize()

</div>

### vec2_normalize()

vec2_normalize

math.h

math.h

vec2_normalize

`vec2 vec2_normalize (vec2 v)`

Normalizes a 2D vector to unit length.

> [!NOTE]
> A zero vector is returned unchanged instead of dividing by zero.

<div class="formalpara">

<div class="title">

Parameters

</div>

|     |                          |
|-----|--------------------------|
| v   | The vector to normalize. |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The unit vector, or `v` when its length is zero.

</div>

<div class="formalpara">

<div class="title">

See also

</div>

vec2_length()

</div>

### vec2_scale()

vec2_scale

math.h

math.h

vec2_scale

`vec2 vec2_scale (vec2 v, f32 scalar)`

Scales a 2D vector.

<div class="formalpara">

<div class="title">

Parameters

</div>

|        |                      |
|--------|----------------------|
| v      | The vector to scale. |
| scalar | The scale factor.    |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The scaled vector.

</div>

### vec2_sub()

vec2_sub

math.h

math.h

vec2_sub

`vec2 vec2_sub (vec2 a, vec2 b)`

Subtracts one 2D vector from another.

<div class="formalpara">

<div class="title">

Parameters

</div>

|     |                              |
|-----|------------------------------|
| a   | The vector to subtract from. |
| b   | The vector to subtract.      |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The component-wise difference.

</div>

### vec3_add()

vec3_add

math.h

math.h

vec3_add

`vec3 vec3_add (vec3 a, vec3 b)`

Adds two 3D vectors.

<div class="formalpara">

<div class="title">

Parameters

</div>

|     |                    |
|-----|--------------------|
| a   | The first vector.  |
| b   | The second vector. |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The component-wise sum.

</div>

### vec3_cross()

vec3_cross

math.h

math.h

vec3_cross

`vec3 vec3_cross (vec3 a, vec3 b)`

Computes the cross product of two 3D vectors.

Follows the right-hand rule: for `a = (1, 0, 0)` and `b = (0, 1, 0)` the result is `(0, 0, 1)`.

<div class="formalpara">

<div class="title">

Parameters

</div>

|     |                    |
|-----|--------------------|
| a   | The first vector.  |
| b   | The second vector. |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The cross product.

</div>

### vec3_dot()

vec3_dot

math.h

math.h

vec3_dot

`f32 vec3_dot (vec3 a, vec3 b)`

Computes the dot product of two 3D vectors.

<div class="formalpara">

<div class="title">

Parameters

</div>

|     |                    |
|-----|--------------------|
| a   | The first vector.  |
| b   | The second vector. |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The dot product.

</div>

### vec3_length()

vec3_length

math.h

math.h

vec3_length

`f32 vec3_length (vec3 v)`

Computes the length of a 3D vector.

Calls `sqrtf()`.

<div class="formalpara">

<div class="title">

Parameters

</div>

|     |             |
|-----|-------------|
| v   | The vector. |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The euclidean length, never negative.

</div>

<div class="formalpara">

<div class="title">

See also

</div>

vec3_normalize()

</div>

### vec3_normalize()

vec3_normalize

math.h

math.h

vec3_normalize

`vec3 vec3_normalize (vec3 v)`

Normalizes a 3D vector to unit length.

> [!NOTE]
> A zero vector is returned unchanged instead of dividing by zero.

<div class="formalpara">

<div class="title">

Parameters

</div>

|     |                          |
|-----|--------------------------|
| v   | The vector to normalize. |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The unit vector, or `v` when its length is zero.

</div>

<div class="formalpara">

<div class="title">

See also

</div>

vec3_length()

</div>

### vec3_scale()

vec3_scale

math.h

math.h

vec3_scale

`vec3 vec3_scale (vec3 v, f32 scalar)`

Scales a 3D vector.

<div class="formalpara">

<div class="title">

Parameters

</div>

|        |                      |
|--------|----------------------|
| v      | The vector to scale. |
| scalar | The scale factor.    |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The scaled vector.

</div>

### vec3_sub()

vec3_sub

math.h

math.h

vec3_sub

`vec3 vec3_sub (vec3 a, vec3 b)`

Subtracts one 3D vector from another.

<div class="formalpara">

<div class="title">

Parameters

</div>

|     |                              |
|-----|------------------------------|
| a   | The vector to subtract from. |
| b   | The vector to subtract.      |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The component-wise difference.

</div>

### vec4_add()

vec4_add

math.h

math.h

vec4_add

`vec4 vec4_add (vec4 a, vec4 b)`

Adds two 4D vectors.

<div class="formalpara">

<div class="title">

Parameters

</div>

|     |                    |
|-----|--------------------|
| a   | The first vector.  |
| b   | The second vector. |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The component-wise sum.

</div>

### vec4_dot()

vec4_dot

math.h

math.h

vec4_dot

`f32 vec4_dot (vec4 a, vec4 b)`

Computes the dot product of two 4D vectors.

<div class="formalpara">

<div class="title">

Parameters

</div>

|     |                    |
|-----|--------------------|
| a   | The first vector.  |
| b   | The second vector. |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The dot product.

</div>

### vec4_length()

vec4_length

math.h

math.h

vec4_length

`f32 vec4_length (vec4 v)`

Computes the length of a 4D vector.

Calls `sqrtf()`.

<div class="formalpara">

<div class="title">

Parameters

</div>

|     |             |
|-----|-------------|
| v   | The vector. |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The euclidean length, never negative.

</div>

<div class="formalpara">

<div class="title">

See also

</div>

vec4_normalize()

</div>

### vec4_normalize()

vec4_normalize

math.h

math.h

vec4_normalize

`vec4 vec4_normalize (vec4 v)`

Normalizes a 4D vector to unit length.

> [!NOTE]
> A zero vector is returned unchanged instead of dividing by zero.

<div class="formalpara">

<div class="title">

Parameters

</div>

|     |                          |
|-----|--------------------------|
| v   | The vector to normalize. |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The unit vector, or `v` when its length is zero.

</div>

<div class="formalpara">

<div class="title">

See also

</div>

vec4_length()

</div>

### vec4_scale()

vec4_scale

math.h

math.h

vec4_scale

`vec4 vec4_scale (vec4 v, f32 scalar)`

Scales a 4D vector.

<div class="formalpara">

<div class="title">

Parameters

</div>

|        |                      |
|--------|----------------------|
| v      | The vector to scale. |
| scalar | The scale factor.    |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The scaled vector.

</div>

### vec4_sub()

vec4_sub

math.h

math.h

vec4_sub

`vec4 vec4_sub (vec4 a, vec4 b)`

Subtracts one 4D vector from another.

<div class="formalpara">

<div class="title">

Parameters

</div>

|     |                              |
|-----|------------------------------|
| a   | The vector to subtract from. |
| b   | The vector to subtract.      |

</div>

<div class="formalpara">

<div class="title">

Returns

</div>

The component-wise difference.

</div>
