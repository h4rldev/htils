# include/htils/math.h File Reference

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

`#define htils_max( a, b)`

**Value:**

    ((a > b) ? a : b)

Returns the larger of two values.

Evaluates its arguments more than once, so avoid arguments with side effects.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| a   | The first value.  |
| b   | The second value. |

**Returns**

The larger value.

**See also**

htils_min

### htils_min

`#define htils_min( a, b)`

**Value:**

    ((a < b) ? a : b)

Returns the smaller of two values.

Evaluates its arguments more than once, so avoid arguments with side effects.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| a   | The first value.  |
| b   | The second value. |

**Returns**

The smaller value.

**See also**

htils_max

## Function Documentation

### f32_clamp()

`f32 f32_clamp (f32 value, f32 low, f32 high)`

Clamps a value into an inclusive range.

The bounds are not compared against each other, so `low` must not exceed `high`.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| value | The value to clamp. |
| low   | The lower bound.    |
| high  | The upper bound.    |

**Returns**

`low` when `value` is below it, `high` when above it, the value otherwise.

### f32_degrees()

`f32 f32_degrees (f32 radians)`

Converts radians to degrees.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| radians | The angle in radians. |

**Returns**

The angle in degrees.

**See also**

f32_radians()

### f32_lerp()

`f32 f32_lerp (f32 from, f32 to, f32 t)`

Linearly interpolates between two values.

Computed as `from + (to - from) * t`, so `t == 0` returns `from` and `t == 1` returns `to`. Values outside `[0, 1]` extrapolate.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| from | The value at `t == 0`.    |
| to   | The value at `t == 1`.    |
| t    | The interpolation factor. |

**Returns**

The interpolated value.

**See also**

f32_clamp()

### f32_radians()

`f32 f32_radians (f32 degrees)`

Converts degrees to radians.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| degrees | The angle in degrees. |

**Returns**

The angle in radians.

**See also**

f32_degrees()

### mat4_identity()

`mat4 mat4_identity (void )`

Returns the identity 4x4 matrix.

**Returns**

The identity matrix.

### mat4_inverse()

`mat4 mat4_inverse (mat4 in)`

Inverts a 4x4 matrix.

Uses the cofactor expansion of the full matrix, so it handles affine and projective matrices alike.

> [!NOTE]
> A singular matrix, including one whose determinant is smaller than `1e-6` in magnitude, is replaced by the identity rather than producing infinities.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| in  | The matrix to invert. |

**Returns**

The inverse, or the identity when `in` is singular.

### mat4_look_at()

`mat4 mat4_look_at (vec3 eye, vec3 target, vec3 up)`

Builds a right-handed view matrix.

The camera sits at `eye` and looks at `target`. `up` must not be parallel to the viewing direction, otherwise the basis degenerates.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| eye    | The camera position.                          |
| target | The point the camera looks at.                |
| up     | The world up direction, commonly `(0, 1, 0)`. |

**Returns**

The view matrix.

### mat4_mul()

`mat4 mat4_mul (mat4 a, mat4 b)`

Multiplies two 4x4 matrices.

`mat4_mul(a, b)` returns `a * b`, so `b` is applied to a vector first and `a` second.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| a   | The left hand matrix.  |
| b   | The right hand matrix. |

**Returns**

The product.

### mat4_mul_point()

`vec3 mat4_mul_point (mat4 m, vec3 point)`

Transforms a 3D point by a matrix.

Extends the point to `w == 1`, multiplies, and divides by the resulting `w` when it is not zero, so projection matrices work.

> [!NOTE]
> A result with `w == 0` is returned without the perspective divide.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| m     | The matrix.             |
| point | The point to transform. |

**Returns**

The transformed point.

**See also**

mat4_mul_vec4()

### mat4_mul_vec4()

`vec4 mat4_mul_vec4 (mat4 m, vec4 v)`

Multiplies a matrix by a 4D vector.

Performs the full homogeneous product, including the `w` output.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| m   | The matrix. |
| v   | The vector. |

**Returns**

`m * v`.

**See also**

mat4_mul_point()

### mat4_ortho()

`mat4 mat4_ortho (f32 left, f32 right, f32 bottom, f32 top, f32 near, f32 far)`

Builds an orthographic projection.

Produces OpenGL clip space, with `z == -near` mapping to `-1`.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| left   | The left edge of the box.       |
| right  | The right edge of the box.      |
| bottom | The bottom edge of the box.     |
| top    | The top edge of the box.        |
| near   | The distance to the near plane. |
| far    | The distance to the far plane.  |

**Returns**

The projection matrix.

### mat4_perspective()

`mat4 mat4_perspective (f32 fov_y, f32 aspect, f32 near, f32 far)`

Builds a right-handed perspective projection.

Produces OpenGL clip space, with the near plane at `z == -near` mapping to `-1` and the far plane mapping to `1`. A Vulkan renderer has to remap depth to `[0, 1]`.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| fov_y  | The vertical field of view, in radians.             |
| aspect | The viewport width divided by its height.           |
| near   | The distance to the near plane, greater than zero.  |
| far    | The distance to the far plane, greater than `near`. |

**Returns**

The projection matrix.

### mat4_rotate()

`mat4 mat4_rotate (f32 radians, vec3 axis)`

Builds a rotation matrix around an axis.

The axis is normalized first; a zero axis returns the identity.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| radians | The counter-clockwise angle around the axis, in radians. |
| axis    | The axis of rotation; a zero axis yields the identity.   |

**Returns**

The rotation matrix.

**See also**

quat_axis_angle()

### mat4_scale()

`mat4 mat4_scale (vec3 scale)`

Builds a scale matrix.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| scale | The factor along each axis. |

**Returns**

The scale matrix.

### mat4_translate()

`mat4 mat4_translate (vec3 offset)`

Builds a translation matrix.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| offset | The translation along each axis. |

**Returns**

The translation matrix.

### mat4_transpose()

`mat4 mat4_transpose (mat4 m)`

Builds a transposed copy of a matrix.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| m   | The matrix to transpose. |

**Returns**

The transpose.

### quat_axis_angle()

`quat quat_axis_angle (f32 radians, vec3 axis)`

Builds a quaternion from an axis and an angle.

The axis is normalized first; a zero axis returns the identity.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| radians | The counter-clockwise angle around the axis, in radians. |
| axis    | The axis of rotation; a zero axis yields the identity.   |

**Returns**

The unit quaternion that performs the rotation.

**See also**

quat_normalize(), quat_to_mat4()

### quat_identity()

`quat quat_identity (void )`

Returns the identity quaternion.

`(0, 0, 0, 1)`, the rotation by zero degrees.

**Returns**

The identity quaternion.

### quat_mul()

`quat quat_mul (quat a, quat b)`

Multiplies two quaternions.

`quat_mul(a, b)` applies `b` first and then `a`, the same order as mat4_mul().

**Parameters**

| Parameter | Description |
|-----------|-------------|
| a   | The left hand quaternion.  |
| b   | The right hand quaternion. |

**Returns**

The composed rotation.

### quat_normalize()

`quat quat_normalize (quat q)`

Normalizes a quaternion to unit length.

> [!NOTE]
> A zero quaternion is replaced by the identity.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| q   | The quaternion to normalize. |

**Returns**

The unit quaternion, or the identity when `q` has zero length.

### quat_rotate_vec3()

`vec3 quat_rotate_vec3 (quat q, vec3 v)`

Rotates a 3D vector by a unit quaternion.

Uses the cross product form of the rotation, which avoids building a matrix. The quaternion must already be normalized.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| q   | The rotation, unit length. |
| v   | The vector to rotate.      |

**Returns**

The rotated vector.

**See also**

quat_axis_angle(), quat_normalize()

### quat_to_mat4()

`mat4 quat_to_mat4 (quat q)`

Converts a unit quaternion to a rotation matrix.

The quaternion must be normalized, otherwise the result scales and shears.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| q   | The rotation, unit length. |

**Returns**

The equivalent 4x4 rotation matrix.

**See also**

quat_rotate_vec3(), mat4_rotate()

### vec2_add()

`vec2 vec2_add (vec2 a, vec2 b)`

Adds two 2D vectors.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| a   | The first vector.  |
| b   | The second vector. |

**Returns**

The component-wise sum.

### vec2_dot()

`f32 vec2_dot (vec2 a, vec2 b)`

Computes the dot product of two 2D vectors.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| a   | The first vector.  |
| b   | The second vector. |

**Returns**

The dot product.

### vec2_length()

`f32 vec2_length (vec2 v)`

Computes the length of a 2D vector.

Calls `sqrtf()`.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| v   | The vector. |

**Returns**

The euclidean length, never negative.

**See also**

vec2_normalize()

### vec2_normalize()

`vec2 vec2_normalize (vec2 v)`

Normalizes a 2D vector to unit length.

> [!NOTE]
> A zero vector is returned unchanged instead of dividing by zero.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| v   | The vector to normalize. |

**Returns**

The unit vector, or `v` when its length is zero.

**See also**

vec2_length()

### vec2_scale()

`vec2 vec2_scale (vec2 v, f32 scalar)`

Scales a 2D vector.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| v      | The vector to scale. |
| scalar | The scale factor.    |

**Returns**

The scaled vector.

### vec2_sub()

`vec2 vec2_sub (vec2 a, vec2 b)`

Subtracts one 2D vector from another.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| a   | The vector to subtract from. |
| b   | The vector to subtract.      |

**Returns**

The component-wise difference.

### vec3_add()

`vec3 vec3_add (vec3 a, vec3 b)`

Adds two 3D vectors.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| a   | The first vector.  |
| b   | The second vector. |

**Returns**

The component-wise sum.

### vec3_cross()

`vec3 vec3_cross (vec3 a, vec3 b)`

Computes the cross product of two 3D vectors.

Follows the right-hand rule: for `a = (1, 0, 0)` and `b = (0, 1, 0)` the result is `(0, 0, 1)`.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| a   | The first vector.  |
| b   | The second vector. |

**Returns**

The cross product.

### vec3_dot()

`f32 vec3_dot (vec3 a, vec3 b)`

Computes the dot product of two 3D vectors.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| a   | The first vector.  |
| b   | The second vector. |

**Returns**

The dot product.

### vec3_length()

`f32 vec3_length (vec3 v)`

Computes the length of a 3D vector.

Calls `sqrtf()`.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| v   | The vector. |

**Returns**

The euclidean length, never negative.

**See also**

vec3_normalize()

### vec3_normalize()

`vec3 vec3_normalize (vec3 v)`

Normalizes a 3D vector to unit length.

> [!NOTE]
> A zero vector is returned unchanged instead of dividing by zero.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| v   | The vector to normalize. |

**Returns**

The unit vector, or `v` when its length is zero.

**See also**

vec3_length()

### vec3_scale()

`vec3 vec3_scale (vec3 v, f32 scalar)`

Scales a 3D vector.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| v      | The vector to scale. |
| scalar | The scale factor.    |

**Returns**

The scaled vector.

### vec3_sub()

`vec3 vec3_sub (vec3 a, vec3 b)`

Subtracts one 3D vector from another.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| a   | The vector to subtract from. |
| b   | The vector to subtract.      |

**Returns**

The component-wise difference.

### vec4_add()

`vec4 vec4_add (vec4 a, vec4 b)`

Adds two 4D vectors.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| a   | The first vector.  |
| b   | The second vector. |

**Returns**

The component-wise sum.

### vec4_dot()

`f32 vec4_dot (vec4 a, vec4 b)`

Computes the dot product of two 4D vectors.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| a   | The first vector.  |
| b   | The second vector. |

**Returns**

The dot product.

### vec4_length()

`f32 vec4_length (vec4 v)`

Computes the length of a 4D vector.

Calls `sqrtf()`.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| v   | The vector. |

**Returns**

The euclidean length, never negative.

**See also**

vec4_normalize()

### vec4_normalize()

`vec4 vec4_normalize (vec4 v)`

Normalizes a 4D vector to unit length.

> [!NOTE]
> A zero vector is returned unchanged instead of dividing by zero.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| v   | The vector to normalize. |

**Returns**

The unit vector, or `v` when its length is zero.

**See also**

vec4_length()

### vec4_scale()

`vec4 vec4_scale (vec4 v, f32 scalar)`

Scales a 4D vector.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| v      | The vector to scale. |
| scalar | The scale factor.    |

**Returns**

The scaled vector.

### vec4_sub()

`vec4 vec4_sub (vec4 a, vec4 b)`

Subtracts one 4D vector from another.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| a   | The vector to subtract from. |
| b   | The vector to subtract.      |

**Returns**

The component-wise difference.

