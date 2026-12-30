/***********************************/

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include <htils/arena.h>
#include <htils/assert.h>
#include <htils/basictypes.h>
#include <htils/string.h>
#include <htils/string_builder.h>

/***********************************/

/**
 * @brief Ensures the builder can hold at least @c need content bytes.
 *
 * @details Doubles the capacity until it fits, allocates the new buffer,
 * copies the current contents, and repoints @c builder->str at it. The old
 * buffer stays in the arena.
 *
 * @pre @c builder must be valid and cannot be `null`.
 *
 * @param builder The builder to grow.
 * @param need The required number of content bytes.
 */
static void sb_grow(string_builder_t *builder, u64 need) {
  if (need <= builder->cap)
    return;

  u64 cap = builder->cap * 2;
  while (cap < need)
    cap *= 2;

  u8 *base = arena_alloc(builder->arena, u8, cap + 1);
  memcpy(base, builder->str->base, builder->str->len);

  builder->str->base = base;
  builder->cap = cap;
}

//
//
//

string_builder_t *sb_new(arena_t *arena, u64 cap) {
  htils_assert(arena != null && "Arena cannot be null.");
  htils_assert(cap > 0 && "Capacity must be greater than 0.");

  string_builder_t *builder = arena_alloc(arena, string_builder_t, 1);
  builder->arena = arena;
  builder->cap = cap;
  builder->str = string_new(arena, cap);
  builder->str->len = 0;

  return builder;
}

u64 sb_append(string_builder_t *builder, const string *src) {
  htils_assert(builder != null && "Builder cannot be null.");
  htils_assert(src != null && "Source string cannot be null.");
  htils_assert(src->len > 0 && "Source string cannot be empty.");
  htils_assert(src->base && "Source string base cannot be null.");

  sb_grow(builder, builder->str->len + src->len);

  memcpy(builder->str->base + builder->str->len, src->base, src->len);
  builder->str->len += src->len;

  return builder->str->len;
}

u64 sb_append_cstr(string_builder_t *builder, const cstr *src) {
  htils_assert(builder != null && "Builder cannot be null.");
  htils_assert(src != null && "Source string cannot be null.");

  u64 len = strlen(src);
  htils_assert(len > 0 && "Source string cannot be empty.");

  sb_grow(builder, builder->str->len + len);

  memcpy(builder->str->base + builder->str->len, src, len);
  builder->str->len += len;

  return builder->str->len;
}

u64 sb_appendf(string_builder_t *builder, const cstr *fmt, ...) {
  htils_assert(builder != null && "Builder cannot be null.");
  htils_assert(fmt != null && "Format cannot be null.");

  va_list args;
  va_start(args, fmt);
  i32 len = vsnprintf(null, 0, fmt, args);
  va_end(args);

  htils_assert(len >= 0 && "Failed to format the string.");

  if (len == 0)
    return builder->str->len;

  sb_grow(builder, builder->str->len + (u64)len);

  va_start(args, fmt);
  i32 written = vsnprintf((cstr *)(builder->str->base + builder->str->len),
                          (u64)len + 1, fmt, args);
  va_end(args);

  htils_assert(written == len && "Failed to write to buffer.");

  builder->str->len += (u64)len;

  return builder->str->len;
}
