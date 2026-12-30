/***********************************/

#include <math.h>

#include <htils/basictypes.h>
#include <htils/math.h>

/***********************************/

f32 f32_clamp(f32 value, f32 low, f32 high) {
  if (value < low)
    return low;
  if (value > high)
    return high;
  return value;
}

f32 f32_lerp(f32 from, f32 to, f32 t) { return from + (to - from) * t; }

f32 f32_radians(f32 degrees) { return degrees * 0.017453292519943295f; }

f32 f32_degrees(f32 radians) { return radians * 57.29577951308232f; }

vec2 vec2_add(vec2 a, vec2 b) { return (vec2){a.x + b.x, a.y + b.y}; }

vec2 vec2_sub(vec2 a, vec2 b) { return (vec2){a.x - b.x, a.y - b.y}; }

vec2 vec2_scale(vec2 v, f32 scalar) {
  return (vec2){v.x * scalar, v.y * scalar};
}

f32 vec2_dot(vec2 a, vec2 b) { return a.x * b.x + a.y * b.y; }

f32 vec2_length(vec2 v) { return sqrtf(vec2_dot(v, v)); }

vec2 vec2_normalize(vec2 v) {
  f32 len = vec2_length(v);
  if (len == 0.0f)
    return v;
  return vec2_scale(v, 1.0f / len);
}

vec3 vec3_add(vec3 a, vec3 b) {
  return (vec3){a.x + b.x, a.y + b.y, a.z + b.z};
}

vec3 vec3_sub(vec3 a, vec3 b) {
  return (vec3){a.x - b.x, a.y - b.y, a.z - b.z};
}

vec3 vec3_scale(vec3 v, f32 scalar) {
  return (vec3){v.x * scalar, v.y * scalar, v.z * scalar};
}

f32 vec3_dot(vec3 a, vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

vec3 vec3_cross(vec3 a, vec3 b) {
  return (vec3){a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z,
                a.x * b.y - a.y * b.x};
}

f32 vec3_length(vec3 v) { return sqrtf(vec3_dot(v, v)); }

vec3 vec3_normalize(vec3 v) {
  f32 len = vec3_length(v);
  if (len == 0.0f)
    return v;
  return vec3_scale(v, 1.0f / len);
}

vec4 vec4_add(vec4 a, vec4 b) {
  return (vec4){a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w};
}

vec4 vec4_sub(vec4 a, vec4 b) {
  return (vec4){a.x - b.x, a.y - b.y, a.z - b.z, a.w - b.w};
}

vec4 vec4_scale(vec4 v, f32 scalar) {
  return (vec4){v.x * scalar, v.y * scalar, v.z * scalar, v.w * scalar};
}

f32 vec4_dot(vec4 a, vec4 b) {
  return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
}

f32 vec4_length(vec4 v) { return sqrtf(vec4_dot(v, v)); }

vec4 vec4_normalize(vec4 v) {
  f32 len = vec4_length(v);
  if (len == 0.0f)
    return v;
  return vec4_scale(v, 1.0f / len);
}

quat quat_identity(void) { return (quat){0.0f, 0.0f, 0.0f, 1.0f}; }

quat quat_axis_angle(f32 radians, vec3 axis) {
  vec3 unit = vec3_normalize(axis);
  if (unit.x == 0.0f && unit.y == 0.0f && unit.z == 0.0f)
    return quat_identity();

  f32 half = radians * 0.5f;
  f32 s = sinf(half);
  return (quat){unit.x * s, unit.y * s, unit.z * s, cosf(half)};
}

quat quat_mul(quat a, quat b) {
  return (quat){a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y,
                a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
                a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w,
                a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}

quat quat_normalize(quat q) {
  f32 len = sqrtf(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
  if (len == 0.0f)
    return quat_identity();

  f32 inv = 1.0f / len;
  return (quat){q.x * inv, q.y * inv, q.z * inv, q.w * inv};
}

vec3 quat_rotate_vec3(quat q, vec3 v) {
  vec3 axis = {q.x, q.y, q.z};
  vec3 t = vec3_scale(vec3_cross(axis, v), 2.0f);
  return vec3_add(vec3_add(v, vec3_scale(t, q.w)), vec3_cross(axis, t));
}

mat4 quat_to_mat4(quat q) {
  f32 xx = q.x * q.x;
  f32 yy = q.y * q.y;
  f32 zz = q.z * q.z;
  f32 xy = q.x * q.y;
  f32 xz = q.x * q.z;
  f32 yz = q.y * q.z;
  f32 xw = q.x * q.w;
  f32 yw = q.y * q.w;
  f32 zw = q.z * q.w;

  mat4 out = {0};
  out.m[0] = 1.0f - 2.0f * (yy + zz);
  out.m[1] = 2.0f * (xy + zw);
  out.m[2] = 2.0f * (xz - yw);
  out.m[4] = 2.0f * (xy - zw);
  out.m[5] = 1.0f - 2.0f * (xx + zz);
  out.m[6] = 2.0f * (yz + xw);
  out.m[8] = 2.0f * (xz + yw);
  out.m[9] = 2.0f * (yz - xw);
  out.m[10] = 1.0f - 2.0f * (xx + yy);
  out.m[15] = 1.0f;
  return out;
}

mat4 mat4_identity(void) {
  mat4 out = {0};
  out.m[0] = 1.0f;
  out.m[5] = 1.0f;
  out.m[10] = 1.0f;
  out.m[15] = 1.0f;
  return out;
}

mat4 mat4_mul(mat4 a, mat4 b) {
  mat4 out;

  out.m[0] =
      a.m[0] * b.m[0] + a.m[4] * b.m[1] + a.m[8] * b.m[2] + a.m[12] * b.m[3];
  out.m[1] =
      a.m[1] * b.m[0] + a.m[5] * b.m[1] + a.m[9] * b.m[2] + a.m[13] * b.m[3];
  out.m[2] =
      a.m[2] * b.m[0] + a.m[6] * b.m[1] + a.m[10] * b.m[2] + a.m[14] * b.m[3];
  out.m[3] =
      a.m[3] * b.m[0] + a.m[7] * b.m[1] + a.m[11] * b.m[2] + a.m[15] * b.m[3];
  out.m[4] =
      a.m[0] * b.m[4] + a.m[4] * b.m[5] + a.m[8] * b.m[6] + a.m[12] * b.m[7];
  out.m[5] =
      a.m[1] * b.m[4] + a.m[5] * b.m[5] + a.m[9] * b.m[6] + a.m[13] * b.m[7];
  out.m[6] =
      a.m[2] * b.m[4] + a.m[6] * b.m[5] + a.m[10] * b.m[6] + a.m[14] * b.m[7];
  out.m[7] =
      a.m[3] * b.m[4] + a.m[7] * b.m[5] + a.m[11] * b.m[6] + a.m[15] * b.m[7];
  out.m[8] =
      a.m[0] * b.m[8] + a.m[4] * b.m[9] + a.m[8] * b.m[10] + a.m[12] * b.m[11];
  out.m[9] =
      a.m[1] * b.m[8] + a.m[5] * b.m[9] + a.m[9] * b.m[10] + a.m[13] * b.m[11];
  out.m[10] =
      a.m[2] * b.m[8] + a.m[6] * b.m[9] + a.m[10] * b.m[10] + a.m[14] * b.m[11];
  out.m[11] =
      a.m[3] * b.m[8] + a.m[7] * b.m[9] + a.m[11] * b.m[10] + a.m[15] * b.m[11];
  out.m[12] = a.m[0] * b.m[12] + a.m[4] * b.m[13] + a.m[8] * b.m[14] +
              a.m[12] * b.m[15];
  out.m[13] = a.m[1] * b.m[12] + a.m[5] * b.m[13] + a.m[9] * b.m[14] +
              a.m[13] * b.m[15];
  out.m[14] = a.m[2] * b.m[12] + a.m[6] * b.m[13] + a.m[10] * b.m[14] +
              a.m[14] * b.m[15];
  out.m[15] = a.m[3] * b.m[12] + a.m[7] * b.m[13] + a.m[11] * b.m[14] +
              a.m[15] * b.m[15];

  return out;
}

mat4 mat4_translate(vec3 offset) {
  mat4 out = mat4_identity();
  out.m[12] = offset.x;
  out.m[13] = offset.y;
  out.m[14] = offset.z;
  return out;
}

mat4 mat4_scale(vec3 scale) {
  mat4 out = mat4_identity();
  out.m[0] = scale.x;
  out.m[5] = scale.y;
  out.m[10] = scale.z;
  return out;
}

mat4 mat4_rotate(f32 radians, vec3 axis) {
  vec3 unit = vec3_normalize(axis);
  if (unit.x == 0.0f && unit.y == 0.0f && unit.z == 0.0f)
    return mat4_identity();

  f32 c = cosf(radians);
  f32 s = sinf(radians);
  f32 t = 1.0f - c;
  f32 x = unit.x;
  f32 y = unit.y;
  f32 z = unit.z;

  mat4 out = mat4_identity();
  out.m[0] = t * x * x + c;
  out.m[1] = t * x * y + s * z;
  out.m[2] = t * x * z - s * y;
  out.m[4] = t * x * y - s * z;
  out.m[5] = t * y * y + c;
  out.m[6] = t * y * z + s * x;
  out.m[8] = t * x * z + s * y;
  out.m[9] = t * y * z - s * x;
  out.m[10] = t * z * z + c;
  return out;
}

mat4 mat4_transpose(mat4 m) {
  mat4 out;

  for (u32 column = 0; column < 4; column++) {
    for (u32 row = 0; row < 4; row++)
      out.m[column * 4 + row] = m.m[row * 4 + column];
  }

  return out;
}

mat4 mat4_inverse(mat4 in) {
  const f32 *m = in.m;

  f32 a = m[0], b = m[1], c = m[2], d = m[3];
  f32 e = m[4], f = m[5], g = m[6], h = m[7];
  f32 i = m[8], j = m[9], k = m[10], l = m[11];
  f32 mm = m[12], n = m[13], o = m[14], p = m[15];

  f32 s0 = k * p - l * o;
  f32 s1 = c * h - d * g;
  f32 s2 = i * p - l * mm;
  f32 s3 = a * h - d * e;
  f32 s4 = j * p - l * n;
  f32 s5 = b * h - d * f;
  f32 s6 = i * n - j * mm;
  f32 s7 = a * f - b * e;
  f32 s8 = j * o - k * n;
  f32 s9 = b * g - c * f;
  f32 s10 = i * o - k * mm;
  f32 s11 = a * g - c * e;

  f32 det = s7 * s0 + s3 * s8 + s9 * s2 + s1 * s6 - s11 * s4 - s5 * s10;
  if (fabsf(det) < 1e-6f)
    return mat4_identity();

  f32 inv = 1.0f / det;
  f32 neg = -inv;

  mat4 out;
  out.m[0] = (f * s0 - g * s4 + h * s8) * inv;
  out.m[1] = (b * s0 - c * s4 + d * s8) * neg;
  out.m[2] = (n * s1 - o * s5 + p * s9) * inv;
  out.m[3] = (j * s1 - k * s5 + l * s9) * neg;
  out.m[4] = (e * s0 - g * s2 + h * s10) * neg;
  out.m[5] = (a * s0 - c * s2 + d * s10) * inv;
  out.m[6] = (mm * s1 - o * s3 + p * s11) * neg;
  out.m[7] = (i * s1 - k * s3 + l * s11) * inv;
  out.m[8] = (e * s4 - f * s2 + h * s6) * inv;
  out.m[9] = (a * s4 - b * s2 + d * s6) * neg;
  out.m[10] = (mm * s5 - n * s3 + p * s7) * inv;
  out.m[11] = (i * s5 - j * s3 + l * s7) * neg;
  out.m[12] = (e * s8 - f * s10 + g * s6) * neg;
  out.m[13] = (a * s8 - b * s10 + c * s6) * inv;
  out.m[14] = (mm * s9 - n * s11 + o * s7) * neg;
  out.m[15] = (i * s9 - j * s11 + k * s7) * inv;

  return out;
}

mat4 mat4_perspective(f32 fov_y, f32 aspect, f32 near, f32 far) {
  f32 f = 1.0f / tanf(fov_y * 0.5f);

  mat4 out = {0};
  out.m[0] = f / aspect;
  out.m[5] = f;
  out.m[10] = (far + near) / (near - far);
  out.m[11] = -1.0f;
  out.m[14] = (2.0f * far * near) / (near - far);
  return out;
}

mat4 mat4_ortho(f32 left, f32 right, f32 bottom, f32 top, f32 near, f32 far) {
  mat4 out = mat4_identity();
  out.m[0] = 2.0f / (right - left);
  out.m[5] = 2.0f / (top - bottom);
  out.m[10] = -2.0f / (far - near);
  out.m[12] = -(right + left) / (right - left);
  out.m[13] = -(top + bottom) / (top - bottom);
  out.m[14] = -(far + near) / (far - near);
  return out;
}

mat4 mat4_look_at(vec3 eye, vec3 target, vec3 up) {
  vec3 forward = vec3_normalize(vec3_sub(target, eye));
  vec3 right = vec3_normalize(vec3_cross(forward, up));
  vec3 real_up = vec3_cross(right, forward);

  mat4 out = mat4_identity();
  out.m[0] = right.x;
  out.m[4] = right.y;
  out.m[8] = right.z;
  out.m[12] = -vec3_dot(right, eye);
  out.m[1] = real_up.x;
  out.m[5] = real_up.y;
  out.m[9] = real_up.z;
  out.m[13] = -vec3_dot(real_up, eye);
  out.m[2] = -forward.x;
  out.m[6] = -forward.y;
  out.m[10] = -forward.z;
  out.m[14] = vec3_dot(forward, eye);
  return out;
}

vec4 mat4_mul_vec4(mat4 m, vec4 v) {
  return (vec4){m.m[0] * v.x + m.m[4] * v.y + m.m[8] * v.z + m.m[12] * v.w,
                m.m[1] * v.x + m.m[5] * v.y + m.m[9] * v.z + m.m[13] * v.w,
                m.m[2] * v.x + m.m[6] * v.y + m.m[10] * v.z + m.m[14] * v.w,
                m.m[3] * v.x + m.m[7] * v.y + m.m[11] * v.z + m.m[15] * v.w};
}

vec3 mat4_mul_point(mat4 m, vec3 point) {
  vec4 out = mat4_mul_vec4(m, (vec4){point.x, point.y, point.z, 1.0f});
  if (out.w == 0.0f)
    return (vec3){out.x, out.y, out.z};

  f32 inv = 1.0f / out.w;
  return (vec3){out.x * inv, out.y * inv, out.z * inv};
}
