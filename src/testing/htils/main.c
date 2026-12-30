/***********************************/

#include <float.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include <htils/arena.h>
#include <htils/basictypes.h>
#include <htils/cli.h>
#include <htils/darray.h>
#include <htils/dotenv.h>
#include <htils/file.h>
#include <htils/json.h>
#include <htils/kdl.h>
#include <htils/math.h>
#include <htils/path.h>
#include <htils/sort.h>
#include <htils/string.h>
#include <htils/string_builder.h>
#include <htils/stringmap.h>
#include <htils/test.h>
#include <htils/xml.h>

/**********************************/

#ifdef HTILS_THREAD_SAFE
#include <stdatomic.h>

#ifdef _WIN32
#include <windows.h>
#endif

#include <htils/atomic_types.h>
#include <htils/worker.h>

static void worker_sleep_ms(long ms) {
#ifdef _WIN32
  Sleep((DWORD)ms);
#else
  struct timespec ts = {.tv_sec = ms / 1000, .tv_nsec = (ms % 1000) * 1000000L};
  nanosleep(&ts, null);
#endif
}

typedef struct {
  atomic_int ticks;
  int target;
  arena_t *scratch_seen;
  arena_t *out;
  cstr *result;
} worker_ctx_t;

static void worker_single(void *userdata, arena_t *scratch) {
  worker_ctx_t *c = userdata;
  for (int i = 0; i < 5; i++) {
    arena_alloc_zeroed(scratch, u8, 16);
    atomic_fetch_add(&c->ticks, 1);
    worker_sleep_ms(2);
  }
  cstr *r = arena_alloc_zeroed(scratch, cstr, 12);
  (void)r;
}

static htils_worker_step_t worker_slice(void *userdata, arena_t *scratch) {
  worker_ctx_t *c = userdata;
  (void)scratch;
  atomic_fetch_add(&c->ticks, 1);
  worker_sleep_ms(1);
  int target = c->target > 0 ? c->target : 5;
  return atomic_load(&c->ticks) >= target ? HTILS_WORKER_DONE
                                          : HTILS_WORKER_CONTINUE;
}

static void worker_result(void *userdata, arena_t *scratch) {
  worker_ctx_t *c = userdata;
  arena_alloc_zeroed(scratch, u8, 16); // transient; cleared at task end
  // the "result" goes into the caller's arena, so it survives:
  c->result = arena_alloc_zeroed(c->out, cstr, 12);
  memcpy(c->result, "mesh-result", 12);
}

#endif

#define REMOVE false

static const cstr *test_assert_eq_probe(void) {
  HTILS_TEST_ASSERT_EQ(1, 2);
  return HTILS_TEST_PASS;
}

static const cstr *test_assert_eq_msg_probe(void) {
  HTILS_TEST_ASSERT_EQ_MSG(1u, 2u, "counter mismatch");
  return HTILS_TEST_PASS;
}

HTILS_TEST(test_assert_eq) {
  HTILS_TEST_ASSERT_EQ(3, 3);
  HTILS_TEST_ASSERT_EQ((u64)7, (u64)7);
  HTILS_TEST_ASSERT_EQ(1.5f, 1.5f);

  const cstr *plain = test_assert_eq_probe();
  HTILS_TEST_ASSERT(plain && strstr(plain, "expected 2") &&
                        strstr(plain, "got 1"),
                    "Equal assert did not print both values.");
  const cstr *with_msg = test_assert_eq_msg_probe();
  HTILS_TEST_ASSERT(with_msg && strstr(with_msg, "counter mismatch"),
                    "Equal assert did not append the message.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(string_new) {
  string *str = string_new(arena, 4);

  HTILS_TEST_ASSERT(
      str, "String is null, something went wrong on making the string.");
  HTILS_TEST_ASSERT(
      str->len == 4,
      "String length is not 4, something went wrong on making the string.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(string_dup) {
  string *str = string_new(arena, 4);
  HTILS_TEST_ASSERT(str, "String is null, something went wrong.");
  HTILS_TEST_ASSERT(str->len == 4, "String length is not 4.");
  memcpy(str->base, "meow", 4);

  string *dup = string_dup(arena, str);
  HTILS_TEST_ASSERT(dup, "Dup string is null, something went wrong.");
  HTILS_TEST_ASSERT(dup->len == 4, "Dup string length is not 4.");

  HTILS_TEST_ASSERT(memcmp(dup->base, str->base, 4) == 0,
                    "Strings are not the same");

  return HTILS_TEST_PASS;
}

HTILS_TEST(string_from_cstr) {
  string *str = string_from_cstr(arena, "meow");
  HTILS_TEST_ASSERT(str, "String is null, something went wrong.");
  HTILS_TEST_ASSERT(str->len == 4, "String length is not 4.");

  HTILS_TEST_ASSERT(memcmp(str->base, "meow", 4) == 0,
                    "string is not 'meow', when it was expected.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(string_to_cstr) {
  string *str = string_from_cstr(arena, "meow");
  HTILS_TEST_ASSERT(str, "String is null, something went wrong.");
  HTILS_TEST_ASSERT(str->len == 4, "String length is not 4.");

  HTILS_TEST_ASSERT(memcmp(string_to_cstr(str), "meow", 4) == 0,
                    "string is not 'meow', when it was expected.");

  // 14 + 2 bytes fill one aligned arena block, so the next allocation starts
  // exactly at dest->base[dest->len].
  string *dest = string_from_cstr(arena, "0123456789abcd");
  string *src = string_from_cstr(arena, "ef");
  string_concat(arena, dest, src);

  u8 *after = arena_alloc(arena, u8, 1);
  after[0] = 'Z';
  string_to_cstr(dest);
  HTILS_TEST_ASSERT(after[0] == 'Z',
                    "string_to_cstr wrote past the string's buffer.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(string_dup_to_cstr) {
  string *str = string_from_cstr(arena, "hello world");
  HTILS_TEST_ASSERT(str, "String is null, something went wrong.");
  str->base[str->len] = 'Z';

  string_slice slice = string_slice_from_cstr(str->base + 6, 5);

  cstr *copy = string_dup_to_cstr(arena, &slice);
  HTILS_TEST_ASSERT(strcmp(copy, "world") == 0, "Copy is not 'world'.");
  HTILS_TEST_ASSERT(copy != (cstr *)slice.base,
                    "string_dup_to_cstr returned the source buffer.");
  HTILS_TEST_ASSERT(memcmp(str->base, "hello world", 11) == 0,
                    "string_dup_to_cstr wrote into the parent string.");
  HTILS_TEST_ASSERT(str->base[str->len] == 'Z',
                    "string_dup_to_cstr wrote past the parent buffer.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(string_concat) {
  string *str1 = string_from_cstr(arena, "meow");
  string *str2 = string_from_cstr(arena, "meow2");

  HTILS_TEST_ASSERT(str1, "String is null, something went wrong.");
  HTILS_TEST_ASSERT(str2, "String is null, something went wrong.");
  HTILS_TEST_ASSERT(str1->len == 4, "String length is not 4.");
  HTILS_TEST_ASSERT(str2->len == 5, "String length is not 5.");

  u64 written = string_concat(arena, str1, str2);
  HTILS_TEST_ASSERT(written == 9, "Strings were not concatenated properly.");
  HTILS_TEST_ASSERT(memcmp(str1->base, "meowmeow2", 9) == 0,
                    "Strings are not concatenated properly.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(string_concatb) {
  string *str1 = string_from_cstr(arena, "meow");
  string *str2 = string_from_cstr(arena, "meow2");

  HTILS_TEST_ASSERT(str1, "String is null, something went wrong.");
  HTILS_TEST_ASSERT(str2, "String is null, something went wrong.");
  HTILS_TEST_ASSERT(str1->len == 4, "String length is not 4.");
  HTILS_TEST_ASSERT(str2->len == 5, "String length is not 5.");

  u64 written = string_concatb(arena, str1, str2, 2);
  HTILS_TEST_ASSERT(written == 6, "Strings were not concatenated properly.");

  HTILS_TEST_ASSERT(memcmp(str1->base, "meowme", 6) == 0,
                    "Failed to concat properly.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(string_concatf) {
  string *str1 = string_from_cstr(arena, "meow");
  HTILS_TEST_ASSERT(str1, "String is null, something went wrong.");
  HTILS_TEST_ASSERT(str1->len == 4, "String length is not 4.");

  u64 written = string_concatf(arena, str1, "%s123", "meow2");
  HTILS_TEST_ASSERT(written == 12, "Strings were not concatenated properly.");
  HTILS_TEST_ASSERT(memcmp(str1->base, "meowmeow2123", 12) == 0,
                    "String wasnt concatenated to properly.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(string_builder) {
  string_builder_t *builder = sb_new(arena, 4);
  HTILS_TEST_ASSERT_EQ(builder->cap, (u64)4);
  HTILS_TEST_ASSERT_EQ(builder->str->len, (u64)0);

  sb_append(builder, string_from_cstr(arena, "hello"));
  sb_append_cstr(builder, " ");
  sb_append(builder, string_from_cstr(arena, "world"));

  HTILS_TEST_ASSERT(builder->cap >= 11, "Builder did not grow past its cap.");
  HTILS_TEST_ASSERT_EQ(builder->str->len, (u64)11);
  HTILS_TEST_ASSERT(memcmp(builder->str->base, "hello world", 11) == 0,
                    "Builder appended the wrong bytes.");

  sb_appendf(builder, " %d", 42);
  HTILS_TEST_ASSERT_EQ(builder->str->len, (u64)14);
  HTILS_TEST_ASSERT(strcmp(string_to_cstr(builder->str), "hello world 42") == 0,
                    "Builder formatted the wrong bytes.");

  sb_append(builder, builder->str);
  HTILS_TEST_ASSERT_EQ(builder->str->len, (u64)28);
  HTILS_TEST_ASSERT(
      memcmp(builder->str->base, "hello world 42hello world 42", 28) == 0,
      "Builder did not duplicate its own contents.");

  u64 len = sb_appendf(builder, "%s", "");
  HTILS_TEST_ASSERT_EQ(len, (u64)28);

  return HTILS_TEST_PASS;
}

HTILS_TEST(stringcmp) {
  string *str1 = string_from_cstr(arena, "meow");
  string *str2 = string_dup(arena, str1);

  HTILS_TEST_ASSERT(str1, "String is null.");
  HTILS_TEST_ASSERT(str2, "String is null.");
  HTILS_TEST_ASSERT(str1->len == 4, "String length is not 4.");
  HTILS_TEST_ASSERT(str2->len == 4, "String length is not 4.");

  b32 cmp = stringcmp(str1, str2);
  HTILS_TEST_ASSERT(cmp == true, "Strings are not equal.");

  string *str3 = string_from_cstr(arena, "meow2");
  HTILS_TEST_ASSERT(str3, "String is null.");
  HTILS_TEST_ASSERT(str3->len == 5, "String length is not 5.");

  cmp = stringcmp(str1, str3);
  HTILS_TEST_ASSERT(cmp == false, "Strings are equal when they shouldn't.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(stringcmpb) {
  string *str1 = string_from_cstr(arena, "meow");
  string *str2 = string_dup(arena, str1);

  HTILS_TEST_ASSERT(str1, "String is null.");
  HTILS_TEST_ASSERT(str2, "String is null.");
  HTILS_TEST_ASSERT(str1->len == 4, "String length is not 4.");
  HTILS_TEST_ASSERT(str2->len == 4, "String length is not 4.");

  b32 cmp = stringcmpb(str1, str2, 4);
  HTILS_TEST_ASSERT(cmp == true, "Strings are not equal.");

  cmp = stringcmpb(str1, str2, 1);
  HTILS_TEST_ASSERT(cmp == true, "First 1 byte of strings are not equal.");

  cmp = stringcmpb(str1, str2, 2);
  HTILS_TEST_ASSERT(cmp == true, "First 2 bytes of strings are not equal.");

  cmp = stringcmpb(str1, str2, 3);
  HTILS_TEST_ASSERT(cmp == true, "First 3 bytes of strings are not equal.");

  string *str3 = string_from_cstr(arena, "woof");

  HTILS_TEST_ASSERT(str3, "String is null.");
  HTILS_TEST_ASSERT(str3->len == 4, "String length is not 4.");

  b32 cmp2 = stringcmpb(str1, str3, 4);
  HTILS_TEST_ASSERT(cmp2 == false, "Strings are equal when they shouldn't.");

  cmp2 = stringcmpb(str1, str3, 3);
  HTILS_TEST_ASSERT(cmp2 == false,
                    "First 3 bytes of strings are equal when they shouldn't.");

  cmp2 = stringcmpb(str1, str3, 2);
  HTILS_TEST_ASSERT(cmp2 == false,
                    "First 2 bytes of strings are equal when they shouldn't.");

  cmp2 = stringcmpb(str1, str3, 1);
  HTILS_TEST_ASSERT(cmp2 == false,
                    "First 1 byte of strings are equal when they shouldn't.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(string_trim) {
  string *str1 = string_from_cstr(arena, "  meow  ");
  HTILS_TEST_ASSERT(str1, "String is null.");
  HTILS_TEST_ASSERT(str1->len == 8, "String length is not 8.");

  string_trim(str1);

  HTILS_TEST_ASSERT(str1, "String is null.");
  HTILS_TEST_ASSERT(str1->len == 4, "String length is not 4.");
  HTILS_TEST_ASSERT(memcmp(str1->base, "meow", 4) == 0,
                    "String wasn't trimmed.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(string_trim_left) {
  string *str1 = string_from_cstr(arena, "  meow  ");
  HTILS_TEST_ASSERT(str1, "String is null.");
  HTILS_TEST_ASSERT(str1->len == 8, "String length is not 8.");

  string_trim_left(str1);

  HTILS_TEST_ASSERT(str1, "String is null.");
  HTILS_TEST_ASSERT(str1->len == 6, "String length is not 6.");
  HTILS_TEST_ASSERT(memcmp(str1->base, "meow  ", 6) == 0,
                    "String wasn't trimmed.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(string_trim_right) {
  string *str1 = string_from_cstr(arena, "  meow  ");
  HTILS_TEST_ASSERT(str1, "String is null.");
  HTILS_TEST_ASSERT(str1->len == 8, "String length is not 8.");

  string_trim_right(str1);

  HTILS_TEST_ASSERT(str1, "String is null.");
  HTILS_TEST_ASSERT(str1->len == 6, "String length is not 6.");
  HTILS_TEST_ASSERT(memcmp(str1->base, "  meow", 6) == 0,
                    "String wasn't trimmed.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(string_trim_all_whitespace) {
  string *str1 = string_from_cstr(arena, "   ");
  HTILS_TEST_ASSERT(str1, "String is null.");
  HTILS_TEST_ASSERT(str1->len == 3, "String length is not 3.");

  string_trim(str1);

  HTILS_TEST_ASSERT(str1->len == 0, "String was not trimmed to empty.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(string_findc) {
  string *str1 = string_from_cstr(arena, "meow");
  HTILS_TEST_ASSERT(str1, "String is null.");
  HTILS_TEST_ASSERT(str1->len == 4, "String length is not 4.");

  i64 index = string_findc(str1, 'e');
  HTILS_TEST_ASSERT(index == 1, "String wasn't found.");

  index = string_findc(str1, 'm');
  HTILS_TEST_ASSERT(index == 0, "String wasn't found.");

  index = string_findc(str1, 'q');
  HTILS_TEST_ASSERT(index == -1, "String was found.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(string_find_sstr) {
  string *str1 = string_from_cstr(arena, "meow");
  HTILS_TEST_ASSERT(str1, "String is null.");
  HTILS_TEST_ASSERT(str1->len == 4, "String length is not 4.");

  i64 index = string_find_sstr(str1, string_from_cstr(arena, "me"));
  HTILS_TEST_ASSERT(index == 0, "String wasn't found.");

  index = string_find_sstr(str1, string_from_cstr(arena, "mew"));
  HTILS_TEST_ASSERT(index == -1, "String was found.");

  index = string_find_sstr(str1, string_from_cstr(arena, "ew"));
  HTILS_TEST_ASSERT(index == -1, "String was found.");

  index = string_find_sstr(str1, string_from_cstr(arena, "q"));
  HTILS_TEST_ASSERT(index == -1, "String was found.");

  index = string_find_sstr(str1, string_from_cstr(arena, "meows"));
  HTILS_TEST_ASSERT(index == -1, "String was found.");

  return HTILS_TEST_PASS;
}

//
//
//

static b32 test_i32_eq(const void *element, const void *key) {
  return *(const i32 *)element == *(const i32 *)key;
}

//
//
//

static b32 test_string_ptr_eq(const void *element, const void *key) {
  return stringcmp(*(string *const *)element, (const string *)key);
}

//
//
//

HTILS_TEST(da_new) {
  string **strs = {0};
  da_new(arena, strs, 1);

  HTILS_TEST_ASSERT(da_cap(strs) == 1, "Dynamic array capacity is not 1.");
  HTILS_TEST_ASSERT(da_len(strs) == 0, "Dynamic array length is not 0.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(da_append) {
  string **strs = {0};
  da_new(arena, strs, 1);

  HTILS_TEST_ASSERT(da_len(strs) == 0, "Dynamic array length is not 0.");
  HTILS_TEST_ASSERT(da_cap(strs) == 1, "Dynamic array capacity is not 1.");

  da_append(arena, strs, string_from_cstr(arena, "meow"));
  da_append(arena, strs, string_from_cstr(arena, "meow2"));
  da_append(arena, strs, string_from_cstr(arena, "meow3"));

  HTILS_TEST_ASSERT(da_len(strs) == 3, "Dynamic array length is not 3.");
  HTILS_TEST_ASSERT(da_cap(strs) == 3, "Dynamic array capacity is not 4.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(da_pop) {
  string **strs = {0};
  da_new(arena, strs, 1);

  HTILS_TEST_ASSERT(da_len(strs) == 0, "Dynamic array length is not 0.");
  HTILS_TEST_ASSERT(da_cap(strs) == 1, "Dynamic array capacity is not 1.");

  da_append(arena, strs, string_from_cstr(arena, "meow"));
  da_append(arena, strs, string_from_cstr(arena, "meow2"));
  da_append(arena, strs, string_from_cstr(arena, "meow3"));

  HTILS_TEST_ASSERT(da_len(strs) == 3, "Dynamic array length is not 3.");
  HTILS_TEST_ASSERT(da_cap(strs) == 3, "Dynamic array capacity is not 4.");

  da_pop(strs);

  HTILS_TEST_ASSERT(da_len(strs) == 2, "Dynamic array length is not 2.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(da_last) {
  string **strs = {0};
  da_new(arena, strs, 1);

  HTILS_TEST_ASSERT(da_len(strs) == 0, "Dynamic array length is not 0.");
  HTILS_TEST_ASSERT(da_cap(strs) == 1, "Dynamic array capacity is not 1.");

  da_append(arena, strs, string_from_cstr(arena, "meow"));
  da_append(arena, strs, string_from_cstr(arena, "meow2"));
  da_append(arena, strs, string_from_cstr(arena, "meow3"));

  HTILS_TEST_ASSERT(da_len(strs) == 3, "Dynamic array length is not 3.");
  HTILS_TEST_ASSERT(da_cap(strs) == 3, "Dynamic array capacity is not 4.");

  string *last = da_last(strs);
  HTILS_TEST_ASSERT(last, "Last string is null.");
  HTILS_TEST_ASSERT(last->len == 5, "Last string length is not 3.");
  HTILS_TEST_ASSERT(memcmp(last->base, "meow3", 5) == 0,
                    "Last string is not meow3.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(da_clear) {
  string **strs = {0};
  da_new(arena, strs, 1);

  HTILS_TEST_ASSERT(da_len(strs) == 0, "Dynamic array length is not 0.");
  HTILS_TEST_ASSERT(da_cap(strs) == 1, "Dynamic array capacity is not 1.");

  da_append(arena, strs, string_from_cstr(arena, "meow"));
  da_append(arena, strs, string_from_cstr(arena, "meow2"));
  da_append(arena, strs, string_from_cstr(arena, "meow3"));

  HTILS_TEST_ASSERT(da_len(strs) == 3, "Dynamic array length is not 3.");
  HTILS_TEST_ASSERT(da_cap(strs) == 3, "Dynamic array capacity is not 4.");

  da_clear(strs);
  HTILS_TEST_ASSERT(da_len(strs) == 0, "Dynamic array length is not 0.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(da_insert) {
  i32 *nums = {0};
  da_new(arena, nums, 2);

  da_append(arena, nums, 10);
  da_append(arena, nums, 20);

  da_insert(arena, nums, 1, 15);
  HTILS_TEST_ASSERT(da_len(nums) == 3, "Dynamic array length is not 3.");
  HTILS_TEST_ASSERT(nums[0] == 10 && nums[1] == 15 && nums[2] == 20,
                    "Middle insert is wrong.");

  da_insert(arena, nums, 0, 5);
  HTILS_TEST_ASSERT(nums[0] == 5 && nums[1] == 10 && nums[2] == 15,
                    "Front insert is wrong.");

  da_insert(arena, nums, da_len(nums), 25);
  HTILS_TEST_ASSERT(da_len(nums) == 5, "Dynamic array length is not 5.");
  HTILS_TEST_ASSERT(nums[4] == 25, "Append insert is wrong.");

  da_insert(arena, nums, 0, nums[3]);
  HTILS_TEST_ASSERT(nums[0] == 20 && nums[1] == 5 && nums[2] == 10,
                    "Aliased insert is wrong.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(da_remove_at) {
  i32 *nums = {0};
  da_new(arena, nums, 4);

  da_append(arena, nums, 10);
  da_append(arena, nums, 20);
  da_append(arena, nums, 30);
  da_append(arena, nums, 40);

  da_remove_at(nums, 1);
  HTILS_TEST_ASSERT(da_len(nums) == 3, "Dynamic array length is not 3.");
  HTILS_TEST_ASSERT(nums[0] == 10 && nums[1] == 30 && nums[2] == 40,
                    "Middle remove is wrong.");

  da_remove_at(nums, 0);
  HTILS_TEST_ASSERT(nums[0] == 30 && nums[1] == 40, "Front remove is wrong.");

  da_remove_at(nums, da_len(nums) - 1);
  HTILS_TEST_ASSERT(da_len(nums) == 1, "Dynamic array length is not 1.");
  HTILS_TEST_ASSERT(nums[0] == 30, "Back remove is wrong.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(da_find) {
  i32 *nums = {0};
  da_new(arena, nums, 1);

  HTILS_TEST_ASSERT(da_find(nums, &(i32){0}, test_i32_eq) == -1,
                    "Find on an empty array did not return -1.");

  da_append(arena, nums, 3);
  da_append(arena, nums, 5);
  da_append(arena, nums, 5);

  i32 key = 5;
  HTILS_TEST_ASSERT(da_find(nums, &key, test_i32_eq) == 1,
                    "Find did not return the first match.");

  i32 missing = 7;
  HTILS_TEST_ASSERT(da_find(nums, &missing, test_i32_eq) == -1,
                    "Find found a key that is not there.");

  string **strs = {0};
  da_new(arena, strs, 1);
  da_append(arena, strs, string_from_cstr(arena, "meow"));
  da_append(arena, strs, string_from_cstr(arena, "moo"));

  string *needle = string_from_cstr(arena, "moo");
  HTILS_TEST_ASSERT(da_find(strs, needle, test_string_ptr_eq) == 1,
                    "Find on a string array did not return index 1.");

  return HTILS_TEST_PASS;
}

//
//
//

HTILS_TEST(string_split) {
  string **strs = {0};
  da_new(arena, strs, 1);

  string *str1 = string_from_cstr(arena, "meow");
  u64 len = string_split(str1, 'e', &strs, arena);
  HTILS_TEST_ASSERT(len == 2, "Strings were not split properly.");

  HTILS_TEST_ASSERT(strs[0], "String is null.");
  HTILS_TEST_ASSERT(strs[0]->len == 1, "String length is not 3.");
  HTILS_TEST_ASSERT(memcmp(strs[0]->base, "m", 1) == 0,
                    "String didn't split properly.");

  HTILS_TEST_ASSERT(strs[1], "String is null.");
  HTILS_TEST_ASSERT(strs[1]->len == 2, "String length is not 2.");
  HTILS_TEST_ASSERT(memcmp(strs[1]->base, "ow", 2) == 0,
                    "String didn't split properly.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(string_split_blanks) {
  string **strs = {0};
  da_new(arena, strs, 1);

  string *str1 = string_from_cstr(arena, "\na\n\nb\n\n");
  u64 len = string_split(str1, '\n', &strs, arena);
  HTILS_TEST_ASSERT(len == 2, "Blank lines were not skipped.");
  HTILS_TEST_ASSERT(da_len(strs) == 2, "Dynamic array length is not 2.");

  HTILS_TEST_ASSERT(strs[0]->len == 1, "First line length is not 1.");
  HTILS_TEST_ASSERT(memcmp(strs[0]->base, "a", 1) == 0,
                    "First line is not 'a'.");
  HTILS_TEST_ASSERT(strs[1]->len == 1, "Second line length is not 1.");
  HTILS_TEST_ASSERT(memcmp(strs[1]->base, "b", 1) == 0,
                    "Second line is not 'b'.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(string_replace) {
  string *str = string_from_cstr(arena, "hello world hello");
  string *from = string_from_cstr(arena, "hello");
  string *to = string_from_cstr(arena, "hi");

  u64 len = string_replace(arena, str, from, to);
  HTILS_TEST_ASSERT(len == 11, "Replaced string length is not 11.");
  HTILS_TEST_ASSERT(memcmp(str->base, "hi world hi", 11) == 0,
                    "String was not replaced properly.");

  string *grow = string_from_cstr(arena, "a.b");
  string *dot = string_from_cstr(arena, ".");
  string *double_colon = string_from_cstr(arena, "::");
  len = string_replace(arena, grow, dot, double_colon);
  HTILS_TEST_ASSERT(len == 4, "Grown string length is not 4.");
  HTILS_TEST_ASSERT(memcmp(grow->base, "a::b", 4) == 0,
                    "Grown string was not replaced properly.");

  string *adjacent = string_from_cstr(arena, "aaaa");
  string *pair = string_from_cstr(arena, "aa");
  string *single = string_from_cstr(arena, "b");
  len = string_replace(arena, adjacent, pair, single);
  HTILS_TEST_ASSERT(len == 2, "Adjacent matches were not replaced once each.");
  HTILS_TEST_ASSERT(memcmp(adjacent->base, "bb", 2) == 0,
                    "Adjacent matches overlapped.");

  string *untouched = string_from_cstr(arena, "no match here");
  u8 *base_before = untouched->base;
  string *missing = string_from_cstr(arena, "zz");
  len = string_replace(arena, untouched, missing, single);
  HTILS_TEST_ASSERT(len == 13, "String without a match changed length.");
  HTILS_TEST_ASSERT(untouched->base == base_before,
                    "String without a match was reallocated.");

  string *short_str = string_from_cstr(arena, "ab");
  string *long_from = string_from_cstr(arena, "abcd");
  len = string_replace(arena, short_str, long_from, single);
  HTILS_TEST_ASSERT(len == 2, "String shorter than 'from' changed length.");
  HTILS_TEST_ASSERT(memcmp(short_str->base, "ab", 2) == 0,
                    "String shorter than 'from' changed contents.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(string_join) {
  string **parts = {0};
  da_new(arena, parts, 1);

  string *one = string_from_cstr(arena, "a");
  string *two = string_from_cstr(arena, "b");
  string *three = string_from_cstr(arena, "c");
  da_append(arena, parts, one);
  da_append(arena, parts, two);
  da_append(arena, parts, three);

  string *sep = string_from_cstr(arena, "-");
  string *joined = string_join(arena, parts, sep);
  HTILS_TEST_ASSERT(joined->len == 5, "Joined string length is not 5.");
  HTILS_TEST_ASSERT(memcmp(joined->base, "a-b-c", 5) == 0,
                    "Strings were not joined properly.");

  string **solo = {0};
  da_new(arena, solo, 1);
  da_append(arena, solo, one);

  string *alone = string_join(arena, solo, sep);
  HTILS_TEST_ASSERT(alone->len == 1, "Single part joined with a separator.");
  HTILS_TEST_ASSERT(memcmp(alone->base, "a", 1) == 0,
                    "Single part was not joined properly.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(string_to_lower) {
  string *str = string_from_cstr(arena, "HeLLo 123!");
  string_to_lower(str);
  HTILS_TEST_ASSERT(memcmp(str->base, "hello 123!", 10) == 0,
                    "String was not lowered properly.");

  string *raw = string_new(arena, 3);
  raw->base[0] = 0xE9;
  raw->base[1] = 'A';
  raw->base[2] = 0xFF;
  string_to_lower(raw);
  HTILS_TEST_ASSERT(raw->base[0] == 0xE9, "High byte was changed.");
  HTILS_TEST_ASSERT(raw->base[1] == 'a', "ASCII letter was not lowered.");
  HTILS_TEST_ASSERT(raw->base[2] == 0xFF, "High byte was changed.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(string_to_upper) {
  string *str = string_from_cstr(arena, "hellO 123!");
  string_to_upper(str);
  HTILS_TEST_ASSERT(memcmp(str->base, "HELLO 123!", 10) == 0,
                    "String was not converted to upper case.");

  string *raw = string_new(arena, 3);
  raw->base[0] = 0xE9;
  raw->base[1] = 'a';
  raw->base[2] = 0xFF;
  string_to_upper(raw);
  HTILS_TEST_ASSERT(raw->base[0] == 0xE9, "High byte was changed.");
  HTILS_TEST_ASSERT(raw->base[1] == 'A', "ASCII letter was not uppered.");
  HTILS_TEST_ASSERT(raw->base[2] == 0xFF, "High byte was changed.");

  return HTILS_TEST_PASS;
}

//
//
//

#ifndef HTILS_THREAD_SAFE
HTILS_TEST(arena_free) {
  arena_t *new_arena = arena_new(MiB(1), KiB(128));
  HTILS_TEST_ASSERT(new_arena, "Failed to create new arena.");
  arena_free(new_arena);

  return HTILS_TEST_PASS;
}

HTILS_TEST(arena_alloc) {
  u8 *new = arena_alloc(arena, u8, 4);
  HTILS_TEST_ASSERT(new, "Failed to allocate memory.");

  arena_t *commit_arena = arena_new(GiB(1), KiB(128));
  for (u32 i = 0; i < 8; i++)
    (void)arena_alloc(commit_arena, u8, KiB(128));
  HTILS_TEST_ASSERT(commit_arena->commit_pos - commit_arena->pos <=
                        commit_arena->committed,
                    "Arena committed more than one chunk past its position.");
  arena_free(commit_arena);

  return HTILS_TEST_PASS;
}

HTILS_TEST(arena_dealloc) {
  (void)arena_alloc(arena, u8, 4);
  u64 pos = arena->pos;
  arena_dealloc(arena, u8, 4);
  HTILS_TEST_ASSERT(arena->pos == pos - (4 * sizeof(u8)), "Failed to dealloc.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(arena_dealloc_to) {
  arena_t *new_arena = arena_new(MiB(1), KiB(128));
  (void)arena_alloc(new_arena, u8, 4);

  arena_dealloc_to(new_arena, 0);
  HTILS_TEST_ASSERT(new_arena->pos == (sizeof(arena_t)),
                    "Failed to dealloc to 0.");

  (void)arena_alloc(new_arena, u8, KiB(1));
  u64 pos = new_arena->pos;

  arena_dealloc_to(new_arena, pos);
  HTILS_TEST_ASSERT(new_arena->pos == pos,
                    "Deallocating to the current position moved it.");

  arena_dealloc_to(new_arena, pos + 1);
  HTILS_TEST_ASSERT(new_arena->pos == pos,
                    "Deallocating past the current position moved it.");

  arena_free(new_arena);
  return HTILS_TEST_PASS;
}

HTILS_TEST(arena_clear) {
  arena_t *new_arena = arena_new(MiB(1), KiB(128));
  (void)arena_alloc(new_arena, u8, 4);

  arena_clear(new_arena);
  HTILS_TEST_ASSERT(new_arena->pos == (sizeof(arena_t)),
                    "Failed to clear to base.");

  arena_free(new_arena);
  return HTILS_TEST_PASS;
}

HTILS_TEST(arena_clear_decommits) {
  arena_t *new_arena = arena_new(GiB(1), KiB(128));
  u64 base_commit = new_arena->committed;

  (void)arena_alloc(new_arena, u8, MiB(4));
  HTILS_TEST_ASSERT(new_arena->commit_pos > base_commit,
                    "Expected commit_pos to grow past the base commit.");

  arena_clear(new_arena);
  HTILS_TEST_ASSERT(new_arena->pos == (sizeof(arena_t)),
                    "Failed to clear to base.");
  HTILS_TEST_ASSERT(new_arena->commit_pos == base_commit,
                    "Clear did not decommit the grown region.");

  (void)arena_alloc(new_arena, u8, MiB(4));
  HTILS_TEST_ASSERT(new_arena->commit_pos > base_commit,
                    "Re-allocation after clear should re-commit.");

  arena_free(new_arena);
  return HTILS_TEST_PASS;
}

//
//
//

HTILS_TEST(temp_arena_new) {
  temp_arena_t temp = temp_arena_new(arena);
  HTILS_TEST_ASSERT(temp.arena == arena, "Arena is not the same.");
  HTILS_TEST_ASSERT(temp.start_pos == arena->pos, "Start pos is not the same.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(temp_arena_free) {
  temp_arena_t temp = temp_arena_new(arena);
  u64 pos = arena->pos;

  HTILS_TEST_ASSERT(temp.arena == arena, "Arena is not the same.");
  HTILS_TEST_ASSERT(temp.start_pos == arena->pos, "Start pos is not the same.");

  (void)arena_alloc(arena, u8, 4);

  temp_arena_free(temp);
  HTILS_TEST_ASSERT(arena->pos == pos, "Failed to free temp arena.");

  return HTILS_TEST_PASS;
}

//
//
//

#else

HTILS_TEST(arena_free_atomic) {
  arena_t *new_arena = arena_new(MiB(1), KiB(128));
  HTILS_TEST_ASSERT(new_arena, "Failed to create new arena.");
  arena_free(new_arena);

  return HTILS_TEST_PASS;
}

HTILS_TEST(arena_alloc_atomic) {
  arena_t *new_arena = arena_new(MiB(1), KiB(128));

  u8 *new = arena_alloc(new_arena, u8, 4);
  HTILS_TEST_ASSERT(new, "Failed to allocate memory.");

  arena_free(new_arena);

  arena_t *commit_arena = arena_new(GiB(1), KiB(128));
  for (u32 i = 0; i < 8; i++)
    (void)arena_alloc(commit_arena, u8, KiB(128));
  HTILS_TEST_ASSERT(commit_arena->commit_pos - commit_arena->pos <=
                        commit_arena->committed,
                    "Atomic arena committed more than one chunk past its "
                    "position.");

  arena_free(commit_arena);
  return HTILS_TEST_PASS;
}

HTILS_TEST(arena_dealloc_atomic) {
  (void)arena_alloc(arena, u8, 4);
  atomic_u64 pos = atomic_load(&arena->pos);
  arena_dealloc(arena, u8, 4);

  HTILS_TEST_ASSERT(atomic_load(&arena->pos) == pos - (4 * sizeof(u8)),
                    "Failed to dealloc.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(arena_dealloc_to_atomic) {
  arena_t *new_arena = arena_new(MiB(1), KiB(128));
  (void)arena_alloc(new_arena, u8, 4);

  arena_dealloc_to(new_arena, 0);
  HTILS_TEST_ASSERT(atomic_load(&new_arena->pos) == (sizeof(arena_t)),
                    "Failed to dealloc to 0.");

  (void)arena_alloc(new_arena, u8, KiB(1));
  u64 pos = atomic_load(&new_arena->pos);

  arena_dealloc_to(new_arena, pos);
  HTILS_TEST_ASSERT(atomic_load(&new_arena->pos) == pos,
                    "Deallocating to the current position moved it.");

  arena_dealloc_to(new_arena, pos + 1);
  HTILS_TEST_ASSERT(atomic_load(&new_arena->pos) == pos,
                    "Deallocating past the current position moved it.");

  arena_free(new_arena);
  return HTILS_TEST_PASS;
}

HTILS_TEST(arena_clear_atomic) {
  arena_t *new_arena = arena_new(MiB(1), KiB(128));
  (void)arena_alloc(new_arena, u8, 4);

  arena_clear(new_arena);
  HTILS_TEST_ASSERT(atomic_load(&arena->pos) == (sizeof(arena_t)),
                    "Failed to clear to base.");

  arena_free(new_arena);
  return HTILS_TEST_PASS;
}

HTILS_TEST(arena_clear_decommits_atomic) {
  arena_t *new_arena = arena_new(GiB(1), KiB(128));
  u64 base_commit = new_arena->committed;

  (void)arena_alloc(new_arena, u8, MiB(4));
  HTILS_TEST_ASSERT(new_arena->commit_pos > base_commit,
                    "Expected commit_pos to grow past the base commit.");

  arena_clear(new_arena);
  HTILS_TEST_ASSERT(atomic_load(&new_arena->pos) == (sizeof(arena_t)),
                    "Failed to clear to base.");
  HTILS_TEST_ASSERT(new_arena->commit_pos == base_commit,
                    "Clear did not decommit the grown region.");

  (void)arena_alloc(new_arena, u8, MiB(4));
  HTILS_TEST_ASSERT(new_arena->commit_pos > base_commit,
                    "Re-allocation after clear should re-commit.");

  arena_free(new_arena);
  return HTILS_TEST_PASS;
}

//
//
//

HTILS_TEST(temp_arena_new_atomic) {
  temp_arena_t temp = temp_arena_new(arena);
  atomic_u64 pos = atomic_load(&arena->pos);

  HTILS_TEST_ASSERT(temp.arena == arena, "Arena is not the same.");
  HTILS_TEST_ASSERT(temp.start_pos == pos, "Start pos is not the same.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(temp_arena_free_atomic) {
  temp_arena_t temp = temp_arena_new(arena);
  atomic_u64 pos = atomic_load(&arena->pos);

  HTILS_TEST_ASSERT(temp.arena == arena, "Arena is not the same.");
  HTILS_TEST_ASSERT(temp.start_pos == pos, "Start pos is not the same.");

  (void)arena_alloc(arena, u8, 4);

  temp_arena_free(temp);
  HTILS_TEST_ASSERT(atomic_load(&arena->pos) == pos,
                    "Failed to free temp arena.");

  return HTILS_TEST_PASS;
}

//
//
//

HTILS_TEST(worker_spawn_join) {
  htils_worker_t slot = {0};
  worker_ctx_t c = {0};
  htils_worker_config_t cfg = htils_worker_config_default();

  HTILS_TEST_ASSERT(htils_worker_spawn(&slot, &cfg, worker_single, &c),
                    "worker_spawn failed");
  HTILS_TEST_ASSERT(htils_worker_running(&slot),
                    "worker not running after spawn");
  htils_worker_join(&slot);
  HTILS_TEST_ASSERT(!htils_worker_running(&slot),
                    "worker still running after join");
  HTILS_TEST_ASSERT(atomic_load(&c.ticks) == 5,
                    "single-shot didn't run 5 times");
  return HTILS_TEST_PASS;
}

HTILS_TEST(worker_join_not_started) {
  htils_worker_t slot = {0};

  htils_worker_join(&slot);

  return HTILS_TEST_PASS;
}

HTILS_TEST(worker_task_to_done) {
  htils_worker_t slot = {0};
  worker_ctx_t c = {0};
  htils_worker_config_t cfg = htils_worker_config_default();
  HTILS_TEST_ASSERT(htils_worker_spawn_task(&slot, &cfg, worker_slice, &c),
                    "spawn_task failed");
  htils_worker_join(&slot);
  HTILS_TEST_ASSERT(atomic_load(&c.ticks) == 5,
                    "sliced task didn't reach 5 slices");
  return HTILS_TEST_PASS;
}

HTILS_TEST(worker_task_stop) {
  htils_worker_t slot = {0};
  worker_ctx_t c = {0};
  c.target = 100;
  htils_worker_config_t cfg = htils_worker_config_default();
  HTILS_TEST_ASSERT(htils_worker_spawn_task(&slot, &cfg, worker_slice, &c),
                    "spawn_task failed");
  worker_sleep_ms(4);
  htils_worker_request_stop(&slot);
  htils_worker_join(&slot);
  HTILS_TEST_ASSERT(atomic_load(&c.ticks) < 100, "task didn't stop early");
  return HTILS_TEST_PASS;
}

HTILS_TEST(worker_task_pause) {
  htils_worker_t slot = {0};
  worker_ctx_t c = {0};
  c.target = 100;
  htils_worker_config_t cfg = htils_worker_config_default();
  HTILS_TEST_ASSERT(htils_worker_spawn_task(&slot, &cfg, worker_slice, &c),
                    "spawn_task failed");
  worker_sleep_ms(3);
  htils_worker_set_paused(&slot, true);
  worker_sleep_ms(15);
  u32 during = atomic_load(&c.ticks);
  htils_worker_set_paused(&slot, false);
  htils_worker_join(&slot);
  HTILS_TEST_ASSERT(atomic_load(&c.ticks) == 100,
                    "task didn't finish after resume");
  HTILS_TEST_ASSERT(during < 100, "task advanced while paused");
  return HTILS_TEST_PASS;
}

HTILS_TEST(worker_result_survives) {
  htils_worker_t slot = {0};
  worker_ctx_t c = {0};
  htils_worker_config_t cfg = htils_worker_config_default();
  c.out = arena_new(GiB(1), MiB(1)); // caller-owned result arena
  HTILS_TEST_ASSERT(c.out != NULL, "failed to create out arena");

  HTILS_TEST_ASSERT(htils_worker_spawn(&slot, &cfg, worker_result, &c),
                    "spawn failed");
  htils_worker_join(&slot);

  // the worker's result is still valid after the task ended + scratch cleared:
  HTILS_TEST_ASSERT(c.result != NULL, "result pointer not set");
  HTILS_TEST_ASSERT(memcmp(c.result, "mesh-result", 12) == 0,
                    "result data corrupted or lost");

  arena_free(c.out);
  return HTILS_TEST_PASS;
}

#endif

HTILS_TEST(arena_get_stats) {
  arena_t *new_arena = arena_new(MiB(1), KiB(128));
  arena_stats_t empty = arena_get_stats(new_arena);
  HTILS_TEST_ASSERT(empty.reserved == MiB(1), "Reserved size is wrong.");
  HTILS_TEST_ASSERT(empty.committed == KiB(128), "Committed size is wrong.");
  HTILS_TEST_ASSERT(empty.used == 0, "A fresh arena is not empty.");
  HTILS_TEST_ASSERT(empty.peak == 0, "A fresh arena has a peak.");

  (void)arena_alloc(new_arena, char, 100);
  arena_stats_t grown = arena_get_stats(new_arena);
  HTILS_TEST_ASSERT(grown.used >= 100, "Used did not grow.");
  HTILS_TEST_ASSERT(grown.peak == grown.used, "Peak did not follow used.");

  temp_arena_t temp = temp_arena_new(new_arena);
  (void)arena_alloc(new_arena, char, 5000);
  arena_stats_t deep = arena_get_stats(new_arena);
  temp_arena_free(temp);

  arena_stats_t backed = arena_get_stats(new_arena);
  HTILS_TEST_ASSERT(backed.used == grown.used, "Dealloc did not back off.");
  HTILS_TEST_ASSERT(backed.peak == deep.peak, "Peak dropped after dealloc.");

  arena_free(new_arena);
  return HTILS_TEST_PASS;
}

HTILS_TEST(arena_print_stats) {
  arena_t *new_arena = arena_new(MiB(1), KiB(128));
  (void)arena_alloc(new_arena, char, 64);

  arena_print_stats(new_arena);

  arena_free(new_arena);
  return HTILS_TEST_PASS;
}

//
//
//

HTILS_TEST(stringmap_new) {
  stringmap_t *map = sm_new(arena, 4);

  HTILS_TEST_ASSERT(map, "Stringmap is null.");
  HTILS_TEST_ASSERT(map->capacity == 4, "Stringmap capacity is not 4.");
  HTILS_TEST_ASSERT(map->count == 0, "Stringmap size is not 0.");

  return HTILS_TEST_PASS;
}
HTILS_TEST(stringmap_insert) {
  stringmap_t *map = sm_new(arena, 4);
  HTILS_TEST_ASSERT(map, "Stringmap is null.");
  HTILS_TEST_ASSERT(map->capacity == 4, "Stringmap capacity is not 4.");
  HTILS_TEST_ASSERT(map->count == 0, "Stringmap size is not 0.");

  string *key = string_from_cstr(arena, "meow");
  string *val = string_from_cstr(arena, "meow");
  sm_insert(map, key, val);

  HTILS_TEST_ASSERT(map, "Stringmap is null.");
  HTILS_TEST_ASSERT(map->capacity == 4, "Stringmap capacity is not 8.");
  HTILS_TEST_ASSERT(map->count == 1, "Stringmap size is not 1.");

  return HTILS_TEST_PASS;
}
HTILS_TEST(stringmap_kill) {
  stringmap_t *map = sm_new(arena, 4);
  HTILS_TEST_ASSERT(map, "Stringmap is null.");
  HTILS_TEST_ASSERT(map->capacity == 4, "Stringmap capacity is not 4.");
  HTILS_TEST_ASSERT(map->count == 0, "Stringmap size is not 0.");

  string *key = string_from_cstr(arena, "meow");
  string *val = string_from_cstr(arena, "meow");

  sm_insert(map, key, val);
  HTILS_TEST_ASSERT(map, "Stringmap is null.");
  HTILS_TEST_ASSERT(map->capacity == 4, "Stringmap capacity is not 8.");
  HTILS_TEST_ASSERT(map->count == 1, "Stringmap size is not 1.");

  sm_kill(map, key);
  HTILS_TEST_ASSERT(map, "Stringmap is null.");
  HTILS_TEST_ASSERT(map->capacity == 4, "Stringmap capacity is not 4.");
  HTILS_TEST_ASSERT(map->count == 0, "Stringmap size is not 0.");
  HTILS_TEST_ASSERT(map->dead_entries == 1, "Stringmap dead is not 1.");

  return HTILS_TEST_PASS;
}
HTILS_TEST(stringmap_get) {
  stringmap_t *map = sm_new(arena, 4);
  HTILS_TEST_ASSERT(map, "Stringmap is null.");
  HTILS_TEST_ASSERT(map->capacity == 4, "Stringmap capacity is not 4.");
  HTILS_TEST_ASSERT(map->count == 0, "Stringmap size is not 0.");

  string *key = string_from_cstr(arena, "meow");
  string *val = string_from_cstr(arena, "meow");

  sm_insert(map, key, val);
  HTILS_TEST_ASSERT(map, "Stringmap is null.");
  HTILS_TEST_ASSERT(map->capacity == 4, "Stringmap capacity is not 8.");
  HTILS_TEST_ASSERT(map->count == 1, "Stringmap size is not 1.");

  string *val2 = sm_get(map, key);
  HTILS_TEST_ASSERT(val2, "Stringmap value is null.");
  HTILS_TEST_ASSERT(val2->len == 4, "Stringmap value length is not 4.");
  HTILS_TEST_ASSERT(memcmp(val2->base, "meow", 4) == 0,
                    "Stringmap value is not 'meow'.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(stringmap_get_after_kill) {
  stringmap_t *map = sm_new(arena, 16);

  string *collide_a = string_from_cstr(arena, "ka8");
  string *collide_b = string_from_cstr(arena, "kb1");
  string *val_a = string_from_cstr(arena, "a");
  string *val_b = string_from_cstr(arena, "b");

  // At capacity 16 these two keys hash to the same slot, so killing the
  // first leaves a tombstone in front of the second.
  sm_insert(map, collide_a, val_a);
  sm_insert(map, collide_b, val_b);
  sm_kill(map, collide_a);

  string *got = sm_get(map, collide_b);
  HTILS_TEST_ASSERT(got, "Value behind a tombstone was lost.");
  HTILS_TEST_ASSERT(got->len == 1 && got->base[0] == 'b',
                    "Value behind a tombstone is wrong.");

  // collide_b sits one slot past its hash, so kill has to walk the probe.
  HTILS_TEST_ASSERT(sm_kill(map, collide_b) == KILLED,
                    "Kill cannot find a key past its hash slot.");
  HTILS_TEST_ASSERT(map->count == 0, "Stringmap count is not 0 after kills.");

  return HTILS_TEST_PASS;
}

//
//
//

typedef struct test_visit_sum {
  u64 seen;
  u64 bytes;
  u64 stop_after;
} test_visit_sum_t;

static b32 test_visit_sum_fn(const stringmap_entry_t *entry, void *userdata) {
  test_visit_sum_t *sum = userdata;
  const string *value = entry->value;

  sum->seen++;
  sum->bytes += value->len;

  return sum->seen < sum->stop_after;
}

//
//
//

HTILS_TEST(stringmap_foreach) {
  stringmap_t *map = sm_new(arena, 8);
  test_visit_sum_t sum = {0};

  sum.stop_after = UINT64_MAX;
  sm_foreach(map, test_visit_sum_fn, &sum);
  HTILS_TEST_ASSERT(sum.seen == 0, "Empty map visited entries.");

  string *keys[3] = {string_from_cstr(arena, "a"), string_from_cstr(arena, "b"),
                     string_from_cstr(arena, "c")};
  string *vals[3] = {string_from_cstr(arena, "one"),
                     string_from_cstr(arena, "two"),
                     string_from_cstr(arena, "three")};

  for (u64 i = 0; i < 3; i++)
    sm_insert(map, keys[i], vals[i]);

  sm_foreach(map, test_visit_sum_fn, &sum);
  HTILS_TEST_ASSERT(sum.seen == 3, "Walk did not visit every entry.");
  HTILS_TEST_ASSERT(sum.bytes == 11, "Walk summed the values wrong.");

  sum.seen = 0;
  sum.bytes = 0;
  sum.stop_after = 2;
  sm_foreach(map, test_visit_sum_fn, &sum);
  HTILS_TEST_ASSERT(sum.seen == 2, "Walk ignored the stop in the visitor.");

  sm_kill(map, keys[1]);
  sum.seen = 0;
  sum.bytes = 0;
  sum.stop_after = UINT64_MAX;
  sm_foreach(map, test_visit_sum_fn, &sum);
  HTILS_TEST_ASSERT(sum.seen == 2, "Walk visited a killed entry.");

  return HTILS_TEST_PASS;
}

//
//
//

HTILS_TEST(path_canonical) {
  string *path = string_from_cstr(arena, "./src/testing/htils/main.c");
  HTILS_TEST_ASSERT(path, "Path is null.");
  HTILS_TEST_ASSERT(path->len > 0, "Path length is 0.");

  string *canonical = path_canonical(arena, path);
  HTILS_TEST_ASSERT(canonical, "Canonical path is null.");
  HTILS_TEST_ASSERT(canonical->len > 0, "Canonical path length is 0.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(path_basename) {
  string *path = string_from_cstr(arena, "./src/testing/htils/main.c");
  HTILS_TEST_ASSERT(path, "Path is null.");
  HTILS_TEST_ASSERT(path->len > 0, "Path length is 0.");

  string *basename = path_basename(arena, path);
  HTILS_TEST_ASSERT(basename, "Basename is null.");
  HTILS_TEST_ASSERT(basename->len > 0, "Basename length is 0.");
  HTILS_TEST_ASSERT(memcmp(basename->base, "main.c", 6) == 0,
                    "Failed to extract basename.");

  string *root = string_from_cstr(arena, "/");
  HTILS_TEST_ASSERT(path_basename(arena, root) == null,
                    "Basename of a root path is not null.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(path_dirname) {
  string *path = string_from_cstr(arena, "./src/testing/htils/main.c");
  HTILS_TEST_ASSERT(path, "Path is null.");
  HTILS_TEST_ASSERT(path->len > 0, "Path length is 0.");

  string *dirname = path_dirname(arena, path);
  HTILS_TEST_ASSERT(dirname, "Dirname is null.");
  HTILS_TEST_ASSERT(dirname->len > 0, "Dirname length is 0.");
  HTILS_TEST_ASSERT(memcmp(dirname->base, "./src/testing/htils", 14) == 0,
                    "Failed to extract dirname.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(path_extension) {
  string *path = string_from_cstr(arena, "./src/testing/htils/main.c");
  HTILS_TEST_ASSERT(path, "Path is null.");
  HTILS_TEST_ASSERT(path->len > 0, "Path length is 0.");

  string *extension = path_extension(arena, path);
  HTILS_TEST_ASSERT(extension, "Extension is null.");
  HTILS_TEST_ASSERT(extension->len > 0, "Extension length is 0.");
  HTILS_TEST_ASSERT(memcmp(extension->base, ".c", 2) == 0,
                    "Failed to extract extension.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(path_stem) {
  string *path = string_from_cstr(arena, "./src/testing/hitls/main.c.file");
  HTILS_TEST_ASSERT(path, "Path is null.");
  HTILS_TEST_ASSERT(path->len > 0, "Path length is 0.");

  string *stem = path_stem(arena, path);
  HTILS_TEST_ASSERT(stem, "Stem is null.");
  HTILS_TEST_ASSERT(stem->len > 0, "Stem length is 0.");
  HTILS_TEST_ASSERT(memcmp(stem->base, "main.c", 6) == 0,
                    "Failed to extract stem.");

  string *root = string_from_cstr(arena, "/");
  HTILS_TEST_ASSERT(path_stem(arena, root) == null,
                    "Stem of a root path is not null.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(path_join) {
  string *first = string_from_cstr(arena, "./src/");
  string *second = string_from_cstr(arena, "testing/htils/main.c");

  HTILS_TEST_ASSERT(first, "First path is null.");
  HTILS_TEST_ASSERT(second, "Second path is null.");
  HTILS_TEST_ASSERT(first->len > 0, "First path length is 0.");
  HTILS_TEST_ASSERT(second->len > 0, "Second path length is 0.");

  string *joined = path_join(arena, first, second);
  HTILS_TEST_ASSERT(joined, "Joined path is null.");
  HTILS_TEST_ASSERT(joined->len > 0, "Joined path length is 0.");
  HTILS_TEST_ASSERT(memcmp(joined->base, "./src/testing/htils/main.c", 19) == 0,
                    "Failed to join paths.");

  string *first1 = string_from_cstr(arena, "./src");
  string *second1 = string_from_cstr(arena, "testing/htils/main.c");

  HTILS_TEST_ASSERT(first1, "First path is null.");
  HTILS_TEST_ASSERT(second1, "Second path is null.");
  HTILS_TEST_ASSERT(first1->len > 0, "First path length is 0.");
  HTILS_TEST_ASSERT(second1->len > 0, "Second path length is 0.");

  string *joined1 = path_join(arena, first1, second1);
  HTILS_TEST_ASSERT(joined1, "Joined path is null.");
  HTILS_TEST_ASSERT(joined1->len > 0, "Joined path length is 0.");
#if defined(_WIN32)
  cstr *expected = "./src\\testing/htils/main.c";
#else
  cstr *expected = "./src/testing/htils/main.c";
#endif
  HTILS_TEST_ASSERT(memcmp(joined1->base, expected, 19) == 0,
                    "Failed to join paths.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(path_normalize) {
  static const struct {
    const cstr *in;
    const cstr *want;
  } cases[] = {
      {"/a//b/../c/", "/a/c"},
      {"a/./b", "a/b"},
      {"a/b/..", "a"},
      {"a/../..", ".."},
      {"/..", "/"},
      {"./", "."},
      {"a/", "a"},
      {"//a//b//", "//a/b"},
      {"../a/..", ".."},
      {"a/..", "."},
      {"C:\\foo\\\\bar\\..\\baz", "C:/foo/baz"},
      {"C:\\", "C:/"},
      {"C:\\..", "C:/"},
      {"C:/a/../../..", "C:/"},
      {"C:foo", "C:foo"},
      {"C:foo\\bar\\..", "C:foo"},
      {"//server//share/x", "//server/share/x"},
      {"\\\\server\\share\\..", "//server"},
      {"\\\\server\\share", "//server/share"},
  };

  for (u64 i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    string *got = path_normalize(arena, string_from_cstr(arena, cases[i].in));
    string *want = string_from_cstr(arena, cases[i].want);

#if defined(_WIN32)
    for (u64 j = 0; j < want->len; j++)
      if (want->base[j] == '/')
        want->base[j] = '\\';
#endif

    HTILS_TEST_ASSERT_EQ_MSG(stringcmpl(got, want), 0, cases[i].in);
  }

  return HTILS_TEST_PASS;
}

HTILS_TEST(list_dir) {
  string *dir_path = string_from_cstr(arena, "test_list_dir");
  if (does_path_exist(dir_path)) {
    string *stale_file = path_join(arena, dir_path, HTILS_STR("alpha.txt"));
    string *stale_dir = path_join(arena, dir_path, HTILS_STR("beta"));
    if (does_path_exist(stale_file))
      path_remove(stale_file);
    if (does_path_exist(stale_dir))
      path_remove(stale_dir);
    HTILS_TEST_ASSERT(path_remove(dir_path),
                      "Failed to clear the stale directory.");
  }

  HTILS_TEST_ASSERT(make_dir(dir_path), "Failed to make the test directory.");

  string *file_path =
      path_join(arena, dir_path, string_from_cstr(arena, "alpha.txt"));
  write_to_file(file_path, string_from_cstr(arena, "hi"));

  string *subdir_path =
      path_join(arena, dir_path, string_from_cstr(arena, "beta"));
  HTILS_TEST_ASSERT(make_dir(subdir_path), "Failed to make the subdirectory.");

  dir_entry_t *entries = list_dir(arena, dir_path);
  HTILS_TEST_ASSERT(entries != null, "Directory listing is null.");
  HTILS_TEST_ASSERT_EQ(da_len(entries), (u64)2);

  u64 dir_count = 0;
  u64 file_count = 0;
  b32 saw_file = false;
  b32 saw_subdir = false;
  for (u64 i = 0; i < da_len(entries); i++) {
    if (entries[i].is_dir) {
      dir_count++;
      saw_subdir =
          stringcmpl(entries[i].name, string_from_cstr(arena, "beta")) == 0;
    } else {
      file_count++;
      saw_file = stringcmpl(entries[i].name,
                            string_from_cstr(arena, "alpha.txt")) == 0;
    }
  }

  HTILS_TEST_ASSERT_EQ(file_count, (u64)1);
  HTILS_TEST_ASSERT_EQ(dir_count, (u64)1);
  HTILS_TEST_ASSERT(saw_file, "The file was not listed as a file.");
  HTILS_TEST_ASSERT(saw_subdir,
                    "The subdirectory was not listed as a directory.");

  string *empty_path = string_from_cstr(arena, "test_list_dir_empty");
  if (!does_path_exist(empty_path)) {
    HTILS_TEST_ASSERT(make_dir(empty_path),
                      "Failed to make the empty directory.");

    dir_entry_t *empty = list_dir(arena, empty_path);
    HTILS_TEST_ASSERT(empty != null, "Empty directory listing is null.");
    HTILS_TEST_ASSERT_EQ(da_len(empty), (u64)0);

    HTILS_TEST_ASSERT(path_remove(empty_path),
                      "Failed to remove the empty directory.");
  }

  string *missing_path = string_from_cstr(arena, "test_list_dir_missing");
  HTILS_TEST_ASSERT(list_dir(arena, missing_path) == null,
                    "A missing directory did not return null.");

  path_remove(file_path);
  path_remove(subdir_path);
  path_remove(dir_path);

  return HTILS_TEST_PASS;
}

HTILS_TEST(make_dir) {
  /* Shared by the file tests, so it may already exist from an earlier run. */
  string *path = string_from_cstr(arena, "tests_out");

  b32 made = make_dir(path);
  HTILS_TEST_ASSERT(made || does_path_exist(path), "Failed to make directory.");
  HTILS_TEST_ASSERT(does_path_exist(path), "The directory does not exist.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(file_exists) {
  string *path = string_from_cstr(arena, "./src/testing/htils/main.c");

  HTILS_TEST_ASSERT(path, "Path is null.");
  HTILS_TEST_ASSERT(path->len > 0, "Path length is 0.");

  b32 exists = does_path_exist(path);
  HTILS_TEST_ASSERT(exists, "Failed to check if path exists.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(dir_exists) {
  string *path = string_from_cstr(arena, "./src/testing");
  HTILS_TEST_ASSERT(path, "Path is null.");
  HTILS_TEST_ASSERT(path->len > 0, "Path length is 0.");

  b32 exists = does_path_exist(path);
  HTILS_TEST_ASSERT(exists, "Failed to check if path exists.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(remove_dir) {
  string *path = string_from_cstr(arena, "test_make_dir");
  HTILS_TEST_ASSERT(path, "Path is null.");
  HTILS_TEST_ASSERT(path->len > 0, "Path length is 0.");

  b32 made = make_dir(path);
  HTILS_TEST_ASSERT(made, "Failed to make directory.");

  b32 removed = path_remove(path);
  HTILS_TEST_ASSERT(removed, "Failed to remove directory.");

  return HTILS_TEST_PASS;
}

//
//
//

HTILS_TEST(file_size_stream) {
  string *path = string_from_cstr(arena, "./src/testing/htils/main.c");

  HTILS_TEST_ASSERT(path, "Path is null.");
  HTILS_TEST_ASSERT(path->len > 0, "Path length is 0.");

  HTILS_TEST_ASSERT(does_path_exist(path), "Path does not exist.");

  FILE *stream = fopen(string_to_cstr(path), "rb");
  HTILS_TEST_ASSERT(stream, "Failed to open file.");

  HTILS_TEST_ASSERT(file_size_stream(stream) > 0, "File size is 0.");
  fclose(stream);

  return HTILS_TEST_PASS;
}

HTILS_TEST(file_size) {
  string *path = string_from_cstr(arena, "./src/testing/htils/main.c");

  HTILS_TEST_ASSERT(path, "Path is null.");
  HTILS_TEST_ASSERT(path->len > 0, "Path length is 0.");

  HTILS_TEST_ASSERT(does_path_exist(path), "Path does not exist.");
  HTILS_TEST_ASSERT(file_size(path) > 0, "File size is 0.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(read_file_from_stream) {
  string *path = string_from_cstr(arena, "./src/testing/htils/main.c");

  HTILS_TEST_ASSERT(path, "Path is null.");
  HTILS_TEST_ASSERT(path->len > 0, "Path length is 0.");

  HTILS_TEST_ASSERT(does_path_exist(path), "Path does not exist.");

  u64 size = file_size(path);
  HTILS_TEST_ASSERT(size > 0, "File size is 0.");

  FILE *stream = fopen(string_to_cstr(path), "rb");
  HTILS_TEST_ASSERT(stream, "Failed to open file.");

  string *contents = read_file_from_stream(arena, stream);
  HTILS_TEST_ASSERT(contents, "Failed to read file.");
  HTILS_TEST_ASSERT(contents->len == size, "File size is not the same.");
  fclose(stream);

  return HTILS_TEST_PASS;
}

HTILS_TEST(read_file) {
  string *path = string_from_cstr(arena, "./src/testing/htils/main.c");

  HTILS_TEST_ASSERT(path, "Path is null.");
  HTILS_TEST_ASSERT(path->len > 0, "Path length is 0.");

  HTILS_TEST_ASSERT(does_path_exist(path), "Path does not exist.");

  u64 size = file_size(path);
  HTILS_TEST_ASSERT(size > 0, "File size is 0.");

  string *contents = read_file(arena, path);
  HTILS_TEST_ASSERT(contents, "Failed to read file.");
  HTILS_TEST_ASSERT(contents->len == size, "File size is not the same.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(read_file_empty) {
  FILE *stream = fopen("./src/testing/htils/empty.txt", "wb");
  HTILS_TEST_ASSERT(stream, "Failed to create empty file.");
  fclose(stream);

  string *path = HTILS_STR("./src/testing/htils/empty.txt");
  string *contents = read_file(arena, path);
  HTILS_TEST_ASSERT(!contents, "Empty file didn't return null.");

  stream = fopen("./src/testing/htils/empty.txt", "rb");
  HTILS_TEST_ASSERT(stream, "Failed to open empty file.");

  string *from_stream = read_file_from_stream(arena, stream);
  HTILS_TEST_ASSERT(!from_stream, "Empty stream didn't return null.");
  fclose(stream);

  i32 amount = htils_dotenv_load(arena, path);
  HTILS_TEST_ASSERT(amount == 0, "Empty dotenv file did not return 0.");

  b32 removed = path_remove(path);
  HTILS_TEST_ASSERT(removed, "Failed to remove empty file.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(read_file_from_stream_bytes) {
  string *path = string_from_cstr(arena, "./src/testing/htils/main.c");

  HTILS_TEST_ASSERT(path, "Path is null.");
  HTILS_TEST_ASSERT(path->len > 0, "Path length is 0.");

  HTILS_TEST_ASSERT(does_path_exist(path), "Path does not exist.");

  u64 size = file_size(path);
  HTILS_TEST_ASSERT(size > 0, "File size is 0.");

  u64 bytes_to_read = size / 2;
  FILE *stream = fopen(string_to_cstr(path), "rb");
  HTILS_TEST_ASSERT(stream, "Failed to open file.");

  string *contents = read_file_from_stream_bytes(arena, stream, bytes_to_read);
  HTILS_TEST_ASSERT(contents, "Failed to read file.");
  HTILS_TEST_ASSERT(contents->len == bytes_to_read,
                    "Read size is not the same.");
  fclose(stream);

  return HTILS_TEST_PASS;
}

HTILS_TEST(read_file_bytes) {
  string *path = string_from_cstr(arena, "./src/testing/htils/main.c");

  HTILS_TEST_ASSERT(path, "Path is null.");
  HTILS_TEST_ASSERT(path->len > 0, "Path length is 0.");

  HTILS_TEST_ASSERT(does_path_exist(path), "Path does not exist.");

  u64 size = file_size(path);
  HTILS_TEST_ASSERT(size > 0, "File size is 0.");

  u64 bytes_to_read = size / 2;
  string *contents = read_file_bytes(arena, path, bytes_to_read);
  HTILS_TEST_ASSERT(contents, "Failed to read file.");
  HTILS_TEST_ASSERT(contents->len == bytes_to_read,
                    "Read size is not the same.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(write_to_file_stream) {
  string *path = string_from_cstr(arena, "tests_out/test.txt");
  string *contents = string_from_cstr(arena, "meow\nmeow\nmeow\n");

  HTILS_TEST_ASSERT(path, "Path is null.");
  HTILS_TEST_ASSERT(path->len > 0, "Path length is 0.");
  HTILS_TEST_ASSERT(contents, "Contents is null.");
  HTILS_TEST_ASSERT(contents->len > 0, "Contents length is 0.");

  FILE *stream = fopen(string_to_cstr(path), "wb");
  HTILS_TEST_ASSERT(stream, "Failed to open file.");

  u64 written = write_to_file_stream(stream, contents);
  HTILS_TEST_ASSERT(written == contents->len, "Failed to write to file.");
  fclose(stream);

  return HTILS_TEST_PASS;
}

HTILS_TEST(write_to_file) {
  string *path = string_from_cstr(arena, "tests_out/test.txt");
  string *contents = string_from_cstr(arena, "meow\nmeow\nmeow\n");

  HTILS_TEST_ASSERT(path, "Path is null.");
  HTILS_TEST_ASSERT(path->len > 0, "Path length is 0.");
  HTILS_TEST_ASSERT(contents, "Contents is null.");
  HTILS_TEST_ASSERT(contents->len > 0, "Contents length is 0.");

  u64 written = write_to_file(path, contents);
  HTILS_TEST_ASSERT(written == contents->len, "Failed to write to file.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(write_to_file_stream_bytes) {
  string *path = string_from_cstr(arena, "tests_out/test2.txt");
  string *contents = string_from_cstr(arena, "meow\nmeow\nmeow\n");

  HTILS_TEST_ASSERT(path, "Path is null.");
  HTILS_TEST_ASSERT(path->len > 0, "Path length is 0.");
  HTILS_TEST_ASSERT(contents, "Contents is null.");
  HTILS_TEST_ASSERT(contents->len > 0, "Contents length is 0.");

  FILE *stream = fopen(string_to_cstr(path), "wb");
  HTILS_TEST_ASSERT(stream, "Failed to open file.");

  u64 written =
      write_to_file_stream_bytes(stream, contents, contents->len - 10);
  HTILS_TEST_ASSERT(written == contents->len - 10, "Failed to write to file.");
  fclose(stream);

  return HTILS_TEST_PASS;
}

HTILS_TEST(write_to_file_bytes) {
  string *path = string_from_cstr(arena, "tests_out/test2.txt");
  string *contents = string_from_cstr(arena, "meow\nmeow\nmeow\n");

  HTILS_TEST_ASSERT(path, "Path is null.");
  HTILS_TEST_ASSERT(path->len > 0, "Path length is 0.");
  HTILS_TEST_ASSERT(contents, "Contents is null.");
  HTILS_TEST_ASSERT(contents->len > 0, "Contents length is 0.");

  u64 written = write_to_file_bytes(path, contents, contents->len - 10);
  HTILS_TEST_ASSERT(written == contents->len - 10, "Failed to write to file.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(dotenv_load) {
  string *contents = string_from_cstr(arena, "EGG=\"test\"\nEGG2=\"test2\"");
  u64 written =
      write_to_file(HTILS_STR("./src/testing/htils/gum.env"), contents);
  HTILS_TEST_ASSERT(written == contents->len, "Failed to write to file.");

  i32 amount = htils_dotenv_load(arena, HTILS_STR("./src/testing/htils"));
  HTILS_TEST_ASSERT(amount == 2, "Failed to load dotenv.");
  HTILS_TEST_ASSERT(stringcmp(HTILS_STR("test"), HTILS_STR(getenv("EGG"))),
                    "EGG is not 'test'");
  HTILS_TEST_ASSERT(stringcmp(HTILS_STR("test2"), HTILS_STR(getenv("EGG2"))),
                    "EGG2 is not 'test2'");
  b32 removed = path_remove(HTILS_STR("./src/testing/htils/gum.env"));
  HTILS_TEST_ASSERT(removed, "Failed to remove file.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(dotenv_empty_value) {
  string *contents =
      string_from_cstr(arena, "EMPTY=\nQUOTED=\"\"\nSPACE=   \n   =skip\n");
  u64 written =
      write_to_file(HTILS_STR("./src/testing/htils/gum.env"), contents);
  HTILS_TEST_ASSERT(written == contents->len, "Failed to write to file.");

  i32 amount = htils_dotenv_load(arena, HTILS_STR("./src/testing/htils"));
  HTILS_TEST_ASSERT(amount == 3, "Failed to load empty dotenv values.");

#if defined(_WIN32)
  /* _putenv_s() removes a variable when the value is empty. */
  HTILS_TEST_ASSERT(getenv("EMPTY") == null, "EMPTY survived on Windows.");
  HTILS_TEST_ASSERT(getenv("QUOTED") == null, "QUOTED survived on Windows.");
  HTILS_TEST_ASSERT(getenv("SPACE") == null, "SPACE survived on Windows.");
#else
  HTILS_TEST_ASSERT(getenv("EMPTY") && getenv("EMPTY")[0] == '\0',
                    "EMPTY is not empty.");
  HTILS_TEST_ASSERT(getenv("QUOTED") && getenv("QUOTED")[0] == '\0',
                    "QUOTED is not empty.");
  HTILS_TEST_ASSERT(getenv("SPACE") && getenv("SPACE")[0] == '\0',
                    "SPACE is not empty.");
#endif

  b32 removed = path_remove(HTILS_STR("./src/testing/htils/gum.env"));
  HTILS_TEST_ASSERT(removed, "Failed to remove file.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(dotenv_expansion) {
  string *contents =
      string_from_cstr(arena, "export EXPORTED=yes\n"
                              "BASE=hello\n"
                              "GREET=$BASE world\n"
                              "BRACED=${BASE}!\n"
                              "MISSING=[$HTILS_DOTENV_UNSET_XYZ]\n"
                              "DEFAULT=${HTILS_DOTENV_UNSET_XYZ:-fallback}\n"
                              "EMPTY=\n"
                              "DEFAULT_EMPTY=${EMPTY:-fallback2}\n"
                              "DEFAULT_SET=${BASE:-fallback3}\n"
                              "LITERAL='\\$BASE'\n"
                              "ESCAPED=\\$BASE\n"
                              "NESTED=${HTILS_DOTENV_UNSET_XYZ:-${BASE}}\n"
                              "SINGLE='single $BASE'\n"
                              "DOUBLE=\"double $BASE\"\n"
                              "SELF_REF=${BASE}${BASE}\n"
                              "MALFORMED=$ ${} $1 ${UNFINISHED\n");
  u64 written =
      write_to_file(HTILS_STR("./src/testing/htils/gum.env"), contents);
  HTILS_TEST_ASSERT(written == contents->len, "Failed to write to file.");

  i32 amount = htils_dotenv_load(arena, HTILS_STR("./src/testing/htils"));
  HTILS_TEST_ASSERT(amount == 16, "Failed to load expanded dotenv.");

  HTILS_TEST_ASSERT(stringcmp(HTILS_STR("yes"), HTILS_STR(getenv("EXPORTED"))),
                    "export prefix was not stripped.");
  HTILS_TEST_ASSERT(
      stringcmp(HTILS_STR("hello world"), HTILS_STR(getenv("GREET"))),
      "Unbraced expansion failed.");
  HTILS_TEST_ASSERT(stringcmp(HTILS_STR("hello!"), HTILS_STR(getenv("BRACED"))),
                    "Braced expansion failed.");
  HTILS_TEST_ASSERT(stringcmp(HTILS_STR("[]"), HTILS_STR(getenv("MISSING"))),
                    "Undefined variable did not expand to empty.");
  HTILS_TEST_ASSERT(
      stringcmp(HTILS_STR("fallback"), HTILS_STR(getenv("DEFAULT"))),
      "Default for unset variable failed.");
  HTILS_TEST_ASSERT(
      stringcmp(HTILS_STR("fallback2"), HTILS_STR(getenv("DEFAULT_EMPTY"))),
      "Default for empty variable failed.");
  HTILS_TEST_ASSERT(
      stringcmp(HTILS_STR("hello"), HTILS_STR(getenv("DEFAULT_SET"))),
      "Default replaced a set variable.");
  HTILS_TEST_ASSERT(
      stringcmp(HTILS_STR("\\$BASE"), HTILS_STR(getenv("LITERAL"))),
      "Single-quoted value was expanded.");
  HTILS_TEST_ASSERT(stringcmp(HTILS_STR("$BASE"), HTILS_STR(getenv("ESCAPED"))),
                    "Escaped dollar was not literal.");
  HTILS_TEST_ASSERT(stringcmp(HTILS_STR("hello"), HTILS_STR(getenv("NESTED"))),
                    "Nested default expansion failed.");
  HTILS_TEST_ASSERT(
      stringcmp(HTILS_STR("single $BASE"), HTILS_STR(getenv("SINGLE"))),
      "Single-quoted value changed.");
  HTILS_TEST_ASSERT(
      stringcmp(HTILS_STR("double hello"), HTILS_STR(getenv("DOUBLE"))),
      "Double-quoted expansion failed.");
  HTILS_TEST_ASSERT(
      stringcmp(HTILS_STR("hellohello"), HTILS_STR(getenv("SELF_REF"))),
      "Adjacent expansions failed.");
  HTILS_TEST_ASSERT(stringcmp(HTILS_STR("$ ${} $1 ${UNFINISHED"),
                              HTILS_STR(getenv("MALFORMED"))),
                    "Malformed references were not literal.");

  b32 removed = path_remove(HTILS_STR("./src/testing/htils/gum.env"));
  HTILS_TEST_ASSERT(removed, "Failed to remove file.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(cli_new) {
  int argc = 2;
  cstr *argv[2] = {"test", "test2"};

  htils_cli_t *cli =
      cli_new(arena, argc, argv, HTILS_STR("Test cli"),
              HTILS_STR("This is a test cli program for testing cli.h"));

  HTILS_TEST_ASSERT(cli, "Cli is null.");
  HTILS_TEST_ASSERT(cli->argc == argc, "Cli argc is not 2.");
  HTILS_TEST_ASSERT(memcmp(cli->argv, argv, argc * sizeof(cstr *)) == 0,
                    "Cli argv is not correct.");
  HTILS_TEST_ASSERT(cli->cli_name, "Cli name is null.");
  HTILS_TEST_ASSERT(cli->cli_name->len > 0, "Cli name is empty.");
  HTILS_TEST_ASSERT(stringcmp(HTILS_STR("Test cli"), cli->cli_name),
                    "Cli name doesn't match.");
  HTILS_TEST_ASSERT(cli->cli_desc, "Cli desc is null.");
  HTILS_TEST_ASSERT(cli->cli_desc->len > 0, "Cli desc is empty.");
  HTILS_TEST_ASSERT(
      stringcmp(HTILS_STR("This is a test cli program for testing cli.h"),
                cli->cli_desc),
      "Cli desc doesn't match.");
  HTILS_TEST_ASSERT(da_len(cli->options) == 0, "Cli options is not 0.");
  HTILS_TEST_ASSERT(cli->arena == arena, "Cli arena is not the same.");
  HTILS_TEST_ASSERT(cli->footer == null, "Cli footer is not null.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(cli_add) {
  int argc = 2;
  cstr *argv[2] = {"-t", "-g"};

  htils_cli_t *cli =
      cli_new(arena, argc, argv, HTILS_STR("Test cli"),
              HTILS_STR("This is a test cli program for testing cli.h"));

  HTILS_TEST_ASSERT(cli, "Cli is null.");
  HTILS_TEST_ASSERT(cli->argc == argc, "Cli argc is not 2.");
  HTILS_TEST_ASSERT(memcmp(cli->argv, argv, argc * sizeof(cstr *)) == 0,
                    "Cli argv is not correct.");
  HTILS_TEST_ASSERT(cli->cli_name, "Cli name is null.");
  HTILS_TEST_ASSERT(cli->cli_name->len > 0, "Cli name is empty.");
  HTILS_TEST_ASSERT(stringcmp(HTILS_STR("Test cli"), cli->cli_name),
                    "Cli name doesn't match.");
  HTILS_TEST_ASSERT(cli->cli_desc, "Cli desc is null.");
  HTILS_TEST_ASSERT(cli->cli_desc->len > 0, "Cli desc is empty.");
  HTILS_TEST_ASSERT(
      stringcmp(HTILS_STR("This is a test cli program for testing cli.h"),
                cli->cli_desc),
      "Cli desc doesn't match.");
  HTILS_TEST_ASSERT(da_len(cli->options) == 0, "Cli options is not 0.");
  HTILS_TEST_ASSERT(cli->arena == arena, "Cli arena is not the same.");

  cli_add(cli, HTILS_STR("test"), HTILS_STR("Test option"), false);
  cli_add(cli, HTILS_STR("other_test"), HTILS_STR("Test option 2"), true);
  cli_add(cli, HTILS_STR("one_key_value"), HTILS_STR("Test option 3"), false);

  HTILS_TEST_ASSERT(da_len(cli->options) == 3, "Cli options is not 3.");
  HTILS_TEST_ASSERT(cli->options[0]->name, "Option name is null.");
  HTILS_TEST_ASSERT(cli->options[0]->name->len > 0, "Option name is empty.");
  HTILS_TEST_ASSERT(stringcmp(HTILS_STR("test"), cli->options[0]->name),
                    "Option name doesn't match.");
  HTILS_TEST_ASSERT(cli->options[0]->desc, "Option desc is null.");
  HTILS_TEST_ASSERT(cli->options[0]->desc->len > 0, "Option desc is empty.");
  HTILS_TEST_ASSERT(stringcmp(HTILS_STR("Test option"), cli->options[0]->desc),
                    "Option desc doesn't match.");
  HTILS_TEST_ASSERT(cli->options[0]->cli_short, "Option cli_short is null.");
  HTILS_TEST_ASSERT(cli->options[0]->cli_short->len > 0,
                    "Option cli_short is empty.");
  HTILS_TEST_ASSERT(cli->options[0]->cli_short_short == 't',
                    "Option cli_short_short doesn't match.");
  HTILS_TEST_ASSERT(stringcmp(cli->options[0]->cli_short, HTILS_STR("-t")),
                    "Option cli_short doesn't match.");
  HTILS_TEST_ASSERT(cli->options[0]->has_arg == false,
                    "Option has_arg doesn't match.");

  HTILS_TEST_ASSERT(cli->options[1]->name, "Option name is null.");
  HTILS_TEST_ASSERT(cli->options[1]->name->len > 0, "Option name is empty.");
  HTILS_TEST_ASSERT(stringcmp(HTILS_STR("other_test"), cli->options[1]->name),
                    "Option name doesn't match.");
  HTILS_TEST_ASSERT(cli->options[1]->desc, "Option desc is null.");
  HTILS_TEST_ASSERT(cli->options[1]->desc->len > 0, "Option desc is empty.");
  HTILS_TEST_ASSERT(
      stringcmp(HTILS_STR("Test option 2"), cli->options[1]->desc),
      "Option desc doesn't match.");
  HTILS_TEST_ASSERT(cli->options[1]->cli_short,
                    "Option short cli arg is null.");
  HTILS_TEST_ASSERT(cli->options[1]->cli_short->len > 0,
                    "Option short cli arg is empty.");
  HTILS_TEST_ASSERT(cli->options[1]->cli_short_short == 'o',
                    "Option short cli arg doesn't match.");
  HTILS_TEST_ASSERT(stringcmp(cli->options[1]->cli_short, HTILS_STR("-ot")),
                    "Option short cli arg doesn't match.");
  HTILS_TEST_ASSERT(cli->options[1]->has_arg == true,
                    "Option has_arg doesn't match.");

  HTILS_TEST_ASSERT(cli->options[2]->cli_short_short == 'o',
                    "Option short cli arg doesn't match.");
  HTILS_TEST_ASSERT(stringcmp(cli->options[2]->cli_short, HTILS_STR("-okv")),
                    "Option short cli arg doesn't match.");
  HTILS_TEST_ASSERT(cli->options[2]->has_arg == false,
                    "Option has_arg doesn't match.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(parse_cli) {
  int argc = 2;
  cstr *argv[2] = {"-t", "-g"};

  htils_cli_t *cli =
      cli_new(arena, argc, argv, HTILS_STR("Test cli"),
              HTILS_STR("This is a test cli program for testing cli.h"));

  HTILS_TEST_ASSERT(cli, "Cli is null.");
  HTILS_TEST_ASSERT(cli->argc == argc, "Cli argc is not 2.");
  HTILS_TEST_ASSERT(memcmp(cli->argv, argv, argc * sizeof(cstr *)) == 0,
                    "Cli argv is not correct.");
  HTILS_TEST_ASSERT(cli->cli_name, "Cli name is null.");
  HTILS_TEST_ASSERT(cli->cli_name->len > 0, "Cli name is empty.");
  HTILS_TEST_ASSERT(stringcmp(HTILS_STR("Test cli"), cli->cli_name),
                    "Cli name doesn't match.");
  HTILS_TEST_ASSERT(cli->cli_desc, "Cli desc is null.");
  HTILS_TEST_ASSERT(cli->cli_desc->len > 0, "Cli desc is empty.");
  HTILS_TEST_ASSERT(
      stringcmp(HTILS_STR("This is a test cli program for testing cli.h"),
                cli->cli_desc),
      "Cli desc doesn't match.");
  HTILS_TEST_ASSERT(da_len(cli->options) == 0, "Cli options is not 0.");
  HTILS_TEST_ASSERT(cli->arena == arena, "Cli arena is not the same.");

  cli_add(cli, HTILS_STR("test"), HTILS_STR("Test option"), false);
  cli_add(cli, HTILS_STR("other_test"), HTILS_STR("Test option 2"), true);

  HTILS_TEST_ASSERT(da_len(cli->options) == 2, "Cli options is not 2.");
  HTILS_TEST_ASSERT(cli->options[0]->name, "Option name is null.");
  HTILS_TEST_ASSERT(cli->options[0]->name->len > 0, "Option name is empty.");
  HTILS_TEST_ASSERT(stringcmp(HTILS_STR("test"), cli->options[0]->name),
                    "Option name doesn't match.");
  HTILS_TEST_ASSERT(cli->options[0]->desc, "Option desc is null.");
  HTILS_TEST_ASSERT(cli->options[0]->desc->len > 0, "Option desc is empty.");
  HTILS_TEST_ASSERT(stringcmp(HTILS_STR("Test option"), cli->options[0]->desc),
                    "Option desc doesn't match.");
  HTILS_TEST_ASSERT(cli->options[0]->cli_short, "Option cli_short is null.");
  HTILS_TEST_ASSERT(cli->options[0]->cli_short->len > 0,
                    "Option cli_short is empty.");
  HTILS_TEST_ASSERT(cli->options[0]->cli_short_short == 't',
                    "Option cli_short_short doesn't match.");
  HTILS_TEST_ASSERT(cli->options[0]->has_arg == false,
                    "Option has_arg doesn't match.");

  HTILS_TEST_ASSERT(cli->options[1]->name, "Option name is null.");
  HTILS_TEST_ASSERT(cli->options[1]->name->len > 0, "Option name is empty.");
  HTILS_TEST_ASSERT(stringcmp(HTILS_STR("other_test"), cli->options[1]->name),
                    "Option name doesn't match.");
  HTILS_TEST_ASSERT(cli->options[1]->desc, "Option desc is null.");
  HTILS_TEST_ASSERT(cli->options[1]->desc->len > 0, "Option desc is empty.");
  HTILS_TEST_ASSERT(
      stringcmp(HTILS_STR("Test option 2"), cli->options[1]->desc),
      "Option desc doesn't match.");
  HTILS_TEST_ASSERT(cli->options[1]->cli_short,
                    "Option short cli arg is null.");
  HTILS_TEST_ASSERT(cli->options[1]->cli_short->len > 0,
                    "Option short cli arg is empty.");
  HTILS_TEST_ASSERT(cli->options[1]->cli_short_short == 'o',
                    "Option short cli arg doesn't match.");
  HTILS_TEST_ASSERT(cli->options[1]->has_arg == true,
                    "Option has_arg doesn't match.");

  i16 opt;
  while ((opt = parse_cli(cli)) != -1) {
    switch (opt) {
    case 't':
      break;
    case 'o':
      break;
    case '?':
      break;
    default:
      HTILS_TEST_ASSERT(false, "Unexpected option.");
    }
  }

  return HTILS_TEST_PASS;
}

HTILS_TEST(parse_cli_short_whole) {
  cstr *argv[3] = {"test", "-ot", "value"};
  htils_cli_t *cli =
      cli_new(arena, 3, argv, HTILS_STR("Test cli"), HTILS_STR("Test desc"));

  cli_add(cli, HTILS_STR("test"), HTILS_STR("Test option"), false);
  cli_add(cli, HTILS_STR("other_test"), HTILS_STR("Test option 2"), true);

  HTILS_TEST_ASSERT_EQ(parse_cli(cli), (i16)'o');
  HTILS_TEST_ASSERT(strcmp(cli->optarg, "value") == 0,
                    "The option argument doesn't match.");
  HTILS_TEST_ASSERT_EQ(parse_cli(cli), (i16)-1);

  cstr *missing_argv[2] = {"test", "-ot"};
  htils_cli_t *missing_cli = cli_new(
      arena, 2, missing_argv, HTILS_STR("Test cli"), HTILS_STR("Test desc"));

  cli_add(missing_cli, HTILS_STR("other_test"), HTILS_STR("Test option"), true);

  HTILS_TEST_ASSERT_EQ(parse_cli(missing_cli), (i16)':');
  HTILS_TEST_ASSERT_EQ(missing_cli->optopt, (i16)'o');

  cstr *single_argv[2] = {"test", "-g"};
  htils_cli_t *single_cli = cli_new(
      arena, 2, single_argv, HTILS_STR("Test cli"), HTILS_STR("Test desc"));

  cli_add(single_cli, HTILS_STR("grow"), HTILS_STR("Test option"), false);

  HTILS_TEST_ASSERT_EQ(parse_cli(single_cli), (i16)'g');

  return HTILS_TEST_PASS;
}

static u64 test_usage_calls = 0;

/**
 * @brief Counts usage prints in the cli tests instead of printing them.
 */
static void test_usage(htils_cli_t *cli, cstr **argv) {
  (void)cli;
  (void)argv;
  test_usage_calls++;
}

HTILS_TEST(cli_help) {
  cstr *argv[2] = {"test", "-h"};
  htils_cli_t *cli =
      cli_new(arena, 2, argv, HTILS_STR("Test cli"), HTILS_STR("Test desc"));

  cli->usage = test_usage;
  cli->footer = HTILS_STR("Test footer");
  test_usage_calls = 0;

  HTILS_TEST_ASSERT_EQ(parse_cli(cli), (i16)-1);
  HTILS_TEST_ASSERT_EQ(test_usage_calls, (u64)1);

  cstr *long_argv[2] = {"test", "--help"};
  htils_cli_t *long_cli = cli_new(arena, 2, long_argv, HTILS_STR("Test cli"),
                                  HTILS_STR("Test desc"));

  long_cli->usage = test_usage;
  test_usage_calls = 0;

  HTILS_TEST_ASSERT_EQ(parse_cli(long_cli), (i16)-1);
  HTILS_TEST_ASSERT_EQ(test_usage_calls, (u64)1);

  cstr *host_argv[2] = {"test", "-h"};
  htils_cli_t *host_cli = cli_new(arena, 2, host_argv, HTILS_STR("Test cli"),
                                  HTILS_STR("Test desc"));

  host_cli->usage = test_usage;
  test_usage_calls = 0;

  cli_add(host_cli, HTILS_STR("host"), HTILS_STR("Host option"), false);

  HTILS_TEST_ASSERT_EQ(parse_cli(host_cli), (i16)'h');
  HTILS_TEST_ASSERT_EQ(test_usage_calls, (u64)0);

  return HTILS_TEST_PASS;
}

static i32 test_i32_cmp(const void *a, const void *b) {
  i32 left = *(const i32 *)a;
  i32 right = *(const i32 *)b;
  return (left > right) - (left < right);
}

typedef struct {
  i32 key;
  i32 seq;
} test_pair_t;

static i32 test_pair_cmp(const void *a, const void *b) {
  i32 left = ((const test_pair_t *)a)->key;
  i32 right = ((const test_pair_t *)b)->key;
  return (left > right) - (left < right);
}

HTILS_TEST(sort_patterns) {
  i32 ascending[] = {1, 2, 3, 4, 5, 6};
  i32 descending[] = {6, 5, 4, 3, 2, 1};
  i32 equal[] = {4, 4, 4, 4, 4};
  i32 duplicates[] = {3, 1, 2, 1, 3, 3, 2, 0};
  i32 organ[] = {1, 2, 3, 4, 5, 4, 3, 2, 1};
  i32 *none = null;

  sort_unstable(ascending, 6, sizeof(i32), test_i32_cmp);
  sort_unstable(descending, 6, sizeof(i32), test_i32_cmp);
  sort_unstable(equal, 5, sizeof(i32), test_i32_cmp);
  sort_unstable(duplicates, 8, sizeof(i32), test_i32_cmp);
  sort_unstable(organ, 9, sizeof(i32), test_i32_cmp);
  sort_unstable(none, 0, sizeof(i32), test_i32_cmp);
  da_sort(none, test_i32_cmp);
  da_sort_stable(arena, none, test_i32_cmp);

  for (u64 i = 1; i < 6; i++)
    HTILS_TEST_ASSERT(ascending[i - 1] <= ascending[i] &&
                          descending[i - 1] <= descending[i],
                      "Sorted and reversed input did not sort.");
  for (u64 i = 1; i < 5; i++)
    HTILS_TEST_ASSERT(equal[i - 1] == equal[i], "Equal input changed.");
  for (u64 i = 1; i < 8; i++)
    HTILS_TEST_ASSERT(duplicates[i - 1] <= duplicates[i],
                      "Duplicate-heavy input did not sort.");
  for (u64 i = 1; i < 9; i++)
    HTILS_TEST_ASSERT(organ[i - 1] <= organ[i], "Pipe organ did not sort.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(sort_stable_patterns) {
  i32 ascending[] = {1, 2, 3, 4, 5, 6};
  i32 descending[] = {6, 5, 4, 3, 2, 1};
  i32 equal[] = {4, 4, 4, 4, 4};
  i32 duplicates[] = {3, 1, 2, 1, 3, 3, 2, 0};
  i32 organ[] = {1, 2, 3, 4, 5, 4, 3, 2, 1};

  sort_stable(arena, ascending, 6, sizeof(i32), test_i32_cmp);
  sort_stable(arena, descending, 6, sizeof(i32), test_i32_cmp);
  sort_stable(arena, equal, 5, sizeof(i32), test_i32_cmp);
  sort_stable(arena, duplicates, 8, sizeof(i32), test_i32_cmp);
  sort_stable(arena, organ, 9, sizeof(i32), test_i32_cmp);

  for (u64 i = 1; i < 6; i++)
    HTILS_TEST_ASSERT(ascending[i - 1] <= ascending[i] &&
                          descending[i - 1] <= descending[i],
                      "Sorted and reversed input did not sort.");
  for (u64 i = 1; i < 5; i++)
    HTILS_TEST_ASSERT(equal[i - 1] == equal[i], "Equal input changed.");
  for (u64 i = 1; i < 8; i++)
    HTILS_TEST_ASSERT(duplicates[i - 1] <= duplicates[i],
                      "Duplicate-heavy input did not sort.");
  for (u64 i = 1; i < 9; i++)
    HTILS_TEST_ASSERT(organ[i - 1] <= organ[i], "Pipe organ did not sort.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(sort_random_matches_qsort) {
  const u64 n = 10000;
  i32 *reference = arena_alloc(arena, i32, n);
  i32 *expected = arena_alloc(arena, i32, n);
  i32 *items = null;
  da_new(arena, items, n);

  srand(1234);
  for (u64 i = 0; i < n; i++) {
    i32 value = (i32)(rand() % 20001) - 10000;
    reference[i] = value;
    expected[i] = value;
    da_append(arena, items, value);
  }

  qsort(reference, n, sizeof(i32), test_i32_cmp);

  sort_unstable(items, n, sizeof(i32), test_i32_cmp);
  HTILS_TEST_ASSERT(memcmp(items, reference, n * sizeof(i32)) == 0,
                    "Unstable sort does not match qsort.");

  for (u64 i = 0; i < n; i++)
    items[i] = expected[i];
  sort_stable(arena, items, n, sizeof(i32), test_i32_cmp);
  HTILS_TEST_ASSERT(memcmp(items, reference, n * sizeof(i32)) == 0,
                    "Stable sort does not match qsort.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(sort_stable_keyed) {
  const u64 n = 2000;
  test_pair_t *pairs = null;
  da_new(arena, pairs, n);

  srand(99);
  for (u64 i = 0; i < n; i++) {
    test_pair_t pair = {.key = (i32)(rand() % 8), .seq = (i32)i};
    da_append(arena, pairs, pair);
  }

  sort_stable(arena, pairs, n, sizeof(test_pair_t), test_pair_cmp);

  for (u64 i = 1; i < n; i++) {
    HTILS_TEST_ASSERT(pairs[i - 1].key <= pairs[i].key,
                      "Stable sort is not ordered.");
    if (pairs[i - 1].key == pairs[i].key)
      HTILS_TEST_ASSERT(pairs[i - 1].seq < pairs[i].seq,
                        "Equal keys lost their order.");
  }

  return HTILS_TEST_PASS;
}

HTILS_TEST(stringcmpl_ordering) {
  string *apple = HTILS_STR("apple");
  string *apples = HTILS_STR("apples");
  string *banana = HTILS_STR("banana");
  string empty = {.base = (u8 *)"", .len = 0};

  HTILS_TEST_ASSERT(stringcmpl(apple, apples) < 0,
                    "A prefix must sort before the longer string.");
  HTILS_TEST_ASSERT(stringcmpl(apple, banana) < 0,
                    "Lexicographic order is wrong.");
  HTILS_TEST_ASSERT(stringcmpl(banana, apple) > 0,
                    "Lexicographic order is not antisymmetric.");
  HTILS_TEST_ASSERT(stringcmpl(apple, apple) == 0,
                    "A string must equal itself.");
  HTILS_TEST_ASSERT(stringcmpl(&empty, apple) < 0,
                    "An empty string must sort first.");
  HTILS_TEST_ASSERT(stringcmpl(&empty, &empty) == 0,
                    "Two empty strings must compare equal.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(string_darray_sort) {
  string **items = null;
  da_new(arena, items, 4);

  da_append(arena, items, HTILS_STR("pear"));
  da_append(arena, items, HTILS_STR("apple"));
  da_append(arena, items, HTILS_STR("banana"));
  da_append(arena, items, HTILS_STR("apple"));

  string_darray_sort(items);

  cstr *expected[] = {"apple", "apple", "banana", "pear"};
  for (u64 i = 0; i < 4; i++) {
    string want = {.base = (u8 *)expected[i], .len = strlen(expected[i])};
    HTILS_TEST_ASSERT(stringcmpl(items[i], &want) == 0,
                      "String darray is not sorted.");
  }

  return HTILS_TEST_PASS;
}

static b32 test_near(f32 actual, f32 expected) {
  return fabsf(actual - expected) < 1e-5f;
}

static b32 test_vec3_near(vec3 actual, vec3 expected) {
  return test_near(actual.x, expected.x) && test_near(actual.y, expected.y) &&
         test_near(actual.z, expected.z);
}

HTILS_TEST(math_scalars) {
  HTILS_TEST_ASSERT(f32_clamp(-1.0f, 0.0f, 10.0f) == 0.0f,
                    "Clamp did not raise.");
  HTILS_TEST_ASSERT(f32_clamp(5.0f, 0.0f, 10.0f) == 5.0f,
                    "Clamp moved a value inside the range.");
  HTILS_TEST_ASSERT(f32_clamp(11.0f, 0.0f, 10.0f) == 10.0f,
                    "Clamp did not lower.");
  HTILS_TEST_ASSERT(f32_lerp(0.0f, 10.0f, 0.25f) == 2.5f,
                    "Lerp is not linear.");
  HTILS_TEST_ASSERT(test_near(f32_degrees(f32_radians(180.0f)), 180.0f),
                    "Degrees and radians do not round trip.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(math_vectors) {
  vec2 a = {1.0f, 2.0f};
  vec2 b = {3.0f, 4.0f};
  vec2 sum = vec2_add(a, b);
  HTILS_TEST_ASSERT(sum.x == 4.0f && sum.y == 6.0f, "Vec2 add is wrong.");
  HTILS_TEST_ASSERT(vec2_dot(a, b) == 11.0f, "Vec2 dot is wrong.");
  HTILS_TEST_ASSERT(vec2_scale(a, 2.0f).y == 4.0f, "Vec2 scale is wrong.");

  vec3 x = {1.0f, 0.0f, 0.0f};
  vec3 y = {0.0f, 1.0f, 0.0f};
  HTILS_TEST_ASSERT(test_vec3_near(vec3_cross(x, y), (vec3){0.0f, 0.0f, 1.0f}),
                    "Cross product is not right handed.");
  HTILS_TEST_ASSERT(vec3_length((vec3){3.0f, 4.0f, 0.0f}) == 5.0f,
                    "Vec3 length is wrong.");
  HTILS_TEST_ASSERT(
      test_near(vec3_length(vec3_normalize((vec3){1.0f, 2.0f, 2.0f})), 1.0f),
      "Vec3 normalize did not produce a unit vector.");
  HTILS_TEST_ASSERT(test_vec3_near(vec3_normalize((vec3){0.0f, 0.0f, 0.0f}),
                                   (vec3){0.0f, 0.0f, 0.0f}),
                    "Vec3 normalize did not leave a zero vector alone.");

  vec4 c = {1.0f, 2.0f, 3.0f, 4.0f};
  HTILS_TEST_ASSERT(vec4_dot(c, c) == 30.0f, "Vec4 dot is wrong.");
  HTILS_TEST_ASSERT(vec4_length((vec4){0.0f, 3.0f, 4.0f, 0.0f}) == 5.0f,
                    "Vec4 length is wrong.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(math_matrices) {
  mat4 identity = mat4_identity();
  mat4 product = mat4_mul(identity, identity);
  HTILS_TEST_ASSERT(product.m[0] == 1.0f && product.m[5] == 1.0f &&
                        product.m[10] == 1.0f && product.m[15] == 1.0f,
                    "Identity times identity is not the identity.");

  vec3 moved = mat4_mul_point(mat4_translate((vec3){1.0f, 2.0f, 3.0f}),
                              (vec3){0.0f, 0.0f, 0.0f});
  HTILS_TEST_ASSERT(test_vec3_near(moved, (vec3){1.0f, 2.0f, 3.0f}),
                    "Translation did not move the origin.");

  mat4 scale_then_move = mat4_mul(mat4_translate((vec3){1.0f, 0.0f, 0.0f}),
                                  mat4_scale((vec3){2.0f, 2.0f, 2.0f}));
  HTILS_TEST_ASSERT(
      test_vec3_near(mat4_mul_point(scale_then_move, (vec3){1.0f, 0.0f, 0.0f}),
                     (vec3){3.0f, 0.0f, 0.0f}),
      "Matrix multiplication applies the right hand side first.");

  mat4 quarter = mat4_rotate(f32_radians(90.0f), (vec3){0.0f, 0.0f, 1.0f});
  HTILS_TEST_ASSERT(
      test_vec3_near(mat4_mul_point(quarter, (vec3){1.0f, 0.0f, 0.0f}),
                     (vec3){0.0f, 1.0f, 0.0f}),
      "Rotation by 90 degrees around z is wrong.");

  mat4 projection = mat4_perspective(f32_radians(60.0f), 1.5f, 1.0f, 100.0f);
  vec4 near_point = mat4_mul_vec4(projection, (vec4){0.0f, 0.0f, -1.0f, 1.0f});
  vec4 far_point = mat4_mul_vec4(projection, (vec4){0.0f, 0.0f, -100.0f, 1.0f});
  HTILS_TEST_ASSERT(test_near(near_point.z / near_point.w, -1.0f),
                    "Perspective did not map the near plane to -1.");
  HTILS_TEST_ASSERT(test_near(far_point.z / far_point.w, 1.0f),
                    "Perspective did not map the far plane to 1.");

  mat4 ortho = mat4_ortho(-1.0f, 1.0f, -1.0f, 1.0f, 1.0f, 100.0f);
  HTILS_TEST_ASSERT(
      test_near(mat4_mul_point(ortho, (vec3){-1.0f, 1.0f, -1.0f}).x, -1.0f),
      "Ortho did not map the left edge to -1.");
  HTILS_TEST_ASSERT(
      test_near(mat4_mul_point(ortho, (vec3){1.0f, -1.0f, -100.0f}).z, 1.0f),
      "Ortho did not map the far plane to 1.");

  mat4 combined = mat4_mul(
      mat4_translate((vec3){3.0f, -2.0f, 5.0f}),
      mat4_mul(mat4_rotate(f32_radians(30.0f), (vec3){0.0f, 1.0f, 0.0f}),
               mat4_scale((vec3){2.0f, 2.0f, 2.0f})));
  mat4 back = mat4_mul(combined, mat4_inverse(combined));
  HTILS_TEST_ASSERT(
      test_near(back.m[0], 1.0f) && test_near(back.m[5], 1.0f) &&
          test_near(back.m[10], 1.0f) && test_near(back.m[12], 0.0f) &&
          test_near(back.m[13], 0.0f) && test_near(back.m[14], 0.0f),
      "A matrix times its inverse is not the identity.");

  mat4 singular = mat4_inverse((mat4){.m = {0}});
  HTILS_TEST_ASSERT(test_near(singular.m[0], 1.0f),
                    "The inverse of a singular matrix is not the identity.");

  vec3 seen = mat4_mul_point(mat4_look_at((vec3){0.0f, 0.0f, 5.0f},
                                          (vec3){0.0f, 0.0f, 0.0f},
                                          (vec3){0.0f, 1.0f, 0.0f}),
                             (vec3){0.0f, 0.0f, 0.0f});
  HTILS_TEST_ASSERT(test_vec3_near(seen, (vec3){0.0f, 0.0f, -5.0f}),
                    "Look at does not place the target five units ahead.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(math_quat) {
  quat turn = quat_axis_angle(f32_radians(90.0f), (vec3){0.0f, 0.0f, 1.0f});
  HTILS_TEST_ASSERT(
      test_vec3_near(quat_rotate_vec3(turn, (vec3){1.0f, 0.0f, 0.0f}),
                     (vec3){0.0f, 1.0f, 0.0f}),
      "Quaternion rotation by 90 degrees around z is wrong.");

  mat4 from_quat = quat_to_mat4(turn);
  mat4 from_angle = mat4_rotate(f32_radians(90.0f), (vec3){0.0f, 0.0f, 1.0f});
  HTILS_TEST_ASSERT(test_near(from_quat.m[0], from_angle.m[0]) &&
                        test_near(from_quat.m[1], from_angle.m[1]) &&
                        test_near(from_quat.m[4], from_angle.m[4]) &&
                        test_near(from_quat.m[5], from_angle.m[5]),
                    "Quaternion and axis angle matrices disagree.");

  quat composed = quat_mul(turn, quat_identity());
  HTILS_TEST_ASSERT(test_near(composed.w, turn.w) &&
                        test_near(composed.z, turn.z),
                    "Multiplying by the identity changed the rotation.");

  quat scaled = (quat){0.0f, 0.0f, 2.0f, 2.0f};
  HTILS_TEST_ASSERT(test_near(quat_normalize(scaled).w, 0.70710678f),
                    "Quaternion normalize is wrong.");
  HTILS_TEST_ASSERT(quat_normalize((quat){0}).w == 1.0f,
                    "A zero quaternion did not become the identity.");

  return HTILS_TEST_PASS;
}

static json_value_t *test_json_parse(arena_t *arena, const cstr *text,
                                     json_error_t *err) {
  string input = {.base = (u8 *)text, .len = (u64)strlen(text)};
  return json_parse(arena, &input, err);
}

static const string *test_json_key(const cstr *text) {
  static string key;
  key = string_slice_from_cstr((u8 *)text, (u64)strlen(text));
  return &key;
}

static b32 test_json_written(arena_t *arena, const json_value_t *value,
                             const cstr *expected) {
  string_builder_t *sb = sb_new(arena, 32);
  if (!json_write(sb, value))
    return false;
  return strcmp(string_to_cstr(sb->str), expected) == 0;
}

HTILS_TEST(json_parse_scalars) {
  json_error_t err = {0};
  json_value_t *value = test_json_parse(arena, "null", &err);
  HTILS_TEST_ASSERT(value && value->type == JSON_NULL,
                    "null did not parse as JSON_NULL.");
  HTILS_TEST_ASSERT(err.message == null && err.offset == 0 && err.line == 0 &&
                        err.column == 0,
                    "Parse success did not clear the error.");

  value = test_json_parse(arena, " \t\r\n true \n", &err);
  HTILS_TEST_ASSERT(value && value->type == JSON_BOOL && value->as.boolean,
                    "true did not parse as true.");

  value = test_json_parse(arena, "false", &err);
  HTILS_TEST_ASSERT(value && value->type == JSON_BOOL && !value->as.boolean,
                    "false did not parse as false.");

  value = test_json_parse(arena, "0", &err);
  HTILS_TEST_ASSERT(value && value->type == JSON_INT && value->as.integer == 0,
                    "0 did not parse as integer zero.");

  value = test_json_parse(arena, "42", &err);
  HTILS_TEST_ASSERT(value && value->type == JSON_INT && value->as.integer == 42,
                    "42 did not parse as signed integer.");

  value = test_json_parse(arena, "-17", &err);
  HTILS_TEST_ASSERT(value && value->type == JSON_INT &&
                        value->as.integer == -17,
                    "-17 did not parse as signed integer.");

  value = test_json_parse(arena, "9223372036854775807", &err);
  HTILS_TEST_ASSERT(value && value->type == JSON_INT &&
                        value->as.integer == INT64_MAX,
                    "INT64_MAX did not parse as signed integer.");

  value = test_json_parse(arena, "-9223372036854775808", &err);
  HTILS_TEST_ASSERT(value && value->type == JSON_INT &&
                        value->as.integer == INT64_MIN,
                    "INT64_MIN did not parse as signed integer.");

  value = test_json_parse(arena, "18446744073709551615", &err);
  HTILS_TEST_ASSERT(value && value->type == JSON_UINT &&
                        value->as.uinteger == UINT64_MAX,
                    "UINT64_MAX did not parse as unsigned integer.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(json_parse_reals) {
  json_error_t err = {0};
  json_value_t *value = test_json_parse(arena, "1.5", &err);
  HTILS_TEST_ASSERT(value && value->type == JSON_REAL && value->as.real == 1.5,
                    "1.5 did not parse as real.");

  value = test_json_parse(arena, "-0.25", &err);
  HTILS_TEST_ASSERT(value && value->type == JSON_REAL &&
                        value->as.real == -0.25,
                    "-0.25 did not parse as real.");

  value = test_json_parse(arena, "1e3", &err);
  HTILS_TEST_ASSERT(value && value->type == JSON_REAL &&
                        value->as.real == 1000.0,
                    "1e3 did not parse as real.");

  value = test_json_parse(arena, "6.022e23", &err);
  HTILS_TEST_ASSERT(value && value->type == JSON_REAL &&
                        value->as.real == 6.022e23,
                    "6.022e23 did not parse as real.");

  value = test_json_parse(arena, "18446744073709551616", &err);
  HTILS_TEST_ASSERT(value && value->type == JSON_REAL &&
                        value->as.real == 18446744073709551616.0,
                    "Overflowing integer did not become a real.");

  value = test_json_parse(arena, "1e400", &err);
  HTILS_TEST_ASSERT(value == null && err.message != null,
                    "Out of range number was accepted.");

  value = test_json_parse(arena, "1.", &err);
  HTILS_TEST_ASSERT(value == null && err.message != null,
                    "Number with empty fraction was accepted.");

  value = test_json_parse(arena, "01", &err);
  HTILS_TEST_ASSERT(value == null && err.message != null,
                    "Number with leading zero was accepted.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(json_parse_strings) {
  json_error_t err = {0};
  json_value_t *value = test_json_parse(arena, "\"\"", &err);
  HTILS_TEST_ASSERT(value && value->type == JSON_STRING &&
                        value->as.string.len == 0,
                    "Empty string did not parse.");

  value = test_json_parse(arena, "\"hello\"", &err);
  HTILS_TEST_ASSERT(value && value->type == JSON_STRING &&
                        value->as.string.len == 5 &&
                        memcmp(value->as.string.base, "hello", 5) == 0,
                    "Plain string did not parse.");

  value = test_json_parse(arena, "\"a\\nb\\t\\\"\\\\\\/\"", &err);
  HTILS_TEST_ASSERT(value && value->type == JSON_STRING &&
                        value->as.string.len == 7 &&
                        memcmp(value->as.string.base, "a\nb\t\"\\/", 7) == 0,
                    "Simple escapes did not decode.");

  value =
      test_json_parse(arena, "\"\\u0041\\u00e9\\u4e2d\\ud83d\\ude00\"", &err);
  const cstr expected[] = "A\xc3\xa9\xe4\xb8\xad\xf0\x9f\x98\x80";
  HTILS_TEST_ASSERT(
      value && value->type == JSON_STRING &&
          value->as.string.len == sizeof expected - 1u &&
          memcmp(value->as.string.base, expected, sizeof expected - 1u) == 0,
      "Unicode escapes did not decode to UTF-8.");

  value = test_json_parse(arena, "\"caf\xc3\xa9\"", &err);
  HTILS_TEST_ASSERT(value && value->type == JSON_STRING &&
                        value->as.string.len == 5 &&
                        memcmp(value->as.string.base, "caf\xc3\xa9", 5) == 0,
                    "Raw UTF-8 string did not pass through.");

  value = test_json_parse(arena, "\"bad\nstring\"", &err);
  HTILS_TEST_ASSERT(value == null && err.message != null,
                    "Raw control character in string was accepted.");

  value = test_json_parse(arena, "\"\\x\"", &err);
  HTILS_TEST_ASSERT(value == null && err.message != null,
                    "Invalid escape was accepted.");

  value = test_json_parse(arena, "\"\\ud800\"", &err);
  HTILS_TEST_ASSERT(value == null && err.message != null,
                    "Lone high surrogate was accepted.");

  value = test_json_parse(arena, "\"\\udc00\"", &err);
  HTILS_TEST_ASSERT(value == null && err.message != null,
                    "Lone low surrogate was accepted.");

  value = test_json_parse(arena, "\"\xc0\xaf\"", &err);
  HTILS_TEST_ASSERT(value == null && err.message != null,
                    "Overlong UTF-8 was accepted.");

  value = test_json_parse(arena, "\"unterminated", &err);
  HTILS_TEST_ASSERT(value == null && err.message != null,
                    "Unterminated string was accepted.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(json_parse_containers) {
  json_error_t err = {0};
  json_value_t *value = test_json_parse(arena, "[]", &err);
  HTILS_TEST_ASSERT(value && value->type == JSON_ARRAY &&
                        value->as.array.len == 0 &&
                        value->as.array.items == null,
                    "Empty array did not parse.");

  value = test_json_parse(arena, "[1,2,3]", &err);
  HTILS_TEST_ASSERT(value && value->type == JSON_ARRAY &&
                        value->as.array.len == 3,
                    "Array did not parse.");
  const json_value_t *item = json_array_get(value, 1);
  HTILS_TEST_ASSERT(item && item->type == JSON_INT && item->as.integer == 2,
                    "Array element lookup failed.");
  HTILS_TEST_ASSERT(json_array_get(value, 3) == null,
                    "Out of range array lookup did not return null.");

  value =
      test_json_parse(arena, "{\"a\":[true,null,\"x\"],\"b\":{\"c\":2}}", &err);
  HTILS_TEST_ASSERT(value && value->type == JSON_OBJECT &&
                        value->as.object.len == 2,
                    "Nested object did not parse.");
  const json_value_t *a = json_object_get(value, test_json_key("a"));
  HTILS_TEST_ASSERT(a && a->type == JSON_ARRAY && a->as.array.len == 3,
                    "Object key a lookup failed.");
  const json_value_t *b = json_object_get(value, test_json_key("b"));
  HTILS_TEST_ASSERT(b && b->type == JSON_OBJECT, "Object key b lookup failed.");
  const json_value_t *c = json_object_get(b, test_json_key("c"));
  HTILS_TEST_ASSERT(c && c->type == JSON_INT && c->as.integer == 2,
                    "Nested object lookup failed.");
  HTILS_TEST_ASSERT(json_object_get(value, test_json_key("missing")) == null,
                    "Missing key did not return null.");
  HTILS_TEST_ASSERT(json_object_get(a, test_json_key("a")) == null,
                    "Object lookup on an array did not return null.");

  value = test_json_parse(arena, "{\"a\":1,\"a\":2,\"b\":3,\"a\":4}", &err);
  HTILS_TEST_ASSERT(value && value->as.object.len == 2,
                    "Duplicate keys were not collapsed.");
  const json_value_t *dup_a = json_object_get(value, test_json_key("a"));
  const json_value_t *dup_b = json_object_get(value, test_json_key("b"));
  HTILS_TEST_ASSERT(dup_a && dup_a->type == JSON_INT && dup_a->as.integer == 4,
                    "Last duplicate key value did not win.");
  HTILS_TEST_ASSERT(dup_b && dup_b->type == JSON_INT && dup_b->as.integer == 3,
                    "Distinct key was lost with duplicates.");
  HTILS_TEST_ASSERT(value->as.object.entries[0].key.len == 1 &&
                        value->as.object.entries[0].key.base[0] == 'a' &&
                        value->as.object.entries[1].key.base[0] == 'b',
                    "Duplicate keys did not keep first insertion order.");

  cstr big[2048];
  u64 pos = 0;
  big[pos++] = '{';
  for (u32 i = 0; i < 20; i++) {
    if (i > 0)
      big[pos++] = ',';
    pos += (u64)snprintf(big + pos, sizeof big - pos, "\"k%02u\":%u", i, i);
  }
  pos += (u64)snprintf(big + pos, sizeof big - pos, ",\"k03\":99}");
  big[pos] = '\0';
  value = test_json_parse(arena, big, &err);
  HTILS_TEST_ASSERT(value && value->type == JSON_OBJECT &&
                        value->as.object.len == 20,
                    "Large object did not parse.");
  const json_value_t *k03 = json_object_get(value, test_json_key("k03"));
  HTILS_TEST_ASSERT(k03 && k03->type == JSON_INT && k03->as.integer == 99,
                    "Hash table duplicate key lookup failed.");
  const json_value_t *k19 = json_object_get(value, test_json_key("k19"));
  HTILS_TEST_ASSERT(k19 && k19->type == JSON_INT && k19->as.integer == 19,
                    "Hash table lookup of last key failed.");
  HTILS_TEST_ASSERT(json_object_get(value, test_json_key("k20")) == null,
                    "Hash table lookup of missing key succeeded.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(json_parse_errors) {
  json_error_t err = {0};
  json_value_t *value = test_json_parse(arena, "", &err);
  HTILS_TEST_ASSERT(value == null && err.message != null && err.offset == 0 &&
                        err.line == 1 && err.column == 1,
                    "Empty input error was wrong.");

  value = test_json_parse(arena, "1 2", &err);
  HTILS_TEST_ASSERT(value == null && err.message != null,
                    "Trailing content was accepted.");

  value = test_json_parse(arena, "[1,]", &err);
  HTILS_TEST_ASSERT(value == null && err.message != null,
                    "Trailing comma in array was accepted.");

  value = test_json_parse(arena, "{\"a\":1,}", &err);
  HTILS_TEST_ASSERT(value == null && err.message != null,
                    "Trailing comma in object was accepted.");

  value = test_json_parse(arena, "{\n\"a\": x}", &err);
  HTILS_TEST_ASSERT(value == null && err.message != null && err.offset == 7 &&
                        err.line == 2 && err.column == 6,
                    "Line and column were wrong.");

  value = test_json_parse(arena, "[1 2]", &err);
  HTILS_TEST_ASSERT(value == null && err.message != null,
                    "Missing array comma was accepted.");

  value = test_json_parse(arena, "\v1", &err);
  HTILS_TEST_ASSERT(value == null && err.message != null,
                    "Non-JSON whitespace was accepted.");

  value = test_json_parse(arena, "nul", &err);
  HTILS_TEST_ASSERT(value == null && err.message != null,
                    "Truncated literal was accepted.");

  string input = {.base = (u8 *)"[1,2]", .len = 5};
  value = json_parse(arena, &input, null);
  HTILS_TEST_ASSERT(value != null, "Parsing with a null error pointer failed.");

  string bad = {.base = (u8 *)"[1,]", .len = 4};
  value = json_parse(arena, &bad, null);
  HTILS_TEST_ASSERT(value == null,
                    "Invalid input with a null error pointer succeeded.");

  u64 before = temp_arena_new(arena).start_pos;
  cstr deep[1024];
  u64 pos = 0;
  deep[pos++] = '[';
  for (u32 i = 0; i < 400; i++) {
    deep[pos++] = '0';
    deep[pos++] = ',';
  }
  deep[pos] = '\0';
  string failed = {.base = (u8 *)deep, .len = pos};
  value = json_parse(arena, &failed, &err);
  HTILS_TEST_ASSERT(value == null, "Unterminated long array was accepted.");
  HTILS_TEST_ASSERT(temp_arena_new(arena).start_pos == before,
                    "Failed parse did not rewind the arena.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(json_write_basic) {
  json_error_t err = {0};
  json_value_t *value =
      test_json_parse(arena,
                      "{\"a\":[1,2.5,true,false,null],\"s\":\"hi\\n\\\"x\\\\\","
                      "\"u\":\"caf\xc3\xa9\"}",
                      &err);
  HTILS_TEST_ASSERT(value != null, "Sample document did not parse.");
  HTILS_TEST_ASSERT(
      test_json_written(arena, value,
                        "{\"a\":[1,2.5,true,false,null],"
                        "\"s\":\"hi\\n\\\"x\\\\\",\"u\":\"caf\xc3\xa9\"}"),
      "Written JSON did not match expected compact text.");

  value = test_json_parse(arena, "\"\\u0001\\b\\f\\n\\r\\t\\\"\\\\\"", &err);
  HTILS_TEST_ASSERT(value != null, "Escaped string did not parse.");
  HTILS_TEST_ASSERT(
      test_json_written(arena, value, "\"\\u0001\\b\\f\\n\\r\\t\\\"\\\\\""),
      "String escapes did not round trip.");

  value = test_json_parse(arena, "-9223372036854775808", &err);
  HTILS_TEST_ASSERT(value != null, "INT64_MIN did not parse.");
  HTILS_TEST_ASSERT(test_json_written(arena, value, "-9223372036854775808"),
                    "INT64_MIN did not write correctly.");

  value = test_json_parse(arena, "18446744073709551615", &err);
  HTILS_TEST_ASSERT(value != null, "UINT64_MAX did not parse.");
  HTILS_TEST_ASSERT(test_json_written(arena, value, "18446744073709551615"),
                    "UINT64_MAX did not write correctly.");

  value = test_json_parse(arena, "0.1", &err);
  HTILS_TEST_ASSERT(value != null, "0.1 did not parse.");
  HTILS_TEST_ASSERT(test_json_written(arena, value, "0.1"),
                    "0.1 did not write shortest round-trip text.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(json_write_failures) {
  string_builder_t *sb = sb_new(arena, 4);
  sb_append_cstr(sb, "PRE");
  u8 *old_base = sb->str->base;
  u64 old_len = sb->str->len;
  u64 old_cap = sb->cap;

  cstr bytes[32];
  memset(bytes, 'a', sizeof bytes);
  memset(&bytes[20], 0xFF, 1);
  json_value_t value = {
      .type = JSON_STRING,
      .as.string = {.base = (u8 *)bytes, .len = sizeof bytes},
  };
  HTILS_TEST_ASSERT(!json_write(sb, &value),
                    "Invalid UTF-8 string was written.");
  HTILS_TEST_ASSERT(sb->str->base == old_base && sb->str->len == old_len &&
                        sb->cap == old_cap &&
                        strcmp(string_to_cstr(sb->str), "PRE") == 0,
                    "Failed write did not restore the builder.");

  json_value_t nonfinite = {.type = JSON_REAL, .as.real = strtod("inf", null)};
  HTILS_TEST_ASSERT(!json_write(sb, &nonfinite), "Infinite real was written.");
  HTILS_TEST_ASSERT(sb->str->base == old_base && sb->str->len == old_len &&
                        sb->cap == old_cap,
                    "Non-finite write did not restore the builder.");

  json_error_t err = {0};
  json_value_t *parsed = test_json_parse(arena, "{\"a\":[1,2]}", &err);
  HTILS_TEST_ASSERT(parsed != null, "Document for builder test failed.");
  json_value_t *inner = parsed->as.object.entries[0].value->as.array.items[0];
  inner->type = JSON_STRING;
  inner->as.string.base = (u8 *)"\xff";
  inner->as.string.len = 1;
  HTILS_TEST_ASSERT(!json_write(sb, parsed),
                    "Nested invalid UTF-8 was written.");
  HTILS_TEST_ASSERT(sb->str->base == old_base && sb->str->len == old_len &&
                        sb->cap == old_cap,
                    "Nested failed write did not restore the builder.");

  return HTILS_TEST_PASS;
}

static b32 test_json_written_opts(arena_t *arena, const json_value_t *value,
                                  const json_write_options_t *options,
                                  const cstr *expected) {
  string_builder_t *sb = sb_new(arena, 32);
  if (!json_write_opts(sb, value, options))
    return false;
  return strcmp(string_to_cstr(sb->str), expected) == 0;
}

HTILS_TEST(json_write_pretty) {
  json_error_t err = {0};
  json_value_t *value = test_json_parse(
      arena, "{\"a\":[1,2,{\"b\":true}],\"e\":{},\"f\":[]}", &err);
  HTILS_TEST_ASSERT(value != null, "Pretty write sample did not parse.");

  HTILS_TEST_ASSERT(
      test_json_written_opts(arena, value, null,
                             "{\"a\":[1,2,{\"b\":true}],\"e\":{},\"f\":[]}"),
      "Null options did not write compact JSON.");
  json_write_options_t compact = {0};
  HTILS_TEST_ASSERT(
      test_json_written_opts(arena, value, &compact,
                             "{\"a\":[1,2,{\"b\":true}],\"e\":{},\"f\":[]}"),
      "Zero options did not write compact JSON.");

  json_write_options_t pretty = {.pretty = true};
  HTILS_TEST_ASSERT(
      test_json_written_opts(arena, value, &pretty,
                             "{\n  \"a\": [\n    1,\n    2,\n    {\n"
                             "      \"b\": true\n    }\n  ],\n  \"e\": {},\n"
                             "  \"f\": []\n}"),
      "Default pretty output did not match two-space indentation.");

  value = test_json_parse(arena, "{\"a\":[1]}", &err);
  HTILS_TEST_ASSERT(value != null, "Pretty write sample 2 did not parse.");
  json_write_options_t four = {.pretty = true, .indent_width = 4};
  HTILS_TEST_ASSERT(
      test_json_written_opts(arena, value, &four,
                             "{\n    \"a\": [\n        1\n    ]\n}"),
      "Four-space pretty output did not match.");

  json_write_options_t tabs = {.pretty = true, .indent_kind = JSON_INDENT_TABS};
  HTILS_TEST_ASSERT(test_json_written_opts(arena, value, &tabs,
                                           "{\n\t\"a\": [\n\t\t1\n\t]\n}"),
                    "Tab pretty output did not match.");

  value = test_json_parse(arena, "{\"a\":1}", &err);
  HTILS_TEST_ASSERT(value != null, "Pretty write sample 3 did not parse.");
  json_write_options_t crlf = {.pretty = true,
                               .newline = JSON_NEWLINE_CRLF,
                               .colon_style = JSON_COLON_TIGHT,
                               .trailing_newline = true};
  HTILS_TEST_ASSERT(
      test_json_written_opts(arena, value, &crlf, "{\r\n  \"a\":1\r\n}\r\n"),
      "CRLF tight pretty output did not match.");

  json_write_options_t final_lf = {.trailing_newline = true};
  HTILS_TEST_ASSERT(
      test_json_written_opts(arena, value, &final_lf, "{\"a\":1}\n"),
      "Compact trailing newline did not match.");

  return HTILS_TEST_PASS;
}

static json_value_t *test_json_parse_jsonc(arena_t *arena, const cstr *text,
                                           json_error_t *err) {
  string input = {.base = (u8 *)text, .len = (u64)strlen(text)};
  return json_parse_jsonc(arena, &input, err);
}

static b32 test_jsonc_written(arena_t *arena, const json_value_t *value,
                              const cstr *expected) {
  string_builder_t *sb = sb_new(arena, 32);
  if (!json_write_jsonc(sb, value))
    return false;
  return strcmp(string_to_cstr(sb->str), expected) == 0;
}

HTILS_TEST(jsonc_parse) {
  json_error_t err = {0};
  json_value_t *value = test_json_parse(arena, "// c\n1", &err);
  HTILS_TEST_ASSERT(value == null && err.message != null,
                    "Strict parse accepted a comment.");
  value = test_json_parse(arena, "'x'", &err);
  HTILS_TEST_ASSERT(value == null && err.message != null,
                    "Strict parse accepted a single-quoted string.");

  const cstr input[] = "// lead\n{\n // note a\n 'a': 'it\\'s \"ok\"',\n"
                       " \"b\": [1, /* mid */ 2],\n 'c': { /* empty */ }\n"
                       "} // end\n";
  value = test_json_parse_jsonc(arena, input, &err);
  HTILS_TEST_ASSERT(value != null && value->type == JSON_OBJECT &&
                        value->as.object.len == 3,
                    "JSONC document did not parse.");
  HTILS_TEST_ASSERT(err.message == null, "JSONC success left an error.");

  HTILS_TEST_ASSERT(
      value->comments && value->comments->leading.len == 1 &&
          value->comments->leading.items[0].kind == JSON_COMMENT_LINE &&
          value->comments->leading.items[0].text.len == 5 &&
          memcmp(value->comments->leading.items[0].text.base, " lead", 5) == 0,
      "Root leading comment was not attached.");
  HTILS_TEST_ASSERT(
      value->comments->trailing.len == 1 &&
          value->comments->trailing.items[0].kind == JSON_COMMENT_LINE &&
          memcmp(value->comments->trailing.items[0].text.base, " end", 4) == 0,
      "Root trailing comment was not attached.");

  const json_value_t *a = json_object_get(value, test_json_key("a"));
  const cstr decoded[] = "it's \"ok\"";
  HTILS_TEST_ASSERT(
      a && a->type == JSON_STRING && a->as.string.len == sizeof decoded - 1u &&
          memcmp(a->as.string.base, decoded, sizeof decoded - 1u) == 0,
      "Single-quoted string did not decode.");
  HTILS_TEST_ASSERT(
      a->comments && a->comments->leading.len == 1 &&
          a->comments->leading.items[0].kind == JSON_COMMENT_LINE &&
          memcmp(a->comments->leading.items[0].text.base, " note a", 7) == 0,
      "Object key comment was not attached to the value.");

  const json_value_t *b = json_object_get(value, test_json_key("b"));
  HTILS_TEST_ASSERT(b && b->type == JSON_ARRAY && b->as.array.len == 2,
                    "Array value did not parse.");
  const json_value_t *item = json_array_get(b, 1);
  HTILS_TEST_ASSERT(
      item && item->type == JSON_INT && item->as.integer == 2 &&
          item->comments && item->comments->leading.len == 1 &&
          item->comments->leading.items[0].kind == JSON_COMMENT_BLOCK &&
          memcmp(item->comments->leading.items[0].text.base, " mid ", 5) == 0,
      "Array element comment was not attached.");

  const json_value_t *c = json_object_get(value, test_json_key("c"));
  HTILS_TEST_ASSERT(
      c && c->type == JSON_OBJECT && c->as.object.len == 0 && c->comments &&
          c->comments->inner.len == 1 &&
          c->comments->inner.items[0].kind == JSON_COMMENT_BLOCK &&
          memcmp(c->comments->inner.items[0].text.base, " empty ", 7) == 0,
      "Empty container comment was not attached inside.");

  value = test_json_parse_jsonc(arena, "/* a */ // b\n 1", &err);
  HTILS_TEST_ASSERT(
      value && value->comments && value->comments->leading.len == 2 &&
          value->comments->leading.items[0].kind == JSON_COMMENT_BLOCK &&
          value->comments->leading.items[1].kind == JSON_COMMENT_LINE,
      "Multiple leading comments were not kept in order.");
  HTILS_TEST_ASSERT(test_jsonc_written(arena, value, "/* a */// b\n1"),
                    "Leading comments wrote wrong text.");

  value = test_json_parse_jsonc(arena, "/* x", &err);
  HTILS_TEST_ASSERT(value == null && err.message != null && err.offset == 0,
                    "Unterminated block comment was accepted.");
  value = test_json_parse_jsonc(arena, "[1, /* c */ ]", &err);
  HTILS_TEST_ASSERT(value == null && err.message != null,
                    "JSONC accepted a trailing comma.");
  value = test_json_parse_jsonc(arena, "'\\x'", &err);
  HTILS_TEST_ASSERT(value == null && err.message != null,
                    "Invalid escape in a single-quoted string was accepted.");
  value = test_json_parse_jsonc(arena, "'bad\n'", &err);
  HTILS_TEST_ASSERT(value == null && err.message != null,
                    "Control byte in a single-quoted string was accepted.");
  value = test_json_parse_jsonc(arena, "\"\\'\"", &err);
  HTILS_TEST_ASSERT(
      value == null && err.message != null,
      "Single quote escape in a double-quoted string was accepted.");
  value = test_json_parse_jsonc(arena, "/ 1", &err);
  HTILS_TEST_ASSERT(value == null && err.message != null,
                    "A lone slash was accepted as whitespace.");

  return HTILS_TEST_PASS;
}

static json_value_t *test_json_parse_big(arena_t *arena, const cstr *text,
                                         json_error_t *err) {
  string input = {.base = (u8 *)text, .len = (u64)strlen(text)};
  return json_parse_big(arena, &input, err);
}

HTILS_TEST(json_big_numbers) {
  json_error_t err = {0};
  const cstr huge[] = "123456789012345678901234567890";
  json_value_t *value = test_json_parse_big(arena, huge, &err);
  HTILS_TEST_ASSERT(value && value->type == JSON_BIG &&
                        value->as.big.len == sizeof huge - 1u &&
                        memcmp(value->as.big.base, huge, sizeof huge - 1u) == 0,
                    "Huge integer was not preserved as JSON_BIG.");
  HTILS_TEST_ASSERT(err.message == null, "Big-number success left an error.");

  const cstr negative[] = "-9223372036854775809";
  value = test_json_parse_big(arena, negative, &err);
  HTILS_TEST_ASSERT(
      value && value->type == JSON_BIG &&
          value->as.big.len == sizeof negative - 1u &&
          memcmp(value->as.big.base, negative, sizeof negative - 1u) == 0,
      "Negative integer outside i64 was not preserved as JSON_BIG.");

  value = test_json_parse_big(arena, "18446744073709551615", &err);
  HTILS_TEST_ASSERT(value && value->type == JSON_UINT &&
                        value->as.uinteger == UINT64_MAX,
                    "UINT64_MAX changed type in big-number mode.");

  value = test_json_parse_big(arena, "-9223372036854775808", &err);
  HTILS_TEST_ASSERT(value && value->type == JSON_INT &&
                        value->as.integer == INT64_MIN,
                    "INT64_MIN changed type in big-number mode.");

  value = test_json_parse_big(arena, "0.1", &err);
  HTILS_TEST_ASSERT(value && value->type == JSON_REAL && value->as.real == 0.1,
                    "Finite real changed type in big-number mode.");

  const cstr out_of_range[] = "1e400";
  value = test_json_parse(arena, out_of_range, &err);
  HTILS_TEST_ASSERT(value == null && err.message != null,
                    "Strict parse accepted an out-of-range real.");
  value = test_json_parse_big(arena, out_of_range, &err);
  HTILS_TEST_ASSERT(value && value->type == JSON_BIG &&
                        value->as.big.len == sizeof out_of_range - 1u &&
                        memcmp(value->as.big.base, out_of_range,
                               sizeof out_of_range - 1u) == 0,
                    "Out-of-range real was not preserved as JSON_BIG.");

  value =
      test_json_parse_big(arena, "[1,123456789012345678901234567890]", &err);
  HTILS_TEST_ASSERT(value && value->type == JSON_ARRAY &&
                        value->as.array.len == 2,
                    "Big-number array did not parse.");
  HTILS_TEST_ASSERT(
      test_json_written(arena, value, "[1,123456789012345678901234567890]"),
      "JSON_BIG array did not round trip.");

  const cstr jsonc_text[] =
      "// header\n{\"n\": 123456789012345678901234567890}";
  string jsonc_input = {
      .base = (u8 *)jsonc_text,
      .len = sizeof jsonc_text - 1u,
  };
  value = json_parse_jsonc_big(arena, &jsonc_input, &err);
  HTILS_TEST_ASSERT(value && value->type == JSON_OBJECT,
                    "JSONC big-number document did not parse.");
  const json_value_t *n = json_object_get(value, test_json_key("n"));
  HTILS_TEST_ASSERT(n && n->type == JSON_BIG && n->as.big.len == 30u,
                    "JSONC big-number value was not preserved.");
  HTILS_TEST_ASSERT(
      test_jsonc_written(arena, value,
                         "// header\n{\"n\":123456789012345678901234567890}"),
      "JSONC big-number document did not write.");

  cstr overlong[513];
  memset(overlong, '1', 512u);
  overlong[512] = '\0';
  value = test_json_parse_big(arena, overlong, &err);
  HTILS_TEST_ASSERT(value == null && err.message != null,
                    "Big-number mode accepted an overlong number token.");

  string_builder_t *sb = sb_new(arena, 4);
  sb_append_cstr(sb, "PRE");
  u8 *old_base = sb->str->base;
  u64 old_len = sb->str->len;
  u64 old_cap = sb->cap;
  json_value_t bad_big = {
      .type = JSON_BIG,
      .as.big = {.base = (u8 *)"01", .len = 2u},
  };
  HTILS_TEST_ASSERT(!json_write(sb, &bad_big),
                    "Malformed JSON_BIG token was written.");
  HTILS_TEST_ASSERT(sb->str->base == old_base && sb->str->len == old_len &&
                        sb->cap == old_cap &&
                        strcmp(string_to_cstr(sb->str), "PRE") == 0,
                    "Failed JSON_BIG write did not restore the builder.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(jsonc_write) {
  json_error_t err = {0};
  const cstr input[] =
      "// lead\n{'a': 'it\\'s \"ok\"' /* tail */, \"b\": /* mid */ [1, 2]"
      " /* inner */}";
  json_value_t *value = test_json_parse_jsonc(arena, input, &err);
  HTILS_TEST_ASSERT(value != null, "JSONC write sample did not parse.");
  HTILS_TEST_ASSERT(
      test_jsonc_written(
          arena, value,
          "// lead\n{\"a\":\"it's \\\"ok\\\"\"/* tail */,\"b\":/* mid */"
          "[1,2]/* inner */}"),
      "JSONC writer output was wrong.");
  HTILS_TEST_ASSERT(
      test_json_written(arena, value,
                        "{\"a\":\"it's \\\"ok\\\"\",\"b\":[1,2]}"),
      "Strict writer did not ignore comments.");

  value = test_json_parse_jsonc(arena, "{/* x */}", &err);
  HTILS_TEST_ASSERT(value && test_jsonc_written(arena, value, "{/* x */}"),
                    "Empty object inner comment did not write.");

  string_builder_t *sb = sb_new(arena, 4);
  sb_append_cstr(sb, "PRE");
  u8 *old_base = sb->str->base;
  u64 old_len = sb->str->len;
  u64 old_cap = sb->cap;
  json_comment_t bad_comment = {
      .kind = JSON_COMMENT_BLOCK,
      .text = {.base = (u8 *)"a*/b", .len = 4u},
  };
  json_comments_t comments = {
      .leading = {.items = &bad_comment, .len = 1u},
  };
  json_value_t bad_value = {.type = JSON_NULL, .comments = &comments};
  HTILS_TEST_ASSERT(!json_write_jsonc(sb, &bad_value),
                    "Invalid block comment was written.");
  HTILS_TEST_ASSERT(sb->str->base == old_base && sb->str->len == old_len &&
                        sb->cap == old_cap &&
                        strcmp(string_to_cstr(sb->str), "PRE") == 0,
                    "Failed JSONC write did not restore the builder.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(jsonc_write_pretty) {
  json_error_t err = {0};
  const cstr input[] =
      "// lead\n{'a': 'it\\'s \"ok\"' /* tail */, \"b\": /* mid */ [1, 2]"
      " /* inner */}";
  json_value_t *value = test_json_parse_jsonc(arena, input, &err);
  HTILS_TEST_ASSERT(value != null, "Pretty JSONC write sample did not parse.");
  json_write_options_t opts = {.pretty = true, .jsonc = true};
  HTILS_TEST_ASSERT(test_json_written_opts(
                        arena, value, &opts,
                        "// lead\n{\n  \"a\": \"it's \\\"ok\\\"\",/* tail */\n"
                        "  \"b\": /* mid */[\n    1,\n    2\n  ]\n"
                        "  /* inner */\n}"),
                    "Pretty JSONC writer output was wrong.");

  value = test_json_parse_jsonc(
      arena,
      "// lead\n{\n // note a\n 'a': 1, \"b\": [1, /* mid */ 2],"
      " 'c': { /* empty */ }\n} // end\n",
      &err);
  HTILS_TEST_ASSERT(value != null, "Pretty JSONC sample 2 did not parse.");
  HTILS_TEST_ASSERT(
      test_json_written_opts(
          arena, value, &opts,
          "// lead\n{\n  \"a\": // note a\n  1,\n  \"b\": [\n    1,\n"
          "    /* mid */2\n  ],\n  \"c\": {\n    /* empty */\n  }\n"
          "}// end\n"),
      "Pretty JSONC comment placement was wrong.");

  return HTILS_TEST_PASS;
}

static xml_node_t *test_xml_parse(arena_t *arena, const cstr *text,
                                  xml_error_t *err) {
  string input = {.base = (u8 *)text, .len = (u64)strlen(text)};
  return xml_parse(arena, &input, err);
}

static xml_node_t *test_xml_parse_bytes(arena_t *arena, const u8 *bytes,
                                        u64 len, xml_error_t *err) {
  string input = {.base = (u8 *)bytes, .len = len};
  return xml_parse(arena, &input, err);
}

static const string *test_xml_name(const cstr *text) {
  static string name;
  name = string_slice_from_cstr((u8 *)text, (u64)strlen(text));
  return &name;
}

static b32 test_xml_text_is(const xml_node_t *node, const cstr *expected) {
  const string *text = xml_text(node);
  u64 len = (u64)strlen(expected);
  return text && text->len == len &&
         (len == 0 || memcmp(text->base, expected, len) == 0);
}

static string test_xml_utf16(arena_t *arena, const cstr *text, b32 be,
                             b32 bom) {
  u64 ascii_len = (u64)strlen(text);
  u64 len = (bom ? 2u : 0u) + ascii_len * 2u;
  u8 *buf = arena_alloc(arena, u8, len);
  u64 o = 0;
  if (bom) {
    buf[o++] = be ? 0xFEu : 0xFFu;
    buf[o++] = be ? 0xFFu : 0xFEu;
  }

  for (u64 i = 0; i < ascii_len; i++) {
    u8 ch = (u8)text[i];
    if (be) {
      buf[o++] = 0;
      buf[o++] = ch;
    } else {
      buf[o++] = ch;
      buf[o++] = 0;
    }
  }

  string out = {.base = buf, .len = len};
  return out;
}

HTILS_TEST(xml_parse_basic) {
  xml_error_t err = {(const cstr *)"stale", 9, 9, 9};
  xml_node_t *root = test_xml_parse(
      arena,
      "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\n"
      "<root a=\"1\" b='2'><child/>text<child>two</child></root>\n",
      &err);
  HTILS_TEST_ASSERT(root != null && root->type == XML_NODE_ELEMENT,
                    "Sample XML document did not parse.");
  HTILS_TEST_ASSERT(err.message == null && err.offset == 0 && err.line == 0 &&
                        err.column == 0,
                    "Successful XML parse did not clear the error.");

  const string *name = &root->as.element.name;
  HTILS_TEST_ASSERT(name->len == 4 && memcmp(name->base, "root", 4) == 0,
                    "Root element name was wrong.");

  const string *a = xml_attr(root, test_xml_name("a"));
  const string *b = xml_attr(root, test_xml_name("b"));
  HTILS_TEST_ASSERT(a && a->len == 1 && a->base[0] == '1',
                    "Attribute a was wrong.");
  HTILS_TEST_ASSERT(b && b->len == 1 && b->base[0] == '2',
                    "Attribute b was wrong.");
  HTILS_TEST_ASSERT(xml_attr(root, test_xml_name("missing")) == null,
                    "Missing attribute did not return null.");
  HTILS_TEST_ASSERT(root->as.element.attr_len == 2,
                    "Attribute count was wrong.");
  HTILS_TEST_ASSERT(root->as.element.child_len == 3,
                    "Mixed content child count was wrong.");

  const xml_node_t *first = xml_child(root, test_xml_name("child"));
  HTILS_TEST_ASSERT(first && first->as.element.child_len == 0 &&
                        first->as.element.children == null,
                    "Self-closing child did not parse as empty.");
  const xml_node_t *text = root->as.element.children[1];
  HTILS_TEST_ASSERT(test_xml_text_is(text, "text"),
                    "Middle text node was wrong.");
  const xml_node_t *second = root->as.element.children[2];
  HTILS_TEST_ASSERT(second && second->type == XML_NODE_ELEMENT &&
                        second->as.element.child_len == 1 &&
                        test_xml_text_is(second->as.element.children[0], "two"),
                    "Second child element was wrong.");
  HTILS_TEST_ASSERT(xml_child(root, test_xml_name("kid")) == null,
                    "Missing child did not return null.");

  HTILS_TEST_ASSERT(xml_text(root) == null,
                    "xml_text did not reject an element.");
  HTILS_TEST_ASSERT(xml_attr(text, test_xml_name("a")) == null,
                    "xml_attr did not reject a text node.");
  HTILS_TEST_ASSERT(xml_child(text, test_xml_name("a")) == null,
                    "xml_child did not reject a text node.");
  HTILS_TEST_ASSERT(xml_text(first) == null,
                    "xml_text did not reject a childless element.");

  xml_node_t *empty = test_xml_parse(arena, "<a/>", &err);
  HTILS_TEST_ASSERT(empty && empty->as.element.child_len == 0 &&
                        empty->as.element.children == null &&
                        empty->as.element.attr_len == 0 &&
                        empty->as.element.attrs == null,
                    "Self-closing element was not empty.");
  xml_node_t *pair = test_xml_parse(arena, "<a></a>", &err);
  HTILS_TEST_ASSERT(pair && pair->as.element.child_len == 0 &&
                        pair->as.element.children == null,
                    "Paired empty element was not empty.");

  root = test_xml_parse(arena, "<a x=\"\"/>", &err);
  const string *empty_attr = xml_attr(root, test_xml_name("x"));
  HTILS_TEST_ASSERT(root && empty_attr && empty_attr->len == 0 &&
                        empty_attr->base != null,
                    "Empty attribute value did not parse.");

  root = test_xml_parse(
      arena, "<p:tag xmlns:p=\"urn:x\" p:id=\"7\"><p:kid/></p:tag>", &err);
  HTILS_TEST_ASSERT(root && root->as.element.name.len == 5 &&
                        memcmp(root->as.element.name.base, "p:tag", 5) == 0,
                    "Qualified root name was not kept raw.");
  const string *ns = xml_attr(root, test_xml_name("xmlns:p"));
  const string *pid = xml_attr(root, test_xml_name("p:id"));
  HTILS_TEST_ASSERT(ns && ns->len == 5 && memcmp(ns->base, "urn:x", 5) == 0,
                    "Namespace declaration attribute was wrong.");
  HTILS_TEST_ASSERT(pid && pid->len == 1 && pid->base[0] == '7',
                    "Qualified attribute was wrong.");
  HTILS_TEST_ASSERT(xml_attr(root, test_xml_name("id")) == null,
                    "Namespace prefix was resolved unexpectedly.");
  const xml_node_t *kid = xml_child(root, test_xml_name("p:kid"));
  HTILS_TEST_ASSERT(kid && xml_child(root, test_xml_name("kid")) == null,
                    "Qualified child name was wrong.");

  root = test_xml_parse(arena, "<r><a>1</a><a>2</a></r>", &err);
  HTILS_TEST_ASSERT(root && root->as.element.child_len == 2,
                    "Repeated child names did not parse.");
  first = xml_child(root, test_xml_name("a"));
  HTILS_TEST_ASSERT(first &&
                        test_xml_text_is(first->as.element.children[0], "1"),
                    "xml_child did not return the first matching child.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(xml_parse_text_entities) {
  xml_error_t err = {0};
  const cstr expected[] = "a&b<c>d\"e'fAB\xF0\x9F\x98\x80";
  xml_node_t *root = test_xml_parse(
      arena, "<r>a&amp;b&lt;c&gt;d&quot;e&apos;f&#65;&#x42;&#x1F600;</r>",
      &err);
  HTILS_TEST_ASSERT(
      root && root->as.element.child_len == 1 &&
          test_xml_text_is(root->as.element.children[0], expected),
      "Predefined or numeric references did not decode.");

  root = test_xml_parse(arena, "<r>a\r\nb\rc\nd</r>", &err);
  HTILS_TEST_ASSERT(
      root && test_xml_text_is(root->as.element.children[0], "a\nb\nc\nd"),
      "Line endings were not normalized to LF.");

  root = test_xml_parse(arena, "<r>a&#13;b</r>", &err);
  const string *cr = xml_text(root->as.element.children[0]);
  HTILS_TEST_ASSERT(root && cr && cr->len == 3 && cr->base[0] == 'a' &&
                        cr->base[1] == '\r' && cr->base[2] == 'b',
                    "Character reference CR was normalized.");

  root = test_xml_parse(
      arena, "<r>a<!--x-->b<![CDATA[c]]><?pi?>d&amp;e<![CDATA[]]></r>", &err);
  HTILS_TEST_ASSERT(
      root && root->as.element.child_len == 1 &&
          test_xml_text_is(root->as.element.children[0], "abcd&e"),
      "Adjacent text, CDATA, and references were not coalesced.");

  root = test_xml_parse(arena, "<r><![CDATA[a\r\nb]]></r>", &err);
  HTILS_TEST_ASSERT(root &&
                        test_xml_text_is(root->as.element.children[0], "a\nb"),
                    "CDATA line endings were not normalized.");

  root = test_xml_parse(arena, "<r>]]&gt;</r>", &err);
  HTILS_TEST_ASSERT(root &&
                        test_xml_text_is(root->as.element.children[0], "]]>"),
                    "Decoded ]]> was rejected as literal character data.");

  const cstr *bad_docs[] = {
      "<r>]]></r>",   "<r>&foo;</r>", "<r>&amp</r>",     "<r>&#x;</r>",
      "<r>&#;</r>",   "<r>&#0;</r>",  "<r>&#xD800;</r>", "<r>&#x110000;</r>",
      "<r>&#xG;</r>", "<r>\x01</r>",  "<r>\xC0\xAF</r>",
  };
  for (u64 i = 0; i < sizeof bad_docs / sizeof bad_docs[0]; i++) {
    root = test_xml_parse(arena, bad_docs[i], &err);
    HTILS_TEST_ASSERT(root == null && err.message != null,
                      "Invalid character data was accepted.");
  }

  return HTILS_TEST_PASS;
}

HTILS_TEST(xml_parse_attributes) {
  xml_error_t err = {0};
  xml_node_t *root = test_xml_parse(
      arena,
      "<r a=\"x\ty\nz\rq\r\nw\" b=\"&#9;&#10;&#13;\" "
      "c=\"&lt;&gt;&amp;&quot;&apos;&#65;&#x42;\" d=\"\" e=\"a&gt;b\"/>",
      &err);
  HTILS_TEST_ASSERT(root && root->as.element.attr_len == 5,
                    "Attribute normalization document did not parse.");
  const string *a = xml_attr(root, test_xml_name("a"));
  const string *b = xml_attr(root, test_xml_name("b"));
  const string *c = xml_attr(root, test_xml_name("c"));
  const string *d = xml_attr(root, test_xml_name("d"));
  const string *e = xml_attr(root, test_xml_name("e"));
  HTILS_TEST_ASSERT(a && a->len == 9 && memcmp(a->base, "x y z q w", 9) == 0,
                    "Literal attribute whitespace was not normalized.");
  HTILS_TEST_ASSERT(b && b->len == 3 && b->base[0] == '\t' &&
                        b->base[1] == '\n' && b->base[2] == '\r',
                    "Character reference whitespace was normalized.");
  HTILS_TEST_ASSERT(c && c->len == 7 && memcmp(c->base, "<>&\"'AB", 7) == 0,
                    "Attribute references did not decode.");
  HTILS_TEST_ASSERT(d && d->len == 0, "Empty attribute was wrong.");
  HTILS_TEST_ASSERT(e && e->len == 3 && memcmp(e->base, "a>b", 3) == 0,
                    "Greater-than sign in attribute was rejected.");

  root = test_xml_parse(arena, "<r a=\"x\r\ny\"/>", &err);
  a = xml_attr(root, test_xml_name("a"));
  HTILS_TEST_ASSERT(root && a && a->len == 3 && memcmp(a->base, "x y", 3) == 0,
                    "CRLF in attribute did not collapse to one space.");

  root = test_xml_parse(arena, "<r x=\"a&quot;b\"/>", &err);
  const string *quoted = xml_attr(root, test_xml_name("x"));
  HTILS_TEST_ASSERT(root && quoted && quoted->len == 3 &&
                        memcmp(quoted->base, "a\"b", 3) == 0,
                    "Decoded quote ended an attribute early.");

  root = test_xml_parse(arena, "<r p:x=\"1\" q:x=\"2\"/>", &err);
  HTILS_TEST_ASSERT(
      root && root->as.element.attr_len == 2,
      "Distinct qualified attributes were treated as duplicates.");

  const cstr *bad_docs[] = {
      "<r x=\"1\" x=\"2\"/>",
      "<r x=\"1\"y=\"2\"/>",
      "<r x=1/>",
      "<r x=\"<\"/>",
      "<r x=\"&foo;\"/>",
      "<r x=\"1/>",
      "<r x/>",
      "<r x=\"1\" / >",
  };
  for (u64 i = 0; i < sizeof bad_docs / sizeof bad_docs[0]; i++) {
    root = test_xml_parse(arena, bad_docs[i], &err);
    HTILS_TEST_ASSERT(root == null && err.message != null,
                      "Malformed attribute was accepted.");
  }

  return HTILS_TEST_PASS;
}

HTILS_TEST(xml_parse_encoding) {
  xml_error_t err = {0};
  static const u8 bom_doc[] = {0xEF, 0xBB, 0xBF, '<', 'a', '/', '>'};
  xml_node_t *root = test_xml_parse_bytes(arena, bom_doc, sizeof bom_doc, &err);
  HTILS_TEST_ASSERT(root && root->as.element.name.len == 1 &&
                        root->as.element.name.base[0] == 'a',
                    "UTF-8 BOM document did not parse.");

  static const u8 bom_bad[] = {0xEF, 0xBB, 0xBF, '<', 'a',
                               '>',  '<',  '/',  'b', '>'};
  root = test_xml_parse_bytes(arena, bom_bad, sizeof bom_bad, &err);
  HTILS_TEST_ASSERT(root == null && err.message != null && err.offset == 8 &&
                        err.line == 1 && err.column == 6,
                    "BOM error location did not include the BOM.");

  string le = test_xml_utf16(arena, "<r>\xE9</r>", false, true);
  root = xml_parse(arena, &le, &err);
  HTILS_TEST_ASSERT(
      root && root->as.element.child_len == 1 &&
          test_xml_text_is(root->as.element.children[0], "\xC3\xA9"),
      "UTF-16LE BOM document did not decode to UTF-8.");

  string be = test_xml_utf16(arena, "<r>\xE9</r>", true, true);
  root = xml_parse(arena, &be, &err);
  HTILS_TEST_ASSERT(
      root && root->as.element.child_len == 1 &&
          test_xml_text_is(root->as.element.children[0], "\xC3\xA9"),
      "UTF-16BE BOM document did not decode to UTF-8.");

  string le_nobom = test_xml_utf16(
      arena, "<?xml version=\"1.0\" encoding=\"UTF-16\"?><a/>", false, false);
  root = xml_parse(arena, &le_nobom, &err);
  HTILS_TEST_ASSERT(root != null, "UTF-16LE declaration document failed.");

  string be_nobom = test_xml_utf16(
      arena, "<?xml version=\"1.0\" encoding=\"UTF-16BE\"?><a/>", true, false);
  root = xml_parse(arena, &be_nobom, &err);
  HTILS_TEST_ASSERT(root != null, "UTF-16BE declaration document failed.");

  const cstr *bad_utf8[] = {
      "<?xml version=\"1.0\" encoding=\"UTF-16\"?><a/>",
      "<?xml version=\"1.0\" encoding=\"ISO-8859-1\"?><a/>",
      "<?xml version=\"1.1\"?><a/>",
      "<?xml version=\"1.0\" standalone=\"yes\" encoding=\"UTF-8\"?><a/>",
      " <?xml version=\"1.0\"?><a/>",
      "<a/><?xml version=\"1.0\"?>",
  };
  for (u64 i = 0; i < sizeof bad_utf8 / sizeof bad_utf8[0]; i++) {
    root = test_xml_parse(arena, bad_utf8[i], &err);
    HTILS_TEST_ASSERT(root == null && err.message != null,
                      "Invalid XML declaration or encoding was accepted.");
  }

  string mismatch = test_xml_utf16(
      arena, "<?xml version=\"1.0\" encoding=\"UTF-16BE\"?><a/>", false, true);
  root = xml_parse(arena, &mismatch, &err);
  HTILS_TEST_ASSERT(root == null && err.message != null,
                    "Encoding mismatch was accepted.");

  string no_decl =
      test_xml_utf16(arena, "<?xml version=\"1.0\"?><a/>", false, false);
  root = xml_parse(arena, &no_decl, &err);
  HTILS_TEST_ASSERT(root == null && err.message != null,
                    "No-BOM UTF-16 without an encoding declaration parsed.");

  static const u8 lone_surrogate[] = {0xFF, 0xFE, 0x00, 0xD8, 0x3C, 0x00,
                                      'a',  0x00, '/',  0x00, '>',  0x00};
  root =
      test_xml_parse_bytes(arena, lone_surrogate, sizeof lone_surrogate, &err);
  HTILS_TEST_ASSERT(root == null && err.message != null && err.offset == 2,
                    "Lone UTF-16 surrogate was accepted.");

  static const u8 odd_utf16[] = {0xFF, 0xFE, '<', 0, 'a', 0,
                                 '/',  0,    '>', 0, 'X'};
  root = test_xml_parse_bytes(arena, odd_utf16, sizeof odd_utf16, &err);
  HTILS_TEST_ASSERT(root == null && err.message != null &&
                        err.offset == sizeof odd_utf16 - 1u,
                    "Odd trailing UTF-16 byte was accepted.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(xml_parse_doctype) {
  xml_error_t err = {0};
  xml_node_t *root = test_xml_parse(arena, "<!DOCTYPE root><root/>", &err);
  HTILS_TEST_ASSERT(root && root->as.element.name.len == 4,
                    "Simple DOCTYPE was rejected.");

  root = test_xml_parse(
      arena, "<!DOCTYPE root SYSTEM \"http://example.com/a.dtd\"><root/>",
      &err);
  HTILS_TEST_ASSERT(root != null, "SYSTEM DOCTYPE was rejected.");

  root = test_xml_parse(
      arena,
      "<!DOCTYPE root PUBLIC \"-//X//Y\" \"http://example.com/a.dtd\">"
      "<root/>",
      &err);
  HTILS_TEST_ASSERT(root != null, "PUBLIC DOCTYPE was rejected.");

  root = test_xml_parse(
      arena,
      "<!DOCTYPE root [ <!ELEMENT root (#PCDATA)> <!-- c --> <?pi data?> "
      "<!ATTLIST root a CDATA \"x\"> <!ENTITY foo \"a<b\"> "
      "<!NOTATION n SYSTEM \"x\"> ]><root/>",
      &err);
  HTILS_TEST_ASSERT(root != null,
                    "DOCTYPE with an internal subset was rejected.");

  root = test_xml_parse(
      arena, "<!DOCTYPE r [<!ENTITY foo \"bar\">]><r>&foo;</r>", &err);
  HTILS_TEST_ASSERT(root == null && err.message != null,
                    "Custom entity declared in the DTD was expanded.");

  const cstr *bad_docs[] = {
      "<!DOCTYPE><r/>",
      "<!DOCTYPE r SYSTEM><r/>",
      "<!DOCTYPE r SYSTEM \"x\"<r/>",
      "<!DOCTYPE r PUBLIC \"pub\"><r/>",
      "<!DOCTYPE r [ <!FOO x> ]><r/>",
      "<!DOCTYPE r><!DOCTYPE r><r/>",
      "<r/><!DOCTYPE r>",
      "<!DOCTYPE r [ <r/>",
      "<!DOCTYPE r [ <!-- -- --> ]><r/>",
  };
  for (u64 i = 0; i < sizeof bad_docs / sizeof bad_docs[0]; i++) {
    root = test_xml_parse(arena, bad_docs[i], &err);
    HTILS_TEST_ASSERT(root == null && err.message != null,
                      "Malformed DOCTYPE was accepted.");
  }

  return HTILS_TEST_PASS;
}

HTILS_TEST(xml_parse_errors) {
  xml_error_t err = {0};
  xml_node_t *root = test_xml_parse(arena, "", &err);
  HTILS_TEST_ASSERT(root == null && err.message != null && err.offset == 0 &&
                        err.line == 1 && err.column == 1,
                    "Empty XML input error was wrong.");

  root = test_xml_parse(arena, "   ", &err);
  HTILS_TEST_ASSERT(root == null && err.message != null,
                    "Whitespace-only XML input was accepted.");

  root = test_xml_parse(arena, "<!--c--><?pi data?><r/><!--e--><?pi?>", &err);
  HTILS_TEST_ASSERT(root != null && root->as.element.name.len == 1,
                    "Prolog or epilog misc was rejected.");
  root = test_xml_parse(arena, "<!----><r/><!-- - -->", &err);
  HTILS_TEST_ASSERT(root != null,
                    "Valid empty or hyphen comment was rejected.");
  root = test_xml_parse(arena, "<?xml-stylesheet href=\"x\"?><r/>", &err);
  HTILS_TEST_ASSERT(root != null, "Non-declaration PI target was rejected.");

  root = test_xml_parse(arena, "<a>\n</b>", &err);
  HTILS_TEST_ASSERT(root == null && err.message != null && err.offset == 6 &&
                        err.line == 2 && err.column == 3,
                    "Mismatched end tag location was wrong.");

  const cstr *bad_docs[] = {
      "<a>",
      "<a></b>",
      "<a><b></a></b>",
      "<a/ >",
      "<a></a>extra",
      "text<a/>",
      "<a/><b/>",
      "<!-- -- --><a/>",
      "<!--><a/>",
      "<!--x<a/>",
      "<?xml?><a/>",
      "<?XML version=\"1.0\"?><a/>",
      "<?pi? ><a/>",
      "<a><![CDATA[x</a>",
      "<![CDATA[x]]><a/>",
      "<a></a b>",
      "< a/>",
  };
  for (u64 i = 0; i < sizeof bad_docs / sizeof bad_docs[0]; i++) {
    root = test_xml_parse(arena, bad_docs[i], &err);
    HTILS_TEST_ASSERT(root == null && err.message != null,
                      "Malformed XML document was accepted.");
  }

  string valid = {.base = (u8 *)"<a>ok</a>", .len = 9};
  HTILS_TEST_ASSERT(xml_parse(arena, &valid, null) != null,
                    "Parsing with a null error pointer failed.");
  string invalid = {.base = (u8 *)"<a>", .len = 3};
  HTILS_TEST_ASSERT(xml_parse(arena, &invalid, null) == null,
                    "Invalid input with a null error pointer succeeded.");

  u64 before = temp_arena_new(arena).start_pos;
  root = test_xml_parse(arena, "<r a=\"1\"><c/>some text</r", &err);
  HTILS_TEST_ASSERT(root == null && err.message != null,
                    "Truncated document was accepted.");
  HTILS_TEST_ASSERT(temp_arena_new(arena).start_pos == before,
                    "Failed XML parse did not rewind the arena.");

  u8 deep[8192];
  u64 len = 0;
  for (u32 i = 0; i < 512; i++) {
    memcpy(deep + len, "<a>", 3);
    len += 3;
  }
  for (u32 i = 0; i < 512; i++) {
    memcpy(deep + len, "</a>", 4);
    len += 4;
  }
  root = test_xml_parse_bytes(arena, deep, len, &err);
  HTILS_TEST_ASSERT(root != null, "512 nested elements did not parse.");

  len = 0;
  for (u32 i = 0; i < 513; i++) {
    memcpy(deep + len, "<a>", 3);
    len += 3;
  }
  root = test_xml_parse_bytes(arena, deep, len, &err);
  HTILS_TEST_ASSERT(root == null && err.message != null,
                    "513 nested elements were accepted.");

  char wide[4096];
  u64 pos = 0;
  pos += (u64)snprintf(wide + pos, sizeof wide - pos, "<r");
  for (u32 i = 0; i < 100; i++)
    pos += (u64)snprintf(wide + pos, sizeof wide - pos, " a%u=\"v%u\"", i, i);
  pos += (u64)snprintf(wide + pos, sizeof wide - pos, ">");
  for (u32 i = 0; i < 100; i++)
    pos += (u64)snprintf(wide + pos, sizeof wide - pos, "<c%u/>", i);
  pos += (u64)snprintf(wide + pos, sizeof wide - pos, "</r>");
  root = test_xml_parse_bytes(arena, (u8 *)wide, pos, &err);
  HTILS_TEST_ASSERT(root && root->as.element.attr_len == 100 &&
                        root->as.element.child_len == 100,
                    "Large attribute or child list did not parse.");
  const string *v99 = xml_attr(root, test_xml_name("a99"));
  HTILS_TEST_ASSERT(v99 && v99->len == 3 && memcmp(v99->base, "v99", 3) == 0,
                    "Attribute array growth lost the last value.");
  const xml_node_t *c99 = xml_child(root, test_xml_name("c99"));
  HTILS_TEST_ASSERT(c99 && c99->as.element.name.len == 3,
                    "Child array growth lost the last child.");

  return HTILS_TEST_PASS;
}

typedef struct test_kdl_snap {
  kdl_event_type_t type;
  string name;
  string annotation;
  kdl_value_t value;
} test_kdl_snap_t;

static string test_kdl_dup(arena_t *arena, string s) {
  string out = {0};
  if (s.len == 0)
    return out;

  out.base = arena_alloc(arena, u8, s.len);
  memcpy(out.base, s.base, s.len);
  out.len = s.len;
  return out;
}

static kdl_value_t test_kdl_dup_value(arena_t *arena, const kdl_value_t *v) {
  kdl_value_t out = *v;
  out.annotation = test_kdl_dup(arena, v->annotation);
  if (out.type == KDL_VALUE_STRING || out.type == KDL_VALUE_BIG)
    out.as.text = test_kdl_dup(arena, v->as.text);

  return out;
}

static i64 test_kdl_collect(arena_t *arena, const string *src,
                            const kdl_parse_options_t *options,
                            test_kdl_snap_t *out, u32 cap, kdl_error_t *err) {
  arena_t *scratch = arena_new(KiB(256), KiB(64));
  kdl_parser_t *p = kdl_parser_init(arena, scratch, src, options, err);
  if (p == null) {
    arena_free(scratch);
    return -1;
  }

  kdl_event_t ev;
  i64 n = 0;
  while (kdl_parser_next(p, &ev, err)) {
    if (ev.type == KDL_EVENT_EOF)
      break;
    if ((u64)n >= cap) {
      arena_free(scratch);
      return -2;
    }

    test_kdl_snap_t *s = &out[n];
    *s = (test_kdl_snap_t){.type = ev.type};
    if (ev.type == KDL_EVENT_START_NODE) {
      s->name = test_kdl_dup(arena, ev.as.node.name);
      s->annotation = test_kdl_dup(arena, ev.as.node.annotation);
    } else if (ev.type == KDL_EVENT_ARGUMENT) {
      s->value = test_kdl_dup_value(arena, &ev.as.argument);
    } else if (ev.type == KDL_EVENT_PROPERTY) {
      s->name = test_kdl_dup(arena, ev.as.property.name);
      s->value = test_kdl_dup_value(arena, &ev.as.property.value);
    }

    n++;
  }

  arena_free(scratch);
  return (err != null && err->message != null) ? -1 : n;
}

static b32 test_kdl_parse_ok(arena_t *arena, const string *src,
                             const kdl_parse_options_t *options,
                             kdl_error_t *err) {
  arena_t *scratch = arena_new(KiB(256), KiB(64));
  kdl_parser_t *p = kdl_parser_init(arena, scratch, src, options, err);
  if (p == null) {
    arena_free(scratch);
    return false;
  }

  kdl_event_t ev;
  b32 ok = true;
  for (;;) {
    if (!kdl_parser_next(p, &ev, err)) {
      ok = false;
      break;
    }

    if (ev.type == KDL_EVENT_EOF)
      break;
  }

  arena_free(scratch);
  return ok;
}

static b32 test_kdl_str_eq(string a, const cstr *b) {
  u64 n = (u64)strlen(b);
  return a.len == n && (n == 0 || memcmp(a.base, b, n) == 0);
}

static b32 test_kdl_bytes_eq(string a, const void *b, u64 n) {
  return a.len == n && (n == 0 || memcmp(a.base, b, n) == 0);
}

static b32 test_kdl_val_eq(const kdl_value_t *a, const kdl_value_t *b) {
  if (a->type != b->type ||
      !test_kdl_bytes_eq(a->annotation, b->annotation.base, b->annotation.len))
    return false;

  switch (a->type) {
  case KDL_VALUE_NULL:
    return true;
  case KDL_VALUE_BOOL:
    return a->as.boolean == b->as.boolean;
  case KDL_VALUE_INT:
    return a->as.integer == b->as.integer;
  case KDL_VALUE_UINT:
    return a->as.unsigned_integer == b->as.unsigned_integer;
  case KDL_VALUE_REAL: {
    union {
      f64 d;
      u64 u;
    } ua = {.d = a->as.real}, ub = {.d = b->as.real};
    return ua.u == ub.u;
  }
  case KDL_VALUE_BIG:
  case KDL_VALUE_STRING:
    return test_kdl_bytes_eq(a->as.text, b->as.text.base, b->as.text.len);
  default:
    return false;
  }
}

static b32 test_kdl_snap_eq(const test_kdl_snap_t *a,
                            const test_kdl_snap_t *b) {
  if (a->type != b->type)
    return false;

  switch (a->type) {
  case KDL_EVENT_START_NODE:
    return test_kdl_bytes_eq(a->name, b->name.base, b->name.len) &&
           test_kdl_bytes_eq(a->annotation, b->annotation.base,
                             b->annotation.len);
  case KDL_EVENT_END_NODE:
  case KDL_EVENT_EOF:
    return true;
  case KDL_EVENT_ARGUMENT:
    return test_kdl_val_eq(&a->value, &b->value);
  case KDL_EVENT_PROPERTY:
    return test_kdl_bytes_eq(a->name, b->name.base, b->name.len) &&
           test_kdl_val_eq(&a->value, &b->value);
  default:
    return false;
  }
}

static b32 test_kdl_write_snaps(kdl_writer_t *w, const test_kdl_snap_t *s,
                                u32 n) {
  b32 children[64] = {0};
  u32 depth = 0;
  for (u32 i = 0; i < n; i++) {
    switch (s[i].type) {
    case KDL_EVENT_START_NODE:
      if (depth > 0 && !children[depth - 1]) {
        if (!kdl_writer_begin_children(w))
          return false;
        children[depth - 1] = true;
      }
      if (depth >= 64)
        return false;
      children[depth] = false;
      if (!kdl_writer_emit_node(
              w, &s[i].name, s[i].annotation.len > 0 ? &s[i].annotation : null))
        return false;
      depth++;
      break;
    case KDL_EVENT_ARGUMENT:
      if (depth == 0 || !kdl_writer_emit_arg(w, &s[i].value))
        return false;
      break;
    case KDL_EVENT_PROPERTY:
      if (depth == 0 || !kdl_writer_emit_property(w, &s[i].name, &s[i].value))
        return false;
      break;
    case KDL_EVENT_END_NODE:
      if (depth == 0)
        return false;
      depth--;
      if (children[depth] && !kdl_writer_end_children(w))
        return false;
      break;
    default:
      return false;
    }
  }

  return depth == 0 && kdl_writer_finish(w);
}

static void test_kdl_put(string_builder_t *sb, const u8 *p, u64 n) {
  if (n == 0)
    return;
  string s = {.base = (u8 *)p, .len = n};
  (void)sb_append(sb, &s);
}

static b32 test_kdl_token_delim(u8 c) {
  if (c == 0 || c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\v' ||
      c == '\f')
    return true;
  return strchr("\\/(){};[]\"#=", (int)c) != null;
}

static b32 test_kdl_normalize_bare_bools(void *user, arena_t *arena,
                                         const string *src, string *out,
                                         kdl_error_t *err) {
  (void)user;
  (void)err;
  const u8 *b = src->base;
  u64 n = src->len;
  string_builder_t *sb = sb_new(arena, n + 16u);
  u64 i = 0;
  while (i < n) {
    if (i + 1u < n && b[i] == '/' && b[i + 1u] == '/') {
      u64 st = i;
      i += 2u;
      while (i < n && b[i] != '\n')
        i++;
      test_kdl_put(sb, b + st, i - st);
      continue;
    }

    if (i + 1u < n && b[i] == '/' && b[i + 1u] == '*') {
      u64 st = i;
      u32 d = 0;
      i += 2u;
      d = 1;
      while (i < n && d > 0) {
        if (i + 1u < n && b[i] == '/' && b[i + 1u] == '*') {
          d++;
          i += 2u;
        } else if (i + 1u < n && b[i] == '*' && b[i + 1u] == '/') {
          d--;
          i += 2u;
        } else {
          i++;
        }
      }
      test_kdl_put(sb, b + st, i - st);
      continue;
    }

    if (b[i] == '#') {
      u64 h = 0;
      while (i + h < n && b[i + h] == '#')
        h++;
      if (i + h < n && b[i + h] == '"') {
        u64 q = i + h;
        b32 multi = q + 2u < n && b[q + 1u] == '"' && b[q + 2u] == '"';
        u64 p = q + (multi ? 3u : 1u);
        b32 closed = false;
        while (p < n) {
          if (multi) {
            if (p + 3u + h <= n && b[p] == '"' && b[p + 1u] == '"' &&
                b[p + 2u] == '"') {
              b32 ok = true;
              for (u64 k = 0; k < h; k++)
                if (b[p + 3u + k] != '#')
                  ok = false;
              if (ok) {
                p += 3u + h;
                closed = true;
                break;
              }
            }
          } else if (p + 1u + h <= n && b[p] == '"') {
            b32 ok = true;
            for (u64 k = 0; k < h; k++)
              if (b[p + 1u + k] != '#')
                ok = false;
            if (ok) {
              p += 1u + h;
              closed = true;
              break;
            }
          }
          p++;
        }
        u64 end = closed ? p : n;
        test_kdl_put(sb, b + i, end - i);
        i = end;
        continue;
      }

      test_kdl_put(sb, b + i, 1u);
      i++;
      if (i < n) {
        u64 st = i;
        while (i < n && !test_kdl_token_delim(b[i]))
          i++;
        test_kdl_put(sb, b + st, i - st);
      }
      continue;
    }

    if (b[i] == '"') {
      u64 st = i;
      b32 multi = i + 2u < n && b[i + 1u] == '"' && b[i + 2u] == '"';
      if (multi) {
        i += 3u;
        while (i < n) {
          if (b[i] == '\\') {
            i += i + 1u < n ? 2u : 1u;
            continue;
          }
          if (i + 2u < n && b[i] == '"' && b[i + 1u] == '"' &&
              b[i + 2u] == '"') {
            i += 3u;
            break;
          }
          i++;
        }
      } else {
        i++;
        while (i < n) {
          if (b[i] == '\\') {
            i += i + 1u < n ? 2u : 1u;
            continue;
          }
          if (b[i] == '"') {
            i++;
            break;
          }
          i++;
        }
      }
      test_kdl_put(sb, b + st, i - st);
      continue;
    }

    if (!test_kdl_token_delim(b[i])) {
      u64 st = i;
      while (i < n && !test_kdl_token_delim(b[i]))
        i++;
      u64 len = i - st;
      if (len == 4u && memcmp(b + st, "true", 4u) == 0)
        test_kdl_put(sb, (const u8 *)"#true", 5u);
      else if (len == 5u && memcmp(b + st, "false", 5u) == 0)
        test_kdl_put(sb, (const u8 *)"#false", 6u);
      else
        test_kdl_put(sb, b + st, len);
      continue;
    }

    test_kdl_put(sb, b + i, 1u);
    i++;
  }

  *out = *sb->str;
  return true;
}

static b32 test_kdl_rewrite_borrow(void *user, arena_t *arena,
                                   const string *src, string *out,
                                   kdl_error_t *err) {
  (void)user;
  (void)arena;
  (void)err;
  *out = *src;
  return true;
}

static b32 test_kdl_rewrite_prefix(void *user, arena_t *arena,
                                   const string *src, string *out,
                                   kdl_error_t *err) {
  const cstr *prefix = user;
  (void)err;
  u64 plen = (u64)strlen(prefix);
  string *s = string_new(arena, plen + src->len);
  memcpy(s->base, prefix, plen);
  if (src->len > 0)
    memcpy(s->base + plen, src->base, src->len);
  s->len = plen + src->len;
  *out = *s;
  return true;
}

static b32 test_kdl_rewrite_fail(void *user, arena_t *arena, const string *src,
                                 string *out, kdl_error_t *err) {
  (void)arena;
  (void)src;
  (void)out;
  cstr *msg = user;
  if (msg != null && err != null) {
    err->message = msg;
    err->offset = 7;
    err->line = 3;
    err->column = 2;
  }
  return false;
}

static b32 test_kdl_rewrite_invalid(void *user, arena_t *arena,
                                    const string *src, string *out,
                                    kdl_error_t *err) {
  (void)user;
  (void)arena;
  (void)src;
  (void)err;
  *out = (string){.base = null, .len = 3};
  return true;
}

static b32 test_kdl_rewrite_empty(void *user, arena_t *arena, const string *src,
                                  string *out, kdl_error_t *err) {
  (void)user;
  (void)arena;
  (void)src;
  (void)err;
  *out = (string){.base = null, .len = 0};
  return true;
}

HTILS_TEST(kdl_parse_basic) {
  const string *src = HTILS_STR("// lead\n"
                                "(doc)root 1 \"two\" p=#true (tag)#null {\n"
                                "  child; other \\\n"
                                "    2\n"
                                "}\n"
                                "next\n");
  test_kdl_snap_t ev[32];
  kdl_error_t err = {(const cstr *)"stale", 9, 9, 9};
  i64 n = test_kdl_collect(arena, src, null, ev, 32, &err);
  HTILS_TEST_ASSERT(n == 13, "Basic document event count was wrong.");
  HTILS_TEST_ASSERT(err.message == null && err.offset == 0 && err.line == 0 &&
                        err.column == 0,
                    "Successful parse did not clear the error.");

  HTILS_TEST_ASSERT(ev[0].type == KDL_EVENT_START_NODE &&
                        test_kdl_str_eq(ev[0].name, "root") &&
                        test_kdl_str_eq(ev[0].annotation, "doc"),
                    "Root node event was wrong.");
  HTILS_TEST_ASSERT(ev[1].type == KDL_EVENT_ARGUMENT &&
                        ev[1].value.type == KDL_VALUE_INT &&
                        ev[1].value.as.integer == 1,
                    "First root argument was wrong.");
  HTILS_TEST_ASSERT(ev[2].type == KDL_EVENT_ARGUMENT &&
                        ev[2].value.type == KDL_VALUE_STRING &&
                        test_kdl_str_eq(ev[2].value.as.text, "two"),
                    "Second root argument was wrong.");
  HTILS_TEST_ASSERT(
      ev[3].type == KDL_EVENT_PROPERTY && test_kdl_str_eq(ev[3].name, "p") &&
          ev[3].value.type == KDL_VALUE_BOOL && ev[3].value.as.boolean,
      "Root property was wrong.");
  HTILS_TEST_ASSERT(ev[4].type == KDL_EVENT_ARGUMENT &&
                        ev[4].value.type == KDL_VALUE_NULL &&
                        test_kdl_str_eq(ev[4].value.annotation, "tag"),
                    "Annotated null argument was wrong.");
  HTILS_TEST_ASSERT(ev[5].type == KDL_EVENT_START_NODE &&
                        test_kdl_str_eq(ev[5].name, "child") &&
                        ev[6].type == KDL_EVENT_END_NODE,
                    "Semicolon child events were wrong.");
  HTILS_TEST_ASSERT(ev[7].type == KDL_EVENT_START_NODE &&
                        test_kdl_str_eq(ev[7].name, "other") &&
                        ev[8].type == KDL_EVENT_ARGUMENT &&
                        ev[8].value.type == KDL_VALUE_INT &&
                        ev[8].value.as.integer == 2 &&
                        ev[9].type == KDL_EVENT_END_NODE,
                    "Continued line argument was wrong.");
  HTILS_TEST_ASSERT(ev[10].type == KDL_EVENT_END_NODE &&
                        ev[11].type == KDL_EVENT_START_NODE &&
                        test_kdl_str_eq(ev[11].name, "next") &&
                        ev[12].type == KDL_EVENT_END_NODE,
                    "Root close or following node was wrong.");

  arena_t *scratch = arena_new(KiB(256), KiB(64));
  kdl_parser_t *p = kdl_parser_init(arena, scratch, src, null, &err);
  HTILS_TEST_ASSERT(p != null, "Parser init failed.");
  kdl_event_t e;
  HTILS_TEST_ASSERT(kdl_parser_next(p, &e, &err) &&
                        e.type == KDL_EVENT_START_NODE &&
                        e.as.node.name.base >= src->base &&
                        e.as.node.name.base < src->base + src->len,
                    "Bare node name was not a source slice.");
  HTILS_TEST_ASSERT(kdl_parser_next(p, &e, &err) &&
                        e.type == KDL_EVENT_ARGUMENT,
                    "First argument event was missing.");
  HTILS_TEST_ASSERT(kdl_parser_next(p, &e, &err) &&
                        e.type == KDL_EVENT_ARGUMENT &&
                        e.as.argument.type == KDL_VALUE_STRING &&
                        e.as.argument.as.text.base >= src->base &&
                        e.as.argument.as.text.base < src->base + src->len,
                    "Plain quoted string was not a source slice.");
  arena_free(scratch);

  HTILS_TEST_ASSERT(kdl_validate(arena, src, null, &err),
                    "Basic document did not validate.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(kdl_parse_values) {
  const string *src = HTILS_STR(
      "vals #null #true #false 0 -0 +42 0x2A -0x2a 0o52 0b101010 "
      "1_000 1__2 1_ 0.5 1.5 1e3 1.5e-2 -0.0 0x2_A 9223372036854775807 "
      "-9223372036854775808 9223372036854775808 18446744073709551615 "
      "0xFFFFFFFFFFFFFFFF -0x8000000000000000 18446744073709551616 "
      "-9223372036854775809 0x123456789abcdef0123456789 #inf #-inf #nan "
      "1e400 (i8)-1 (tag)#null\n");
  kdl_value_t expected[40];
  u32 en = 0;
  expected[en++] = (kdl_value_t){.type = KDL_VALUE_NULL};
  expected[en++] = (kdl_value_t){.type = KDL_VALUE_BOOL, .as.boolean = true};
  expected[en++] = (kdl_value_t){.type = KDL_VALUE_BOOL, .as.boolean = false};
  expected[en++] = (kdl_value_t){.type = KDL_VALUE_INT, .as.integer = 0};
  expected[en++] = (kdl_value_t){.type = KDL_VALUE_INT, .as.integer = 0};
  expected[en++] = (kdl_value_t){.type = KDL_VALUE_INT, .as.integer = 42};
  expected[en++] = (kdl_value_t){.type = KDL_VALUE_INT, .as.integer = 42};
  expected[en++] = (kdl_value_t){.type = KDL_VALUE_INT, .as.integer = -42};
  expected[en++] = (kdl_value_t){.type = KDL_VALUE_INT, .as.integer = 42};
  expected[en++] = (kdl_value_t){.type = KDL_VALUE_INT, .as.integer = 42};
  expected[en++] = (kdl_value_t){.type = KDL_VALUE_INT, .as.integer = 1000};
  expected[en++] = (kdl_value_t){.type = KDL_VALUE_INT, .as.integer = 12};
  expected[en++] = (kdl_value_t){.type = KDL_VALUE_INT, .as.integer = 1};
  expected[en++] = (kdl_value_t){.type = KDL_VALUE_REAL, .as.real = 0.5};
  expected[en++] = (kdl_value_t){.type = KDL_VALUE_REAL, .as.real = 1.5};
  expected[en++] = (kdl_value_t){.type = KDL_VALUE_REAL, .as.real = 1000.0};
  expected[en++] = (kdl_value_t){.type = KDL_VALUE_REAL, .as.real = 0.015};
  expected[en++] = (kdl_value_t){.type = KDL_VALUE_REAL, .as.real = -0.0};
  expected[en++] = (kdl_value_t){.type = KDL_VALUE_INT, .as.integer = 42};
  expected[en++] =
      (kdl_value_t){.type = KDL_VALUE_INT, .as.integer = INT64_MAX};
  expected[en++] =
      (kdl_value_t){.type = KDL_VALUE_INT, .as.integer = INT64_MIN};
  expected[en++] = (kdl_value_t){.type = KDL_VALUE_UINT,
                                 .as.unsigned_integer = 9223372036854775808ULL};
  expected[en++] =
      (kdl_value_t){.type = KDL_VALUE_UINT, .as.unsigned_integer = UINT64_MAX};
  expected[en++] =
      (kdl_value_t){.type = KDL_VALUE_UINT, .as.unsigned_integer = UINT64_MAX};
  expected[en++] =
      (kdl_value_t){.type = KDL_VALUE_INT, .as.integer = INT64_MIN};
  expected[en++] = (kdl_value_t){
      .type = KDL_VALUE_BIG,
      .as.text = {.base = (u8 *)"18446744073709551616", .len = 20}};
  expected[en++] = (kdl_value_t){
      .type = KDL_VALUE_BIG,
      .as.text = {.base = (u8 *)"-9223372036854775809", .len = 20}};
  expected[en++] = (kdl_value_t){
      .type = KDL_VALUE_BIG,
      .as.text = {.base = (u8 *)"0x123456789abcdef0123456789", .len = 27}};
  expected[en++] = (kdl_value_t){.type = KDL_VALUE_BIG,
                                 .as.text = {.base = (u8 *)"#inf", .len = 4}};
  expected[en++] = (kdl_value_t){.type = KDL_VALUE_BIG,
                                 .as.text = {.base = (u8 *)"#-inf", .len = 5}};
  expected[en++] = (kdl_value_t){.type = KDL_VALUE_BIG,
                                 .as.text = {.base = (u8 *)"#nan", .len = 4}};
  expected[en++] = (kdl_value_t){.type = KDL_VALUE_BIG,
                                 .as.text = {.base = (u8 *)"1e400", .len = 5}};
  expected[en++] = (kdl_value_t){.type = KDL_VALUE_INT,
                                 .as.integer = -1,
                                 .annotation = {.base = (u8 *)"i8", .len = 2}};
  expected[en++] = (kdl_value_t){.type = KDL_VALUE_NULL,
                                 .annotation = {.base = (u8 *)"tag", .len = 3}};
  HTILS_TEST_ASSERT(en == 34u, "Test expectation count was wrong.");

  test_kdl_snap_t ev[48];
  kdl_error_t err = {0};
  i64 n = test_kdl_collect(arena, src, null, ev, 48, &err);
  HTILS_TEST_ASSERT(n == (i64)(en + 2u),
                    "Value document event count was wrong.");
  HTILS_TEST_ASSERT(ev[0].type == KDL_EVENT_START_NODE &&
                        ev[en + 1u].type == KDL_EVENT_END_NODE,
                    "Value document node framing was wrong.");
  for (u32 i = 0; i < en; i++) {
    HTILS_TEST_ASSERT(ev[i + 1u].type == KDL_EVENT_ARGUMENT,
                      "Expected an argument event.");
    if (!test_kdl_val_eq(&ev[i + 1u].value, &expected[i]))
      fprintf(stderr, "value mismatch at index %u\n", i);
    HTILS_TEST_ASSERT(test_kdl_val_eq(&ev[i + 1u].value, &expected[i]),
                      "Parsed numeric or keyword value differed.");
  }
  HTILS_TEST_ASSERT(kdl_validate(arena, src, null, &err),
                    "Value document did not validate.");

  const cstr *bad[] = {
      "node .5\n",     "node 0x\n",    "node 0x2G\n",  "node 1e\n",
      "node 1e+\n",    "node 1._5\n",  "node 0b102\n", "node 0o8\n",
      "node 0x_1\n",   "node 1.2.3\n", "node 1e2.3\n", "node 0x1p2\n",
      "node 123abc\n",
  };
  for (u64 i = 0; i < sizeof bad / sizeof bad[0]; i++) {
    string *s = string_from_cstr(arena, bad[i]);
    err = (kdl_error_t){(const cstr *)"stale", 1, 1, 1};
    HTILS_TEST_ASSERT(!kdl_validate(arena, s, null, &err),
                      "Malformed number validated.");
    HTILS_TEST_ASSERT(err.message != null && err.line == 1 && err.column > 0,
                      "Malformed number did not report a location.");
  }

  return HTILS_TEST_PASS;
}

HTILS_TEST(kdl_parse_strings) {
  const string *src =
      HTILS_STR("esc \"\\\"\\\\\\b\\f\\n\\r\\t\\s\\u{41}\\u{1f600}\"\n"
                "line \"a\\\n    b\"\n"
                "raw1 #\"a\\nb\"#\n"
                "raw2 ##\"a\"#b\"##\n"
                "multi \"\"\"\n"
                "  a\n"
                "\n"
                "    b\n"
                "  \"\"\"\n"
                "rawm #\"\"\"\n"
                "  a\n"
                "  b\n"
                "  \"\"\"#\n");
  test_kdl_snap_t ev[32];
  kdl_error_t err = {0};
  i64 n = test_kdl_collect(arena, src, null, ev, 32, &err);
  HTILS_TEST_ASSERT(n == 18, "String document event count was wrong.");
  const u8 esc_expect[] = {'"', '\\', '\b', '\f', '\n', '\r', '\t',
                           ' ', 'A',  0xF0, 0x9F, 0x98, 0x80};
  const u8 raw1_expect[] = {'a', '\\', 'n', 'b'};
  const u8 raw2_expect[] = {'a', '"', '#', 'b'};
  const u8 multi_expect[] = {'a', '\n', '\n', ' ', ' ', 'b'};
  const u8 rawm_expect[] = {'a', '\n', 'b'};
  HTILS_TEST_ASSERT(
      ev[1].type == KDL_EVENT_ARGUMENT &&
          ev[1].value.type == KDL_VALUE_STRING &&
          test_kdl_bytes_eq(ev[1].value.as.text, esc_expect, sizeof esc_expect),
      "Escape string decoded wrongly.");
  HTILS_TEST_ASSERT(ev[4].value.type == KDL_VALUE_STRING &&
                        test_kdl_str_eq(ev[4].value.as.text, "ab"),
                    "Whitespace escape in string decoded wrongly.");
  HTILS_TEST_ASSERT(ev[7].value.type == KDL_VALUE_STRING &&
                        test_kdl_bytes_eq(ev[7].value.as.text, raw1_expect,
                                          sizeof raw1_expect),
                    "Single raw string was wrong.");
  HTILS_TEST_ASSERT(ev[10].value.type == KDL_VALUE_STRING &&
                        test_kdl_bytes_eq(ev[10].value.as.text, raw2_expect,
                                          sizeof raw2_expect),
                    "Hashed raw string was wrong.");
  HTILS_TEST_ASSERT(ev[13].value.type == KDL_VALUE_STRING &&
                        test_kdl_bytes_eq(ev[13].value.as.text, multi_expect,
                                          sizeof multi_expect),
                    "Multiline quoted dedent was wrong.");
  HTILS_TEST_ASSERT(ev[16].value.type == KDL_VALUE_STRING &&
                        test_kdl_bytes_eq(ev[16].value.as.text, rawm_expect,
                                          sizeof rawm_expect),
                    "Multiline raw dedent was wrong.");
  HTILS_TEST_ASSERT(kdl_validate(arena, src, null, &err),
                    "String document did not validate.");

  const cstr *bad[] = {
      "node \"\\x\"\n",
      "node \"\\u{}\"\n",
      "node \"\\u{d800}\"\n",
      "node \"\\u{110000}\"\n",
      "node \"\\u{0000001}\"\n",
      "node \"abc\n",
      "node \"\"\"abc\"\"\"\n",
      "node \"\"\"\n  a\n b\n  \"\"\"\n",
      "node #\"a\nb\"\n",
      "node #\"abc\"\n",
      "node #\"\"\"\n  a\n  \"\"\"\n",
      "node \"\xff\"\n",
  };
  for (u64 i = 0; i < sizeof bad / sizeof bad[0]; i++) {
    string *s = string_from_cstr(arena, bad[i]);
    err = (kdl_error_t){0};
    HTILS_TEST_ASSERT(!kdl_validate(arena, s, null, &err) &&
                          err.message != null,
                      "Malformed string validated.");
  }

  const u8 nul_bytes[] = {'n', 'o', 'd', 'e', ' ', '"', 'a', 0, 'b', '"', '\n'};
  string nul_src = {.base = (u8 *)nul_bytes, .len = sizeof nul_bytes};
  err = (kdl_error_t){0};
  HTILS_TEST_ASSERT(!kdl_validate(arena, &nul_src, null, &err) &&
                        err.message != null && err.line == 1,
                    "NUL literal in string validated.");

  const string *nl = HTILS_STR("node \"a\nb\"\n");
  kdl_error_t e1 = {0}, e2 = {0};
  HTILS_TEST_ASSERT(!kdl_validate(arena, nl, null, &e1) && e1.message != null &&
                        e1.offset == 7 && e1.line == 1 && e1.column == 8,
                    "Single-line quoted newline location was wrong.");

  const string *crlf = HTILS_STR("node\r\n\tbad \"unterminated");
  HTILS_TEST_ASSERT(!kdl_validate(arena, crlf, null, &e1) && e1.offset == 11 &&
                        e1.line == 2 && e1.column == 6,
                    "CRLF error location was wrong.");

  const string *cr = HTILS_STR("node\ra \"unterminated");
  HTILS_TEST_ASSERT(!kdl_validate(arena, cr, null, &e1) && e1.offset == 7 &&
                        e1.line == 2 && e1.column == 3,
                    "Bare CR error location was wrong.");

  const u8 nel_bytes[] = {'n', 'o', 'd', 'e', 0xC2, 0x85, 'a', ' ', '"', 'x'};
  string nel = {.base = (u8 *)nel_bytes, .len = sizeof nel_bytes};
  HTILS_TEST_ASSERT(!kdl_validate(arena, &nel, null, &e1) && e1.offset == 8 &&
                        e1.line == 2 && e1.column == 3,
                    "NEL newline error location was wrong.");

  e1 = (kdl_error_t){0};
  e2 = (kdl_error_t){0};
  HTILS_TEST_ASSERT(!kdl_validate(arena, nl, null, &e1) &&
                        !test_kdl_parse_ok(arena, nl, null, &e2) &&
                        e1.message != null && e2.message != null &&
                        strcmp(e1.message, e2.message) == 0 &&
                        e1.offset == e2.offset && e1.line == e2.line &&
                        e1.column == e2.column,
                    "Parser and validator error disagree.");
  return HTILS_TEST_PASS;
}

HTILS_TEST(kdl_parse_comments_slashdash) {
  const string *src = HTILS_STR("// line comment\n"
                                "/* block /* nested */ still */\n"
                                "a 1; b 2\n"
                                "c /* mid */ 3 // tail\n"
                                "/- skipped 1 p=#true { child; }\n"
                                "d /- 9 8 /- p=#true p=#false 7 /- { z; }\n"
                                "n /--1.0 2.0\n");
  test_kdl_snap_t ev[32];
  kdl_error_t err = {0};
  i64 n = test_kdl_collect(arena, src, null, ev, 32, &err);
  HTILS_TEST_ASSERT(n == 17, "Slashdash document event count was wrong.");
  HTILS_TEST_ASSERT(
      ev[0].type == KDL_EVENT_START_NODE && test_kdl_str_eq(ev[0].name, "a") &&
          ev[1].value.type == KDL_VALUE_INT && ev[1].value.as.integer == 1,
      "First statement after comments was wrong.");
  HTILS_TEST_ASSERT(ev[3].type == KDL_EVENT_START_NODE &&
                        test_kdl_str_eq(ev[3].name, "b") &&
                        ev[4].value.as.integer == 2,
                    "Semicolon separated node was wrong.");
  HTILS_TEST_ASSERT(ev[6].type == KDL_EVENT_START_NODE &&
                        test_kdl_str_eq(ev[6].name, "c") &&
                        ev[7].value.as.integer == 3,
                    "Inline comment node was wrong.");
  HTILS_TEST_ASSERT(
      ev[9].type == KDL_EVENT_START_NODE && test_kdl_str_eq(ev[9].name, "d") &&
          ev[10].value.type == KDL_VALUE_INT && ev[10].value.as.integer == 8 &&
          ev[11].type == KDL_EVENT_PROPERTY &&
          test_kdl_str_eq(ev[11].name, "p") &&
          ev[11].value.type == KDL_VALUE_BOOL && !ev[11].value.as.boolean &&
          ev[12].value.type == KDL_VALUE_INT && ev[12].value.as.integer == 7 &&
          ev[13].type == KDL_EVENT_END_NODE,
      "Slashdash argument or property was wrong.");
  HTILS_TEST_ASSERT(ev[14].type == KDL_EVENT_START_NODE &&
                        test_kdl_str_eq(ev[14].name, "n") &&
                        ev[15].value.type == KDL_VALUE_REAL &&
                        ev[15].value.as.real == 2.0,
                    "Slashdash negative number was wrong.");
  HTILS_TEST_ASSERT(kdl_validate(arena, src, null, &err),
                    "Slashdash document did not validate.");

  const cstr *bad[] = {
      "/-\n",
      "/- {\n  a\n}\n",
      "a {\n",
      "a }\n",
      ";\n",
      "/* unclosed\n",
      "/* /* nested */\n",
      "node p=/- 1\n",
      "node (bad\n",
      "node () 1\n",
      "node (a)(b) 1\n",
  };
  for (u64 i = 0; i < sizeof bad / sizeof bad[0]; i++) {
    string *s = string_from_cstr(arena, bad[i]);
    err = (kdl_error_t){0};
    HTILS_TEST_ASSERT(!kdl_validate(arena, s, null, &err) &&
                          err.message != null,
                      "Malformed comment, slashdash, or structure validated.");
  }

  return HTILS_TEST_PASS;
}

HTILS_TEST(kdl_depth_and_number_limits) {
  string_builder_t *sb = sb_new(arena, 256);
  for (u32 i = 0; i < 512; i++)
    sb_append_cstr(sb, "n {\n");
  for (u32 i = 0; i < 512; i++)
    sb_append_cstr(sb, "}\n");
  kdl_error_t err = {0};
  HTILS_TEST_ASSERT(kdl_validate(arena, sb->str, null, &err),
                    "512 nested child blocks did not validate.");
  HTILS_TEST_ASSERT(test_kdl_parse_ok(arena, sb->str, null, &err),
                    "512 nested child blocks did not parse.");

  string_builder_t *sb513 = sb_new(arena, 256);
  for (u32 i = 0; i < 513; i++)
    sb_append_cstr(sb513, "n {\n");
  for (u32 i = 0; i < 513; i++)
    sb_append_cstr(sb513, "}\n");
  HTILS_TEST_ASSERT(!kdl_validate(arena, sb513->str, null, &err) &&
                        err.message != null,
                    "513 nested child blocks validated.");
  HTILS_TEST_ASSERT(!test_kdl_parse_ok(arena, sb513->str, null, &err),
                    "513 nested child blocks parsed.");

  kdl_parse_options_t opts = {.max_depth = 2};
  const string *fit = HTILS_STR("a { b { c; } }\n");
  const string *too_deep = HTILS_STR("a { b { c { } } }\n");
  HTILS_TEST_ASSERT(kdl_validate(arena, fit, &opts, &err),
                    "Depth exactly at cap was rejected.");
  HTILS_TEST_ASSERT(!kdl_validate(arena, too_deep, &opts, &err) &&
                        err.message != null,
                    "Depth above cap was accepted.");

  arena_t *scratch = arena_new(KiB(256), KiB(64));
  string_builder_t *deep = sb_new(arena, 1024);
  for (u32 i = 0; i < 1024; i++)
    sb_append_cstr(deep, "n {\n");
  for (u32 i = 0; i < 1024; i++)
    sb_append_cstr(deep, "}\n");
  opts.max_depth = 1024;
  kdl_parser_t *p = kdl_parser_init(arena, scratch, deep->str, &opts, &err);
  HTILS_TEST_ASSERT(p != null, "Deep parser init failed.");
  kdl_event_t e;
  u64 count = 0;
  while (kdl_parser_next(p, &e, &err)) {
    if (e.type == KDL_EVENT_EOF)
      break;
    count++;
    HTILS_TEST_ASSERT(count < 4096u, "Deep parser did not terminate.");
  }
  HTILS_TEST_ASSERT(err.message == null && count == 2048u,
                    "Heap grown child stack parse failed.");
  HTILS_TEST_ASSERT(kdl_validate(arena, deep->str, &opts, &err),
                    "Heap grown child stack validation failed.");
  arena_free(scratch);

  string_builder_t *num = sb_new(arena, 600);
  sb_append_cstr(num, "n ");
  for (u32 i = 0; i < 511; i++)
    sb_append_cstr(num, "9");
  sb_append_cstr(num, "\n");
  HTILS_TEST_ASSERT(kdl_validate(arena, num->str, null, &err),
                    "511 byte numeric token was rejected.");
  string_builder_t *num512 = sb_new(arena, 600);
  sb_append_cstr(num512, "n ");
  for (u32 i = 0; i < 512; i++)
    sb_append_cstr(num512, "9");
  sb_append_cstr(num512, "\n");
  HTILS_TEST_ASSERT(!kdl_validate(arena, num512->str, null, &err) &&
                        err.message != null,
                    "512 byte numeric token was accepted.");
  HTILS_TEST_ASSERT(!test_kdl_parse_ok(arena, num512->str, null, &err),
                    "512 byte numeric token parsed.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(kdl_validator_matches_parser) {
  const cstr *fixtures[] = {
      "",
      "node\n",
      "(tag)node 1 2 p=#true p=#false {\n  child; other\n}\n",
      "n true false truex x.true\n",
      "n #null #true #false #inf #-inf #nan 1e400\n",
      "n 0x2A 0o52 0b101010 1_000 1__2 1_ 0.5 1.5 1e3 1.5e-2\n",
      "n #\"raw\" ##\"a\"#b\"## #\"\"\"\n  a\n  \"\"\"#\n",
      "n \"\"\"\n  a\n\n    b\n  \"\"\"\n",
      "// c\n/* /* n */ n */\na 1; b 2\n",
      "/- skipped {\n x\n}\nd /- 9 8 /- p=1 q=2 /- { z; } 7\n",
      "\xEF\xBB\xBFnode 1\n",
      "n \"unterminated\n",
      "n .5\n",
      "n 0x\n",
      "n \"\\u{d800}\"\n",
      "n { a\n",
      "n }\n",
      "n /- p=1 q=2\n",
      "a { b { c { } } }\n",
      "n 512bytes...\n",
  };
  kdl_error_t ve = {0}, pe = (kdl_error_t){0};
  for (u64 i = 0; i < sizeof fixtures / sizeof fixtures[0] - 1; i++) {
    string empty_fixture = {0};
    string *sp = fixtures[i][0] == '\0' ? &empty_fixture
                                        : string_from_cstr(arena, fixtures[i]);
    ve = (kdl_error_t){0};
    pe = (kdl_error_t){0};
    b32 v = kdl_validate(arena, sp, null, &ve);
    b32 p = test_kdl_parse_ok(arena, sp, null, &pe);
    HTILS_TEST_ASSERT(v == p, "Validator and parser disagreed.");
    if (!v) {
      HTILS_TEST_ASSERT(ve.message != null && pe.message != null &&
                            strcmp(ve.message, pe.message) == 0 &&
                            ve.offset == pe.offset && ve.line == pe.line &&
                            ve.column == pe.column,
                        "Validator and parser error details differed.");
    }
  }

  string *huge = string_from_cstr(arena, "n ");
  string_builder_t *sb = sb_new(arena, 600);
  sb_append(sb, huge);
  for (u32 i = 0; i < 512; i++)
    sb_append_cstr(sb, "9");
  ve = (kdl_error_t){0};
  pe = (kdl_error_t){0};
  HTILS_TEST_ASSERT(!kdl_validate(arena, sb->str, null, &ve) &&
                        !test_kdl_parse_ok(arena, sb->str, null, &pe) &&
                        ve.message != null && pe.message != null &&
                        strcmp(ve.message, pe.message) == 0 &&
                        ve.offset == pe.offset && ve.line == pe.line &&
                        ve.column == pe.column,
                    "Long numeric token agreement failed.");
  return HTILS_TEST_PASS;
}

HTILS_TEST(kdl_rewrite_and_dialect) {
  const string *src = HTILS_STR("node 1\n");
  kdl_parse_options_t opts = {.rewrite = test_kdl_rewrite_borrow};
  test_kdl_snap_t ev[8];
  kdl_error_t err = {0};
  i64 n = test_kdl_collect(arena, src, &opts, ev, 8, &err);
  HTILS_TEST_ASSERT(n == 3 && ev[0].type == KDL_EVENT_START_NODE &&
                        ev[1].value.as.integer == 1,
                    "Borrowed rewrite event stream differed.");
  arena_t *bscratch = arena_new(8192, 4096);
  kdl_parser_t *bp = kdl_parser_init(arena, bscratch, src, &opts, &err);
  kdl_event_t be = {0};
  HTILS_TEST_ASSERT(bp != null && kdl_parser_next(bp, &be, &err) &&
                        be.type == KDL_EVENT_START_NODE &&
                        be.as.node.name.base == src->base &&
                        be.as.node.name.len == 4,
                    "Borrowed rewrite did not preserve source slices.");
  HTILS_TEST_ASSERT(kdl_validate(arena, src, &opts, &err),
                    "Borrowed rewrite validation failed.");

  u64 used = arena_get_stats(arena).used;
  HTILS_TEST_ASSERT(kdl_validate(arena, src, null, &err),
                    "Strict validation failed.");
  HTILS_TEST_ASSERT(arena_get_stats(arena).used == used,
                    "Strict validation allocated arena bytes.");
  opts = (kdl_parse_options_t){.rewrite = test_kdl_rewrite_prefix,
                               .rewrite_user = (void *)"// c\n"};
  HTILS_TEST_ASSERT(kdl_validate(arena, src, &opts, &err),
                    "Prefix rewrite validation failed.");
  HTILS_TEST_ASSERT(arena_get_stats(arena).used == used,
                    "Rewrite validation did not roll back arena bytes.");

  const string *bad_src = HTILS_STR("node \"unterminated");
  opts = (kdl_parse_options_t){.rewrite = test_kdl_rewrite_prefix,
                               .rewrite_user = (void *)"// c\n"};
  HTILS_TEST_ASSERT(!kdl_validate(arena, bad_src, &opts, &err) &&
                        err.offset == 10 && err.line == 2 && err.column == 6,
                    "Rewritten source error location was wrong.");
  HTILS_TEST_ASSERT(!test_kdl_parse_ok(arena, bad_src, &opts, &err) &&
                        err.offset == 10 && err.line == 2 && err.column == 6,
                    "Parser rewritten source error location was wrong.");

  opts = (kdl_parse_options_t){.rewrite = test_kdl_rewrite_fail,
                               .rewrite_user = (void *)"nope"};
  err = (kdl_error_t){0};
  arena_t *scratch = arena_new(KiB(256), KiB(64));
  HTILS_TEST_ASSERT(kdl_parser_init(arena, scratch, src, &opts, &err) == null &&
                        err.message != null &&
                        strcmp(err.message, "nope") == 0 && err.offset == 7 &&
                        err.line == 3 && err.column == 2,
                    "Parser hook failure was not propagated.");
  err = (kdl_error_t){0};
  HTILS_TEST_ASSERT(!kdl_validate(arena, src, &opts, &err) &&
                        err.message != null &&
                        strcmp(err.message, "nope") == 0 && err.offset == 7 &&
                        err.line == 3 && err.column == 2,
                    "Validator hook failure was not propagated.");
  arena_free(scratch);

  opts = (kdl_parse_options_t){.rewrite = test_kdl_rewrite_fail,
                               .rewrite_user = null};
  err = (kdl_error_t){0};
  HTILS_TEST_ASSERT(!kdl_validate(arena, src, &opts, &err) &&
                        err.message != null &&
                        strcmp(err.message, "rewrite failed") == 0 &&
                        err.offset == 0 && err.line == 1 && err.column == 1,
                    "Hook failure without error was not defaulted.");
  opts = (kdl_parse_options_t){.rewrite = test_kdl_rewrite_invalid};
  err = (kdl_error_t){0};
  HTILS_TEST_ASSERT(
      !kdl_validate(arena, src, &opts, &err) && err.message != null &&
          strcmp(err.message, "rewrite returned invalid source") == 0,
      "Invalid rewritten source was not rejected.");
  opts = (kdl_parse_options_t){.rewrite = test_kdl_rewrite_empty};
  HTILS_TEST_ASSERT(kdl_validate(arena, src, &opts, &err),
                    "Empty rewritten source was not accepted.");

  const string *conjure = HTILS_STR("// true false comment\n"
                                    "/* /* true false */ false */\n"
                                    "n1 true false truex x.true\n"
                                    "n2 \"true\" #\"false\"# ##\"true\"##\n"
                                    "n3 \"\"\"\n"
                                    "  true\n"
                                    "  \"\"\"\n"
                                    "n4 #\"\"\"\n"
                                    "  false\n"
                                    "  \"\"\"#\n"
                                    "n5 p=true q=false\n"
                                    "n6 #true #false\n");
  HTILS_TEST_ASSERT(!kdl_validate(arena, conjure, null, &err),
                    "Strict parser accepted bare booleans.");
  opts = (kdl_parse_options_t){.rewrite = test_kdl_normalize_bare_bools};
  HTILS_TEST_ASSERT(kdl_validate(arena, conjure, &opts, &err),
                    "Bare-boolean hook output did not validate.");
  test_kdl_snap_t cev[48];
  n = test_kdl_collect(arena, conjure, &opts, cev, 48, &err);
  HTILS_TEST_ASSERT(n == 25, "Dialect event count was wrong.");
  HTILS_TEST_ASSERT(
      cev[1].type == KDL_EVENT_ARGUMENT &&
          cev[1].value.type == KDL_VALUE_BOOL && cev[1].value.as.boolean &&
          cev[2].type == KDL_EVENT_ARGUMENT &&
          cev[2].value.type == KDL_VALUE_BOOL && !cev[2].value.as.boolean,
      "Bare booleans were not replaced as values.");
  HTILS_TEST_ASSERT(cev[3].value.type == KDL_VALUE_STRING &&
                        test_kdl_str_eq(cev[3].value.as.text, "truex") &&
                        cev[4].value.type == KDL_VALUE_STRING &&
                        test_kdl_str_eq(cev[4].value.as.text, "x.true"),
                    "Partial boolean identifiers were rewritten.");
  HTILS_TEST_ASSERT(cev[7].value.type == KDL_VALUE_STRING &&
                        test_kdl_str_eq(cev[7].value.as.text, "true") &&
                        cev[8].value.type == KDL_VALUE_STRING &&
                        test_kdl_str_eq(cev[8].value.as.text, "false") &&
                        cev[9].value.type == KDL_VALUE_STRING &&
                        test_kdl_str_eq(cev[9].value.as.text, "true"),
                    "Raw or quoted boolean text was rewritten.");
  HTILS_TEST_ASSERT(cev[12].value.type == KDL_VALUE_STRING &&
                        test_kdl_str_eq(cev[12].value.as.text, "true") &&
                        cev[15].value.type == KDL_VALUE_STRING &&
                        test_kdl_str_eq(cev[15].value.as.text, "false"),
                    "Multiline boolean text was rewritten.");
  HTILS_TEST_ASSERT(
      cev[18].type == KDL_EVENT_PROPERTY &&
          test_kdl_str_eq(cev[18].name, "p") &&
          cev[18].value.type == KDL_VALUE_BOOL && cev[18].value.as.boolean &&
          cev[19].type == KDL_EVENT_PROPERTY &&
          test_kdl_str_eq(cev[19].name, "q") &&
          cev[19].value.type == KDL_VALUE_BOOL && !cev[19].value.as.boolean,
      "Bare boolean properties were not rewritten.");
  HTILS_TEST_ASSERT(
      cev[22].value.type == KDL_VALUE_BOOL && cev[22].value.as.boolean &&
          cev[23].value.type == KDL_VALUE_BOOL && !cev[23].value.as.boolean,
      "Explicit boolean keywords were corrupted.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(kdl_writer_basic) {
  string_builder_t *sb = sb_new(arena, 64);
  kdl_writer_t *w = kdl_writer_init(arena, sb, null);
  HTILS_TEST_ASSERT(w != null, "Writer init failed.");
  HTILS_TEST_ASSERT(
      kdl_writer_emit_node(w, HTILS_STR("node"), HTILS_STR("meta")),
      "Node emit failed.");
  kdl_value_t one = {.type = KDL_VALUE_INT, .as.integer = 1};
  string prop_val_text = {.base = (u8 *)"x y", .len = 3};
  kdl_value_t prop_val = {.type = KDL_VALUE_STRING, .as.text = prop_val_text};
  HTILS_TEST_ASSERT(kdl_writer_emit_arg(w, &one), "Argument emit failed.");
  HTILS_TEST_ASSERT(kdl_writer_emit_property(w, HTILS_STR("a b"), &prop_val),
                    "Property emit failed.");
  HTILS_TEST_ASSERT(kdl_writer_begin_children(w), "Begin children failed.");
  kdl_value_t yes = {.type = KDL_VALUE_BOOL, .as.boolean = true};
  HTILS_TEST_ASSERT(
      kdl_writer_emit_node(w, HTILS_STR("child"), HTILS_STR("t")) &&
          kdl_writer_emit_arg(w, &yes),
      "Child node emit failed.");
  kdl_value_t nothing = {.type = KDL_VALUE_NULL};
  HTILS_TEST_ASSERT(kdl_writer_emit_node(w, HTILS_STR("other"), null) &&
                        kdl_writer_emit_arg(w, &nothing),
                    "Null child emit failed.");
  HTILS_TEST_ASSERT(kdl_writer_end_children(w), "End children failed.");
  HTILS_TEST_ASSERT(kdl_writer_finish(w), "Writer finish failed.");
  const cstr *expect = "(meta)node 1 \"a b\"=\"x y\" {\n"
                       "    (t)child #true\n"
                       "    other #null\n"
                       "}";
  HTILS_TEST_ASSERT(test_kdl_str_eq(*sb->str, expect),
                    "Canonical writer output was wrong.");
  kdl_error_t err = {0};
  HTILS_TEST_ASSERT(kdl_validate(arena, sb->str, null, &err),
                    "Writer output did not validate.");

  kdl_write_options_t opts = {.indent = 2,
                              .quote_all_names = true,
                              .ascii_only = true,
                              .trailing_newline = true};
  string_builder_t *sb2 = sb_new(arena, 64);
  kdl_writer_t *w2 = kdl_writer_init(arena, sb2, &opts);
  kdl_value_t strv = {.type = KDL_VALUE_STRING,
                      .as.text = {.base = (u8 *)"\xc3\xa9\n\"", .len = 4}};
  kdl_value_t okv = {.type = KDL_VALUE_STRING,
                     .as.text = {.base = (u8 *)"ok", .len = 2}};
  kdl_value_t neg = {.type = KDL_VALUE_INT, .as.integer = -5};
  HTILS_TEST_ASSERT(kdl_writer_emit_node(w2, HTILS_STR("n"), HTILS_STR("t")) &&
                        kdl_writer_emit_arg(w2, &strv) &&
                        kdl_writer_emit_property(w2, HTILS_STR("p"), &okv) &&
                        kdl_writer_begin_children(w2) &&
                        kdl_writer_emit_node(w2, HTILS_STR("kid"), null) &&
                        kdl_writer_emit_arg(w2, &neg) &&
                        kdl_writer_end_children(w2) && kdl_writer_finish(w2),
                    "Option writer calls failed.");
  const cstr *expect2 = "(t)\"n\" \"\\u{e9}\\n\\\"\" \"p\"=\"ok\" {\n"
                        "  \"kid\" -5\n"
                        "}\n";
  HTILS_TEST_ASSERT(test_kdl_str_eq(*sb2->str, expect2),
                    "Option writer output was wrong.");
  HTILS_TEST_ASSERT(kdl_validate(arena, sb2->str, null, &err),
                    "Option writer output did not validate.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(kdl_writer_roundtrip) {
  const u8 utf8_bytes[] = {'h', 0xC3, 0xA9, 'l',  'l',
                           'o', ' ',  0xE2, 0x98, 0x83};
  const u8 ctrl_bytes[] = {'\b', '\f', '\n', '\r', '\t', 0x0B, 0x1F, 0x7F};
  kdl_value_t vals[40];
  u32 vn = 0;
  vals[vn++] = (kdl_value_t){.type = KDL_VALUE_NULL};
  vals[vn++] = (kdl_value_t){.type = KDL_VALUE_BOOL, .as.boolean = true};
  vals[vn++] = (kdl_value_t){.type = KDL_VALUE_BOOL, .as.boolean = false};
  vals[vn++] = (kdl_value_t){.type = KDL_VALUE_INT, .as.integer = 0};
  vals[vn++] = (kdl_value_t){.type = KDL_VALUE_INT, .as.integer = 1};
  vals[vn++] = (kdl_value_t){.type = KDL_VALUE_INT, .as.integer = -1};
  vals[vn++] = (kdl_value_t){.type = KDL_VALUE_INT, .as.integer = INT64_MAX};
  vals[vn++] = (kdl_value_t){.type = KDL_VALUE_INT, .as.integer = INT64_MIN};
  vals[vn++] = (kdl_value_t){.type = KDL_VALUE_UINT,
                             .as.unsigned_integer = 9223372036854775808ULL};
  vals[vn++] =
      (kdl_value_t){.type = KDL_VALUE_UINT, .as.unsigned_integer = UINT64_MAX};
  vals[vn++] = (kdl_value_t){.type = KDL_VALUE_REAL, .as.real = 0.0};
  vals[vn++] = (kdl_value_t){.type = KDL_VALUE_REAL, .as.real = -0.0};
  vals[vn++] = (kdl_value_t){.type = KDL_VALUE_REAL, .as.real = 1.0};
  vals[vn++] = (kdl_value_t){.type = KDL_VALUE_REAL, .as.real = -1.0};
  vals[vn++] = (kdl_value_t){.type = KDL_VALUE_REAL, .as.real = 1.5};
  vals[vn++] = (kdl_value_t){.type = KDL_VALUE_REAL, .as.real = 0.1};
  vals[vn++] = (kdl_value_t){.type = KDL_VALUE_REAL, .as.real = 1e20};
  vals[vn++] = (kdl_value_t){.type = KDL_VALUE_REAL, .as.real = 1e-20};
  vals[vn++] = (kdl_value_t){.type = KDL_VALUE_REAL, .as.real = DBL_MAX};
  vals[vn++] = (kdl_value_t){.type = KDL_VALUE_REAL, .as.real = DBL_MIN};
  vals[vn++] = (kdl_value_t){.type = KDL_VALUE_REAL, .as.real = 5e-324};
  vals[vn++] =
      (kdl_value_t){.type = KDL_VALUE_REAL, .as.real = 3.141592653589793};
  vals[vn++] = (kdl_value_t){.type = KDL_VALUE_BIG,
                             .as.text = {.base = (u8 *)"#inf", .len = 4}};
  vals[vn++] = (kdl_value_t){.type = KDL_VALUE_BIG,
                             .as.text = {.base = (u8 *)"#-inf", .len = 5}};
  vals[vn++] = (kdl_value_t){.type = KDL_VALUE_BIG,
                             .as.text = {.base = (u8 *)"#nan", .len = 4}};
  vals[vn++] = (kdl_value_t){
      .type = KDL_VALUE_BIG,
      .as.text = {.base = (u8 *)"18446744073709551616", .len = 20}};
  vals[vn++] = (kdl_value_t){
      .type = KDL_VALUE_BIG,
      .as.text = {.base = (u8 *)"0x10000000000000000", .len = 19}};
  vals[vn++] = (kdl_value_t){.type = KDL_VALUE_STRING};
  vals[vn++] = (kdl_value_t){.type = KDL_VALUE_STRING,
                             .as.text = {.base = (u8 *)"plain", .len = 5}};
  vals[vn++] =
      (kdl_value_t){.type = KDL_VALUE_STRING,
                    .as.text = {.base = (u8 *)"quote\"slash\\", .len = 12}};
  vals[vn++] = (kdl_value_t){
      .type = KDL_VALUE_STRING,
      .as.text = {.base = (u8 *)ctrl_bytes, .len = sizeof ctrl_bytes}};
  vals[vn++] = (kdl_value_t){
      .type = KDL_VALUE_STRING,
      .as.text = {.base = (u8 *)utf8_bytes, .len = sizeof utf8_bytes}};
  vals[vn++] = (kdl_value_t){.type = KDL_VALUE_INT,
                             .annotation = {.base = (u8 *)"tag name", .len = 8},
                             .as.integer = 7};
  HTILS_TEST_ASSERT(vn == 33u, "Roundtrip value count was wrong.");

  test_kdl_snap_t expect[40];
  expect[0] = (test_kdl_snap_t){.type = KDL_EVENT_START_NODE,
                                .name = {.base = (u8 *)"vals", .len = 4}};
  for (u32 i = 0; i < vn; i++)
    expect[i + 1u] =
        (test_kdl_snap_t){.type = KDL_EVENT_ARGUMENT, .value = vals[i]};
  expect[vn + 1u] = (test_kdl_snap_t){.type = KDL_EVENT_END_NODE};

  for (u32 mode = 0; mode < 2u; mode++) {
    string_builder_t *sb = sb_new(arena, 256);
    kdl_write_options_t opts = {.ascii_only = mode == 1u};
    kdl_writer_t *w = kdl_writer_init(arena, sb, &opts);
    HTILS_TEST_ASSERT(kdl_writer_emit_node(w, HTILS_STR("vals"), null),
                      "Roundtrip node emit failed.");
    for (u32 i = 0; i < vn; i++)
      HTILS_TEST_ASSERT(kdl_writer_emit_arg(w, &vals[i]),
                        "Roundtrip value emit failed.");
    HTILS_TEST_ASSERT(kdl_writer_finish(w), "Roundtrip writer finish failed.");
    kdl_error_t err = {0};
    HTILS_TEST_ASSERT(kdl_validate(arena, sb->str, null, &err),
                      "Roundtrip output did not validate.");
    test_kdl_snap_t got[40];
    i64 gn = test_kdl_collect(arena, sb->str, null, got, 40, &err);
    HTILS_TEST_ASSERT(gn == (i64)(vn + 2u), "Roundtrip event count differed.");
    for (u32 i = 0; i < vn + 2u; i++)
      HTILS_TEST_ASSERT(test_kdl_snap_eq(&expect[i], &got[i]),
                        "Roundtrip event value differed.");
  }

  const string *name_src = HTILS_STR(
      "\"\"\n\"true\"\n\"123\"\n\"a b\"\n\"a\\\"b\"\n\"a/b\"\n\"-inf\"\n"
      "\"a\\\\b\"\n");
  test_kdl_snap_t names[32];
  kdl_error_t err = {0};
  i64 nn = test_kdl_collect(arena, name_src, null, names, 32, &err);
  HTILS_TEST_ASSERT(nn == 16, "Name fixture event count was wrong.");
  string_builder_t *nsb = sb_new(arena, 128);
  kdl_writer_t *nw = kdl_writer_init(arena, nsb, null);
  HTILS_TEST_ASSERT(test_kdl_write_snaps(nw, names, (u32)nn),
                    "Name fixture writer failed.");
  HTILS_TEST_ASSERT(kdl_validate(arena, nsb->str, null, &err),
                    "Name fixture output did not validate.");
  test_kdl_snap_t nGot[32];
  i64 ngn = test_kdl_collect(arena, nsb->str, null, nGot, 32, &err);
  HTILS_TEST_ASSERT(ngn == nn, "Name fixture roundtrip count differed.");
  for (u32 i = 0; i < (u32)nn; i++)
    HTILS_TEST_ASSERT(test_kdl_snap_eq(&names[i], &nGot[i]),
                      "Name fixture roundtrip differed.");

  return HTILS_TEST_PASS;
}

HTILS_TEST(kdl_writer_failures) {
  string_builder_t *sb = sb_new(arena, 8);
  sb_append_cstr(sb, "keep");
  u64 start_len = sb->str->len;
  u64 start_cap = sb->cap;
  u8 *start_base = sb->str->base;
  kdl_writer_t *w = kdl_writer_init(arena, sb, null);
  kdl_value_t ok = {.type = KDL_VALUE_INT, .as.integer = 1};
  kdl_value_t bad_type = {.type = (kdl_value_type_t)99};
  kdl_value_t nan_v = {.type = KDL_VALUE_REAL, .as.real = NAN};
  kdl_value_t inf_v = {.type = KDL_VALUE_REAL, .as.real = INFINITY};
  kdl_value_t bad_big = {.type = KDL_VALUE_BIG,
                         .as.text = {.base = (u8 *)"123", .len = 3}};
  kdl_value_t bad_big2 = {.type = KDL_VALUE_BIG,
                          .as.text = {.base = (u8 *)"#bogus", .len = 6}};
  kdl_value_t bad_utf8 = {.type = KDL_VALUE_STRING,
                          .as.text = {.base = (u8 *)"\xff", .len = 1}};
  string bad_name = {.base = (u8 *)"\xff", .len = 1};
  string null_name = {.base = null, .len = 1};

  HTILS_TEST_ASSERT(kdl_writer_emit_node(w, HTILS_STR("valid name"), null) &&
                        kdl_writer_emit_arg(w, &ok),
                    "Initial valid writer calls failed.");
  HTILS_TEST_ASSERT(!kdl_writer_emit_arg(w, &bad_type),
                    "Unknown value type did not fail.");
  HTILS_TEST_ASSERT(sb->str->len == start_len && sb->cap == start_cap &&
                        sb->str->base == start_base &&
                        memcmp(sb->str->base, "keep", 4) == 0,
                    "Writer failure did not roll back the builder.");
  HTILS_TEST_ASSERT(!kdl_writer_emit_node(w, HTILS_STR("more"), null) &&
                        !kdl_writer_finish(w),
                    "Failed writer accepted more calls.");

  struct {
    kdl_value_t *value;
    string *name;
  } bads[7] = {
      {&nan_v, null},     {&inf_v, null},    {&bad_big, null},
      {&bad_big2, null},  {&bad_utf8, null}, {null, &bad_name},
      {null, &null_name},
  };
  for (u32 i = 0; i < 7u; i++) {
    string_builder_t *bsb = sb_new(arena, 8);
    sb_append_cstr(bsb, "keep");
    u64 blen = bsb->str->len;
    u8 *bbase = bsb->str->base;
    kdl_writer_t *bw = kdl_writer_init(arena, bsb, null);
    HTILS_TEST_ASSERT(kdl_writer_emit_node(bw, HTILS_STR("ok"), null) &&
                          kdl_writer_emit_arg(bw, &ok),
                      "Setup writer calls failed.");
    b32 result;
    if (bads[i].value != null)
      result = kdl_writer_emit_arg(bw, bads[i].value);
    else
      result = kdl_writer_emit_node(bw, bads[i].name, null);
    HTILS_TEST_ASSERT(!result, "Invalid writer value or name succeeded.");
    HTILS_TEST_ASSERT(bsb->str->len == blen && bsb->str->base == bbase &&
                          memcmp(bsb->str->base, "keep", 4) == 0,
                      "Failure did not restore the original builder.");
    HTILS_TEST_ASSERT(!kdl_writer_finish(bw),
                      "Failed builder writer finished.");
  }

  string_builder_t *csb = sb_new(arena, 16);
  kdl_writer_t *cw = kdl_writer_init(arena, csb, null);
  HTILS_TEST_ASSERT(!kdl_writer_emit_arg(cw, &ok),
                    "Argument before node succeeded.");
  HTILS_TEST_ASSERT(!kdl_writer_finish(cw), "Failed writer finish succeeded.");

  string_builder_t *dsb = sb_new(arena, 16);
  kdl_writer_t *dw = kdl_writer_init(arena, dsb, null);
  HTILS_TEST_ASSERT(!kdl_writer_end_children(dw),
                    "End children at top failed to reject.");
  HTILS_TEST_ASSERT(!kdl_writer_finish(dw),
                    "End children failure did not poison writer.");

  string_builder_t *esb = sb_new(arena, 16);
  kdl_writer_t *ew = kdl_writer_init(arena, esb, null);
  HTILS_TEST_ASSERT(kdl_writer_emit_node(ew, HTILS_STR("n"), null) &&
                        kdl_writer_begin_children(ew),
                    "Begin children setup failed.");
  HTILS_TEST_ASSERT(!kdl_writer_emit_arg(ew, &ok) &&
                        !kdl_writer_emit_property(ew, HTILS_STR("p"), &ok) &&
                        !kdl_writer_finish(ew),
                    "Arguments after children open or finish failed.");
  HTILS_TEST_ASSERT(esb->str->len == 0, "Child failure left output behind.");

  string_builder_t *fsb = sb_new(arena, 16);
  kdl_writer_t *fw = kdl_writer_init(arena, fsb, null);
  HTILS_TEST_ASSERT(kdl_writer_emit_node(fw, HTILS_STR("n"), null) &&
                        kdl_writer_finish(fw),
                    "Finish setup failed.");
  HTILS_TEST_ASSERT(!kdl_writer_emit_node(fw, HTILS_STR("after"), null),
                    "Emit after finish succeeded.");
  HTILS_TEST_ASSERT(fsb->str->len == 0,
                    "Emit after finish did not roll back output.");

  return HTILS_TEST_PASS;
}

static u64 test_kdl_rng(u64 *state) {
  u64 x = *state;
  x ^= x << 13u;
  x ^= x >> 7u;
  x ^= x << 17u;
  *state = x;
  return x;
}

HTILS_TEST(kdl_fuzz) {
  arena_t *scratch = arena_new(KiB(256), KiB(64));
  u64 scratch_start = arena_get_stats(scratch).used;
  u8 buf[256];
  u64 state = 0x9e3779b97f4a7c15ULL;
  const cstr *seeds[] = {
      "node 1 \"two\" p=#true {\n  child; other\n}\n",
      "(tag)node 0x2A 1_000 1.5e-2 #\"raw\" \"\"\"\n  a\n  \"\"\"\n",
      "// c\n/* /* n */ n */\n/- skipped { x; } n /- 9 8 p=#false\n",
      "\"\"\"\n  a\n\n    b\n  \"\"\"\n#\"\"\"\n raw\n \"\"\"#\n",
      "a b c\n/- {\n x\n} \n",
  };
  for (u32 iter = 0; iter < 700u; iter++) {
    u64 len = 0;
    if (iter < 5u) {
      const cstr *seed = seeds[iter];
      len = (u64)strlen(seed);
      memcpy(buf, seed, len);
    } else if (iter < 350u) {
      len = test_kdl_rng(&state) % 160u;
      for (u64 i = 0; i < len; i++)
        buf[i] = (u8)(test_kdl_rng(&state) >> 24u);
    } else {
      const cstr *seed = seeds[iter % 5u];
      len = (u64)strlen(seed);
      memcpy(buf, seed, len);
      u32 muts = 1u + (u32)(test_kdl_rng(&state) % 4u);
      for (u32 m = 0; m < muts && len > 0; m++) {
        u32 kind = (u32)(test_kdl_rng(&state) % 3u);
        u64 pos = test_kdl_rng(&state) % len;
        if (kind == 0)
          buf[pos] = (u8)(test_kdl_rng(&state) >> 24u);
        else if (kind == 1 && len < sizeof buf)
          buf[pos] = (u8)("{}[]\"#\\/-;= \n"[test_kdl_rng(&state) % 13u]);
        else if (len > 1) {
          memmove(buf + pos, buf + pos + 1u, len - pos - 1u);
          len--;
        }
      }
    }
    if (len > sizeof buf)
      len = sizeof buf;

    string s = {.base = buf, .len = len};
    temp_arena_t ta = temp_arena_new(arena);
    arena_dealloc_to(scratch, scratch_start);
    kdl_error_t ve = {0}, pe = (kdl_error_t){0};
    b32 v = kdl_validate(ta.arena, &s, null, &ve);
    kdl_parser_t *p = kdl_parser_init(ta.arena, scratch, &s, null, &pe);
    HTILS_TEST_ASSERT(p != null, "Fuzz parser init failed.");
    kdl_event_t e;
    b32 p_ok = true;
    u32 events = 0;
    for (;;) {
      if (!kdl_parser_next(p, &e, &pe)) {
        p_ok = false;
        break;
      }
      if (e.type == KDL_EVENT_EOF)
        break;
      events++;
      HTILS_TEST_ASSERT(events < 4096u, "Fuzz parser did not terminate.");
    }
    HTILS_TEST_ASSERT(v == p_ok, "Fuzz validator/parser disagreed.");
    if (!v) {
      HTILS_TEST_ASSERT(ve.message != null && pe.message != null &&
                            strcmp(ve.message, pe.message) == 0 &&
                            ve.offset == pe.offset && ve.line == pe.line &&
                            ve.column == pe.column,
                        "Fuzz error details disagreed.");
    }
    temp_arena_free(ta);
  }
  arena_free(scratch);
  return HTILS_TEST_PASS;
}

HTILS_TEST(kdl_api_edges) {
  kdl_error_t err = {(const cstr *)"stale", 9, 9, 9};
  const string empty = {0};
  HTILS_TEST_ASSERT(kdl_validate(arena, &empty, null, &err) &&
                        err.message == null && err.offset == 0,
                    "Empty document did not validate cleanly.");
  HTILS_TEST_ASSERT(kdl_validate(arena, &empty, null, null),
                    "Validator rejected null error pointer.");

  arena_t *scratch = arena_new(KiB(256), KiB(64));
  kdl_parser_t *p = kdl_parser_init(arena, scratch, &empty, null, null);
  HTILS_TEST_ASSERT(p != null, "Null error parser init failed.");
  kdl_event_t ev = {.type = (kdl_event_type_t)77};
  HTILS_TEST_ASSERT(kdl_parser_next(p, &ev, null) && ev.type == KDL_EVENT_EOF,
                    "Empty parser did not emit EOF.");
  HTILS_TEST_ASSERT(kdl_parser_next(p, &ev, null) && ev.type == KDL_EVENT_EOF,
                    "Repeated EOF did not return EOF.");
  arena_free(scratch);

  const string *bom = HTILS_STR("\xEF\xBB\xBFnode 1\n");
  HTILS_TEST_ASSERT(kdl_validate(arena, bom, null, &err),
                    "Leading BOM was rejected.");
  const u8 bad_bom[] = {'n', 'o', 'd', 'e', ' ', 0xEF, 0xBB, 0xBF, '\n'};
  string bb = {.base = (u8 *)bad_bom, .len = sizeof bad_bom};
  HTILS_TEST_ASSERT(!kdl_validate(arena, &bb, null, &err),
                    "Middle BOM was accepted.");

  const string *bad = HTILS_STR("node \"unterminated");
  scratch = arena_new(KiB(256), KiB(64));
  p = kdl_parser_init(arena, scratch, bad, null, &err);
  kdl_error_t e1 = {0};
  HTILS_TEST_ASSERT(p != null && kdl_parser_next(p, &ev, &e1) &&
                        ev.type == KDL_EVENT_START_NODE,
                    "Parser did not open unterminated-string node.");
  HTILS_TEST_ASSERT(!kdl_parser_next(p, &ev, &e1) && e1.message != null &&
                        e1.offset == 5,
                    "Parser did not fail on unterminated string.");
  kdl_event_t sentinel = {.type = (kdl_event_type_t)55};
  kdl_error_t e2 = {0};
  HTILS_TEST_ASSERT(!kdl_parser_next(p, &sentinel, &e2) &&
                        sentinel.type == (kdl_event_type_t)55 &&
                        e2.message != null && e2.offset == e1.offset &&
                        e2.line == e1.line && e2.column == e1.column,
                    "Failed parser was not sticky.");
  arena_free(scratch);

  const string *comment_only = HTILS_STR("// only a comment");
  HTILS_TEST_ASSERT(kdl_validate(arena, comment_only, null, &err),
                    "Comment-only document did not validate.");

  return HTILS_TEST_PASS;
}

int main(int argc, cstr **argv) {
  arena_t *arena = arena_new(MiB(1), KiB(128));
  u32 failures = 0;
  u32 skips = 0;
  u32 test_count = 0;

  HTILS_TEST_RUN(test_assert_eq);

  HTILS_TEST_RUN(string_new);
  HTILS_TEST_RUN(string_dup);
  HTILS_TEST_RUN(string_from_cstr);
  HTILS_TEST_RUN(string_to_cstr);
  HTILS_TEST_RUN(string_dup_to_cstr);
  HTILS_TEST_RUN(string_concat);
  HTILS_TEST_RUN(string_concatb);
  HTILS_TEST_RUN(string_concatf);
  HTILS_TEST_RUN(string_builder);
  HTILS_TEST_RUN(stringcmp);
  HTILS_TEST_RUN(stringcmpb);
  HTILS_TEST_RUN(string_trim);
  HTILS_TEST_RUN(string_trim_left);
  HTILS_TEST_RUN(string_trim_right);
  HTILS_TEST_RUN(string_trim_all_whitespace);
  HTILS_TEST_RUN(string_findc);
  HTILS_TEST_RUN(string_find_sstr);

  HTILS_TEST_RUN(da_new);
  HTILS_TEST_RUN(da_append);
  HTILS_TEST_RUN(da_pop);
  HTILS_TEST_RUN(da_last);
  HTILS_TEST_RUN(da_clear);
  HTILS_TEST_RUN(da_insert);
  HTILS_TEST_RUN(da_remove_at);
  HTILS_TEST_RUN(da_find);

  HTILS_TEST_RUN(string_split);
  HTILS_TEST_RUN(string_split_blanks);

  HTILS_TEST_RUN(string_replace);
  HTILS_TEST_RUN(string_join);
  HTILS_TEST_RUN(string_to_lower);
  HTILS_TEST_RUN(string_to_upper);

#ifndef HTILS_THREAD_SAFE

  HTILS_TEST_RUN(arena_free);
  HTILS_TEST_RUN(arena_alloc);
  HTILS_TEST_RUN(arena_dealloc);
  HTILS_TEST_RUN(arena_dealloc_to);
  HTILS_TEST_RUN(arena_clear);
  HTILS_TEST_RUN(arena_clear_decommits);

  HTILS_TEST_RUN(temp_arena_new);
  HTILS_TEST_RUN(temp_arena_free);

#else

  HTILS_TEST_RUN(arena_free_atomic);
  HTILS_TEST_RUN(arena_alloc_atomic);
  HTILS_TEST_RUN(arena_dealloc_atomic);
  HTILS_TEST_RUN(arena_dealloc_to_atomic);
  HTILS_TEST_RUN(arena_clear_atomic);
  HTILS_TEST_RUN(arena_clear_decommits_atomic);

  HTILS_TEST_RUN(temp_arena_new_atomic);
  HTILS_TEST_RUN(temp_arena_free_atomic);

  HTILS_TEST_RUN(worker_spawn_join);
  HTILS_TEST_RUN(worker_join_not_started);
  HTILS_TEST_RUN(worker_task_to_done);
  HTILS_TEST_RUN(worker_task_stop);
  HTILS_TEST_RUN(worker_task_pause);
  HTILS_TEST_RUN(worker_result_survives);

#endif

  HTILS_TEST_RUN(arena_get_stats);
  HTILS_TEST_RUN(arena_print_stats);

  HTILS_TEST_RUN(stringmap_new);
  HTILS_TEST_RUN(stringmap_insert);
  HTILS_TEST_RUN(stringmap_kill);
  HTILS_TEST_RUN(stringmap_get);
  HTILS_TEST_RUN(stringmap_get_after_kill);
  HTILS_TEST_RUN(stringmap_foreach);

  HTILS_TEST_RUN(path_canonical);
  HTILS_TEST_RUN(path_basename);
  HTILS_TEST_RUN(path_dirname);
  HTILS_TEST_RUN(path_extension);
  HTILS_TEST_RUN(path_stem);
  HTILS_TEST_RUN(path_join);
  HTILS_TEST_RUN(path_normalize);
  HTILS_TEST_RUN(list_dir);
  HTILS_TEST_RUN(make_dir);
  HTILS_TEST_RUN(remove_dir);
  HTILS_TEST_RUN(file_exists);
  HTILS_TEST_RUN(dir_exists);

  HTILS_TEST_RUN(file_size_stream);
  HTILS_TEST_RUN(file_size);
  HTILS_TEST_RUN(read_file_from_stream);
  HTILS_TEST_RUN(read_file);
  HTILS_TEST_RUN(read_file_empty);
  HTILS_TEST_RUN(read_file_from_stream_bytes);
  HTILS_TEST_RUN(read_file_bytes);
  HTILS_TEST_RUN(write_to_file_stream);
  HTILS_TEST_RUN(write_to_file);
  HTILS_TEST_RUN(write_to_file_bytes);
  HTILS_TEST_RUN(write_to_file_stream_bytes);

  HTILS_TEST_RUN(dotenv_load);
  HTILS_TEST_RUN(dotenv_empty_value);
  HTILS_TEST_RUN(dotenv_expansion);

  HTILS_TEST_RUN(cli_new);
  HTILS_TEST_RUN(cli_add);
  HTILS_TEST_RUN(parse_cli);
  HTILS_TEST_RUN(parse_cli_short_whole);
  HTILS_TEST_RUN(cli_help);

  HTILS_TEST_RUN(sort_patterns);
  HTILS_TEST_RUN(sort_stable_patterns);
  HTILS_TEST_RUN(sort_random_matches_qsort);
  HTILS_TEST_RUN(sort_stable_keyed);
  HTILS_TEST_RUN(stringcmpl_ordering);
  HTILS_TEST_RUN(string_darray_sort);

  HTILS_TEST_RUN(math_scalars);
  HTILS_TEST_RUN(math_vectors);
  HTILS_TEST_RUN(math_matrices);
  HTILS_TEST_RUN(math_quat);

  HTILS_TEST_RUN(json_parse_scalars);
  HTILS_TEST_RUN(json_parse_reals);
  HTILS_TEST_RUN(json_parse_strings);
  HTILS_TEST_RUN(json_parse_containers);
  HTILS_TEST_RUN(json_parse_errors);
  HTILS_TEST_RUN(json_write_basic);
  HTILS_TEST_RUN(json_write_failures);
  HTILS_TEST_RUN(json_write_pretty);
  HTILS_TEST_RUN(jsonc_parse);
  HTILS_TEST_RUN(jsonc_write);
  HTILS_TEST_RUN(jsonc_write_pretty);
  HTILS_TEST_RUN(json_big_numbers);

  HTILS_TEST_RUN(xml_parse_basic);
  HTILS_TEST_RUN(xml_parse_text_entities);
  HTILS_TEST_RUN(xml_parse_attributes);
  HTILS_TEST_RUN(xml_parse_encoding);
  HTILS_TEST_RUN(xml_parse_doctype);
  HTILS_TEST_RUN(xml_parse_errors);

  HTILS_TEST_RUN(kdl_parse_basic);
  HTILS_TEST_RUN(kdl_parse_values);
  HTILS_TEST_RUN(kdl_parse_strings);
  HTILS_TEST_RUN(kdl_parse_comments_slashdash);
  HTILS_TEST_RUN(kdl_depth_and_number_limits);
  HTILS_TEST_RUN(kdl_validator_matches_parser);
  HTILS_TEST_RUN(kdl_rewrite_and_dialect);
  HTILS_TEST_RUN(kdl_writer_basic);
  HTILS_TEST_RUN(kdl_writer_roundtrip);
  HTILS_TEST_RUN(kdl_writer_failures);
  HTILS_TEST_RUN(kdl_fuzz);
  HTILS_TEST_RUN(kdl_api_edges);

  htils_cli_t *cli =
      cli_new(arena, argc, argv, HTILS_STR("Test cli"),
              HTILS_STR("This is a test cli program for testing cli.h"));

  cli_add(cli, HTILS_STR("test"), HTILS_STR("Test option"), false);
  cli_add(cli, HTILS_STR("other_test"), HTILS_STR("Test option 2"), true);

  i16 opt;
  while ((opt = parse_cli(cli)) != -1) {
    switch (opt) {
    case 't':
      printf("test\n");
      break;
    case 'o':
      printf("other_test: %s\n", cli->optarg);
      break;
    case '?':
      printf("Unknown option: %c\n", cli->optopt);
      cli->usage(cli, argv);
      break;
    case ':':
      switch (cli->optopt) {
      case 'o':
        printf("Option \"o\" requires an argument\n");
        break;
      default:
        printf("Unknown option: %c\n", cli->optopt);
        break;
      }
      break;
    case ';':
      switch (cli->optopt) {
      case 't':
        printf("Option t doesn't require an argument\n");
        break;
      default:
        printf("Unknown option: %c\n", cli->optopt);
        break;
      }
      break;
    default:
      printf("Unexpected option: %c\n", opt);
      break;
    }
  }

  for (i64 i = cli->optidx; i < cli->argc; i++)
    printf("Positional arg: %s\n", cli->argv[i]);

  HTILS_TEST_RESULT();
}
