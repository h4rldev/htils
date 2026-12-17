#ifndef HTILS_MATH_H
#define HTILS_MATH_H

/**
 * @file math.h
 * @brief Single-precision vectors, quaternions, and 4x4 matrices.
 */

/***********************************/

#include <htils/basictypes.h>

/***********************************/

/**
 * @brief A two component vector of `f32`.
 *
 * @details Used for 2D positions, sizes, and directions. Passed by value: the
 * type is two floats and copying it is cheaper than passing a pointer.
 *
 * @see \ref vec3, \ref vec4
 */
typedef struct {
  f32 x; /**< The x component. */
  f32 y; /**< The y component. */
} vec2;

//
//
//

/**
 * @brief A three component vector of `f32`.
 *
 * @details Used for 3D positions and directions.
 *
 * @see \ref vec2, \ref vec4
 */
typedef struct {
  f32 x; /**< The x component. */
  f32 y; /**< The y component. */
  f32 z; /**< The z component. */
} vec3;

//
//
//

/**
 * @brief A four component vector of `f32`.
 *
 * @details Used for homogeneous coordinates, colors, and quaternion storage.
 *
 * @see \ref vec2, \ref vec3
 */
typedef struct {
  f32 x; /**< The x component. */
  f32 y; /**< The y component. */
  f32 z; /**< The z component. */
  f32 w; /**< The w component. */
} vec4;

//
//
//

/**
 * @brief A rotation quaternion of `f32`.
 *
 * @details Stored as `(x, y, z, w)`, where `w` is the scalar part. Unit length
 * rotations only; \ref quat_normalize() restores that after repeated products.
 *
 * @see \ref quat_axis_angle(), \ref quat_to_mat4()
 */
typedef struct {
  f32 x; /**< The x component of the vector part. */
  f32 y; /**< The y component of the vector part. */
  f32 z; /**< The z component of the vector part. */
  f32 w; /**< The scalar part. */
} quat;

//
//
//

/**
 * @brief A 4x4 matrix of `f32` in column-major order.
 *
 * @details Element `(row, column)` lives at `m[column * 4 + row]`, the layout
 * OpenGL and Vulkan expect when a matrix is uploaded as sixteen floats. The
 * constructors and \ref mat4_mul() follow that order, so `mat4_mul(a, b)`
 * applies `b` first and then `a`.
 *
 * @see \ref mat4_identity(), \ref mat4_mul()
 */
typedef struct {
  f32 m[16]; /**< The sixteen elements, column by column. */
} mat4;

//
//
//

/**
 * @brief Returns the smaller of two values.
 *
 * @details Evaluates its arguments more than once, so avoid arguments with
 * side effects.
 *
 * @param a The first value.
 * @param b The second value.
 * @return The smaller value.
 * @see \ref htils_max
 */
#define htils_min(a, b) ((a < b) ? a : b)

//
//
//

/**
 * @brief Returns the larger of two values.
 *
 * @details Evaluates its arguments more than once, so avoid arguments with
 * side effects.
 *
 * @param a The first value.
 * @param b The second value.
 * @return The larger value.
 * @see \ref htils_min
 */
#define htils_max(a, b) ((a > b) ? a : b)

//
//
//

/**
 * @brief Clamps a value into an inclusive range.
 *
 * @details The bounds are not compared against each other, so `low` must not
 * exceed `high`.
 *
 * @param value The value to clamp.
 * @param low The lower bound.
 * @param high The upper bound.
 * @return `low` when `value` is below it, `high` when above it, the value
 * otherwise.
 */
f32 f32_clamp(f32 value, f32 low, f32 high);

//
//
//

/**
 * @brief Linearly interpolates between two values.
 *
 * @details Computed as `from + (to - from) * t`, so `t == 0` returns `from` and
 * `t == 1` returns `to`. Values outside `[0, 1]` extrapolate.
 *
 * @param from The value at `t == 0`.
 * @param to The value at `t == 1`.
 * @param t The interpolation factor.
 * @return The interpolated value.
 * @see \ref f32_clamp()
 */
f32 f32_lerp(f32 from, f32 to, f32 t);

//
//
//

/**
 * @brief Converts degrees to radians.
 *
 * @param degrees The angle in degrees.
 * @return The angle in radians.
 * @see \ref f32_degrees()
 */
f32 f32_radians(f32 degrees);

//
//
//

/**
 * @brief Converts radians to degrees.
 *
 * @param radians The angle in radians.
 * @return The angle in degrees.
 * @see \ref f32_radians()
 */
f32 f32_degrees(f32 radians);

//
//
//

/**
 * @brief Adds two 2D vectors.
 *
 * @param a The first vector.
 * @param b The second vector.
 * @return The component-wise sum.
 */
vec2 vec2_add(vec2 a, vec2 b);

//
//
//

/**
 * @brief Subtracts one 2D vector from another.
 *
 * @param a The vector to subtract from.
 * @param b The vector to subtract.
 * @return The component-wise difference.
 */
vec2 vec2_sub(vec2 a, vec2 b);

//
//
//

/**
 * @brief Scales a 2D vector.
 *
 * @param v The vector to scale.
 * @param scalar The scale factor.
 * @return The scaled vector.
 */
vec2 vec2_scale(vec2 v, f32 scalar);

//
//
//

/**
 * @brief Computes the dot product of two 2D vectors.
 *
 * @param a The first vector.
 * @param b The second vector.
 * @return The dot product.
 */
f32 vec2_dot(vec2 a, vec2 b);

//
//
//

/**
 * @brief Computes the length of a 2D vector.
 *
 * @details Calls `sqrtf()`.
 *
 * @param v The vector.
 * @return The euclidean length, never negative.
 * @see \ref vec2_normalize()
 */
f32 vec2_length(vec2 v);

//
//
//

/**
 * @brief Normalizes a 2D vector to unit length.
 *
 * @note A zero vector is returned unchanged instead of dividing by zero.
 *
 * @param v The vector to normalize.
 * @return The unit vector, or `v` when its length is zero.
 * @see \ref vec2_length()
 */
vec2 vec2_normalize(vec2 v);

//
//
//

/**
 * @brief Adds two 3D vectors.
 *
 * @param a The first vector.
 * @param b The second vector.
 * @return The component-wise sum.
 */
vec3 vec3_add(vec3 a, vec3 b);

//
//
//

/**
 * @brief Subtracts one 3D vector from another.
 *
 * @param a The vector to subtract from.
 * @param b The vector to subtract.
 * @return The component-wise difference.
 */
vec3 vec3_sub(vec3 a, vec3 b);

//
//
//

/**
 * @brief Scales a 3D vector.
 *
 * @param v The vector to scale.
 * @param scalar The scale factor.
 * @return The scaled vector.
 */
vec3 vec3_scale(vec3 v, f32 scalar);

//
//
//

/**
 * @brief Computes the dot product of two 3D vectors.
 *
 * @param a The first vector.
 * @param b The second vector.
 * @return The dot product.
 */
f32 vec3_dot(vec3 a, vec3 b);

//
//
//

/**
 * @brief Computes the cross product of two 3D vectors.
 *
 * @details Follows the right-hand rule: for `a = (1, 0, 0)` and
 * `b = (0, 1, 0)` the result is `(0, 0, 1)`.
 *
 * @param a The first vector.
 * @param b The second vector.
 * @return The cross product.
 */
vec3 vec3_cross(vec3 a, vec3 b);

//
//
//

/**
 * @brief Computes the length of a 3D vector.
 *
 * @details Calls `sqrtf()`.
 *
 * @param v The vector.
 * @return The euclidean length, never negative.
 * @see \ref vec3_normalize()
 */
f32 vec3_length(vec3 v);

//
//
//

/**
 * @brief Normalizes a 3D vector to unit length.
 *
 * @note A zero vector is returned unchanged instead of dividing by zero.
 *
 * @param v The vector to normalize.
 * @return The unit vector, or `v` when its length is zero.
 * @see \ref vec3_length()
 */
vec3 vec3_normalize(vec3 v);

//
//
//

/**
 * @brief Adds two 4D vectors.
 *
 * @param a The first vector.
 * @param b The second vector.
 * @return The component-wise sum.
 */
vec4 vec4_add(vec4 a, vec4 b);

//
//
//

/**
 * @brief Subtracts one 4D vector from another.
 *
 * @param a The vector to subtract from.
 * @param b The vector to subtract.
 * @return The component-wise difference.
 */
vec4 vec4_sub(vec4 a, vec4 b);

//
//
//

/**
 * @brief Scales a 4D vector.
 *
 * @param v The vector to scale.
 * @param scalar The scale factor.
 * @return The scaled vector.
 */
vec4 vec4_scale(vec4 v, f32 scalar);

//
//
//

/**
 * @brief Computes the dot product of two 4D vectors.
 *
 * @param a The first vector.
 * @param b The second vector.
 * @return The dot product.
 */
f32 vec4_dot(vec4 a, vec4 b);

//
//
//

/**
 * @brief Computes the length of a 4D vector.
 *
 * @details Calls `sqrtf()`.
 *
 * @param v The vector.
 * @return The euclidean length, never negative.
 * @see \ref vec4_normalize()
 */
f32 vec4_length(vec4 v);

//
//
//

/**
 * @brief Normalizes a 4D vector to unit length.
 *
 * @note A zero vector is returned unchanged instead of dividing by zero.
 *
 * @param v The vector to normalize.
 * @return The unit vector, or `v` when its length is zero.
 * @see \ref vec4_length()
 */
vec4 vec4_normalize(vec4 v);

//
//
//

/**
 * @brief Returns the identity quaternion.
 *
 * @details `(0, 0, 0, 1)`, the rotation by zero degrees.
 *
 * @return The identity quaternion.
 */
quat quat_identity(void);

//
//
//

/**
 * @brief Builds a quaternion from an axis and an angle.
 *
 * @details The axis is normalized first; a zero axis returns the identity.
 *
 * @param radians The counter-clockwise angle around the axis, in radians.
 * @param axis The axis of rotation; a zero axis yields the identity.
 * @return The unit quaternion that performs the rotation.
 * @see \ref quat_normalize(), \ref quat_to_mat4()
 */
quat quat_axis_angle(f32 radians, vec3 axis);

//
//
//

/**
 * @brief Multiplies two quaternions.
 *
 * @details `quat_mul(a, b)` applies `b` first and then `a`, the same order as
 * \ref mat4_mul().
 *
 * @param a The left hand quaternion.
 * @param b The right hand quaternion.
 * @return The composed rotation.
 */
quat quat_mul(quat a, quat b);

//
//
//

/**
 * @brief Normalizes a quaternion to unit length.
 *
 * @note A zero quaternion is replaced by the identity.
 *
 * @param q The quaternion to normalize.
 * @return The unit quaternion, or the identity when `q` has zero length.
 */
quat quat_normalize(quat q);

//
//
//

/**
 * @brief Rotates a 3D vector by a unit quaternion.
 *
 * @details Uses the cross product form of the rotation, which avoids building
 * a matrix. The quaternion must already be normalized.
 *
 * @param q The rotation, unit length.
 * @param v The vector to rotate.
 * @return The rotated vector.
 * @see \ref quat_axis_angle(), \ref quat_normalize()
 */
vec3 quat_rotate_vec3(quat q, vec3 v);

//
//
//

/**
 * @brief Converts a unit quaternion to a rotation matrix.
 *
 * @details The quaternion must be normalized, otherwise the result scales and
 * shears.
 *
 * @param q The rotation, unit length.
 * @return The equivalent 4x4 rotation matrix.
 * @see \ref quat_rotate_vec3(), \ref mat4_rotate()
 */
mat4 quat_to_mat4(quat q);

//
//
//

/**
 * @brief Returns the identity 4x4 matrix.
 *
 * @return The identity matrix.
 */
mat4 mat4_identity(void);

//
//
//

/**
 * @brief Multiplies two 4x4 matrices.
 *
 * @details `mat4_mul(a, b)` returns `a * b`, so `b` is applied to a vector
 * first and `a` second.
 *
 * @param a The left hand matrix.
 * @param b The right hand matrix.
 * @return The product.
 */
mat4 mat4_mul(mat4 a, mat4 b);

//
//
//

/**
 * @brief Builds a translation matrix.
 *
 * @param offset The translation along each axis.
 * @return The translation matrix.
 */
mat4 mat4_translate(vec3 offset);

//
//
//

/**
 * @brief Builds a scale matrix.
 *
 * @param scale The factor along each axis.
 * @return The scale matrix.
 */
mat4 mat4_scale(vec3 scale);

//
//
//

/**
 * @brief Builds a rotation matrix around an axis.
 *
 * @details The axis is normalized first; a zero axis returns the identity.
 *
 * @param radians The counter-clockwise angle around the axis, in radians.
 * @param axis The axis of rotation; a zero axis yields the identity.
 * @return The rotation matrix.
 * @see \ref quat_axis_angle()
 */
mat4 mat4_rotate(f32 radians, vec3 axis);

//
//
//

/**
 * @brief Builds a transposed copy of a matrix.
 *
 * @param m The matrix to transpose.
 * @return The transpose.
 */
mat4 mat4_transpose(mat4 m);

//
//
//

/**
 * @brief Inverts a 4x4 matrix.
 *
 * @details Uses the cofactor expansion of the full matrix, so it handles
 * affine and projective matrices alike.
 *
 * @note A singular matrix, including one whose determinant is smaller than
 * `1e-6` in magnitude, is replaced by the identity rather than producing
 * infinities.
 *
 * @param in The matrix to invert.
 * @return The inverse, or the identity when `in` is singular.
 */
mat4 mat4_inverse(mat4 in);

//
//
//

/**
 * @brief Builds a right-handed perspective projection.
 *
 * @details Produces OpenGL clip space, with the near plane at `z == -near`
 * mapping to `-1` and the far plane mapping to `1`. A Vulkan renderer has to
 * remap depth to `[0, 1]`.
 *
 * @param fov_y The vertical field of view, in radians.
 * @param aspect The viewport width divided by its height.
 * @param near The distance to the near plane, greater than zero.
 * @param far The distance to the far plane, greater than `near`.
 * @return The projection matrix.
 */
mat4 mat4_perspective(f32 fov_y, f32 aspect, f32 near, f32 far);

//
//
//

/**
 * @brief Builds an orthographic projection.
 *
 * @details Produces OpenGL clip space, with `z == -near` mapping to `-1`.
 *
 * @param left The left edge of the box.
 * @param right The right edge of the box.
 * @param bottom The bottom edge of the box.
 * @param top The top edge of the box.
 * @param near The distance to the near plane.
 * @param far The distance to the far plane.
 * @return The projection matrix.
 */
mat4 mat4_ortho(f32 left, f32 right, f32 bottom, f32 top, f32 near, f32 far);

//
//
//

/**
 * @brief Builds a right-handed view matrix.
 *
 * @details The camera sits at `eye` and looks at `target`. `up` must not be
 * parallel to the viewing direction, otherwise the basis degenerates.
 *
 * @param eye The camera position.
 * @param target The point the camera looks at.
 * @param up The world up direction, commonly `(0, 1, 0)`.
 * @return The view matrix.
 */
mat4 mat4_look_at(vec3 eye, vec3 target, vec3 up);

//
//
//

/**
 * @brief Multiplies a matrix by a 4D vector.
 *
 * @details Performs the full homogeneous product, including the `w` output.
 *
 * @param m The matrix.
 * @param v The vector.
 * @return `m * v`.
 * @see \ref mat4_mul_point()
 */
vec4 mat4_mul_vec4(mat4 m, vec4 v);

//
//
//

/**
 * @brief Transforms a 3D point by a matrix.
 *
 * @details Extends the point to `w == 1`, multiplies, and divides by the
 * resulting `w` when it is not zero, so projection matrices work.
 *
 * @note A result with `w == 0` is returned without the perspective divide.
 *
 * @param m The matrix.
 * @param point The point to transform.
 * @return The transformed point.
 * @see \ref mat4_mul_vec4()
 */
vec3 mat4_mul_point(mat4 m, vec3 point);

#endif // !HTILS_MATH_H
