/***********************************/

#include <float.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#if defined(_MSC_VER)
#include <intrin.h>
#define JSON_FORCE_INLINE __forceinline
#elif defined(__GNUC__) || defined(__clang__)
#define JSON_FORCE_INLINE inline __attribute__((always_inline))
#else
#define JSON_FORCE_INLINE inline
#endif

#include <htils/arena.h>
#include <htils/assert.h>
#include <htils/basictypes.h>
#include <htils/json.h>
#include <htils/string.h>
#include <htils/string_builder.h>

/***********************************/

/** The deepest array or object nesting accepted by the parser. */
#define JSON_MAX_DEPTH 512u

/** The longest numeric token accepted before conversion. */
#define JSON_MAX_NUMBER 512u

/** The number of values allocated per arena block. */
#define JSON_NODE_BLOCK 32u

/** The first capacity of an object's entry array. */
#define JSON_OBJECT_MIN_CAP 8u

/** The number of entries before an object builds a hash table. */
#define JSON_OBJECT_TABLE_MIN 8u

/** The first capacity of an array's element array. */
#define JSON_ARRAY_MIN_CAP 4u

/**
 * @brief The hidden capacity and hash table of an object.
 *
 * @details Sits immediately before the public entry array in an arena
 * allocation so \ref json_object_t stays small and friendly to inspect.
 */
typedef struct json_object_header {
  u64 cap;       /**< Allocated entry slots. */
  u64 table_len; /**< Number of hash slots, or `0` when not built. */
  u32 *slots;    /**< Hash slot indexes plus one, or `null`. */
} json_object_header_t;

//
//
//

/**
 * @brief One arena block holding an object header and its entries.
 */
typedef struct json_object_block {
  json_object_header_t header;    /**< Hidden object metadata. */
  json_object_entry_t entries[1]; /**< First entry, followed by the rest. */
} json_object_block_t;

//
//
//

/**
 * @brief Mutable state for one parse call.
 */
typedef struct json_parser {
  arena_t *arena;      /**< Arena all result allocations come from. */
  const u8 *base;      /**< Input bytes. */
  u64 len;             /**< Input length in bytes. */
  u64 pos;             /**< Current read offset. */
  b32 jsonc;           /**< Accept comments and single-quoted strings. */
  b32 big;             /**< Preserve out-of-range numbers as JSON_BIG. */
  const cstr *message; /**< First error message, or `null`. */
  u64 offset;          /**< First error byte offset. */
  json_value_t *block; /**< Current value block. */
  u64 block_used;      /**< Values used in the current block. */
  u8 *scratch;         /**< Current string slab cursor. */
  u64 scratch_left;    /**< Bytes left in the current string slab. */
  json_comment_list_t pending; /**< Comments skipped but not attached yet. */
  u64 pending_cap;             /**< Allocated slots in @c pending. */
} json_parser_t;

//
//
//

/**
 * @brief Mutable output state for one write call.
 *
 * @details Writes into the builder's current buffer until a growth is needed,
 * then allocates a larger buffer from the arena. The builder is only updated
 * on commit, so a failed write leaves it untouched.
 */
typedef struct json_writer {
  arena_t *arena;       /**< Arena used for buffer growth. */
  u8 *base;             /**< Current output buffer. */
  u8 *cursor;           /**< Next output byte. */
  u8 *end;              /**< One past the last capacity byte. */
  b32 failed;           /**< Set when the output size overflows. */
  b32 jsonc;            /**< Emit attached JSONC comments. */
  b32 pretty;           /**< Emit newlines and indentation. */
  b32 trailing_newline; /**< Append one newline after the root value. */
  u32 indent_width;     /**< Spaces per indent level, or `0` for two. */
  json_indent_kind_t indent_kind; /**< Indentation unit per level. */
  json_newline_kind_t newline;    /**< Line ending for pretty output. */
  json_colon_style_t colon_style; /**< Spacing after a key's colon. */
} json_writer_t;

//
//
//

/**
 * @brief A 64-bit floating point mantissa and binary exponent.
 *
 * @details Used by the Grisu2 decimal conversion path.
 */
typedef struct json_diy_fp {
  u64 f; /**< Normalized mantissa. */
  i32 e; /**< Binary exponent. */
} json_diy_fp_t;

//
//
//

/**
 * @brief One container frame for the iterative writer.
 */
typedef struct json_write_frame {
  const json_value_t *container; /**< The array or object being written. */
  u64 index;                     /**< The next child index to write. */
} json_write_frame_t;

//
//
//

/**
 * @brief One pretty-writer container frame on the explicit stack.
 */
typedef struct json_write_frame_pretty {
  const json_value_t *container; /**< The array or object being written. */
  u64 index;                     /**< The next child index to write. */
  b32 comma_emitted; /**< Comma for the current child was emitted early. */
} json_write_frame_pretty_t;

//
//
//

/**
 * @brief The comment list selected on a \ref json_value_t.
 */
typedef enum json_comment_slot {
  JSON_COMMENT_SLOT_LEADING,  /**< Comments before the value. */
  JSON_COMMENT_SLOT_TRAILING, /**< Comments after the value. */
  JSON_COMMENT_SLOT_INNER,    /**< Comments before a container close. */
} json_comment_slot_t;

//
//
//

/**
 * @brief Two-digit decimal pairs used by the writer.
 */
static const cstr json_digits_lut[] =
    "0001020304050607080910111213141516171819"
    "2021222324252627282930313233343536373839"
    "4041424344454647484950515253545556575859"
    "6061626364656667686970717273747576777879"
    "8081828384858687888990919293949596979899";

//
//
//

/**
 * @brief Cached powers of ten for the Grisu2 conversion.
 */
static const u64 json_cached_f[87] = {
    UINT64_C(0xfa8fd5a0081c0288), UINT64_C(0xbaaee17fa23ebf76),
    UINT64_C(0x8b16fb203055ac76), UINT64_C(0xcf42894a5dce35ea),
    UINT64_C(0x9a6bb0aa55653b2d), UINT64_C(0xe61acf033d1a45df),
    UINT64_C(0xab70fe17c79ac6ca), UINT64_C(0xff77b1fcbebcdc4f),
    UINT64_C(0xbe5691ef416bd60c), UINT64_C(0x8dd01fad907ffc3c),
    UINT64_C(0xd3515c2831559a83), UINT64_C(0x9d71ac8fada6c9b5),
    UINT64_C(0xea9c227723ee8bcb), UINT64_C(0xaecc49914078536d),
    UINT64_C(0x823c12795db6ce57), UINT64_C(0xc21094364dfb5637),
    UINT64_C(0x9096ea6f3848984f), UINT64_C(0xd77485cb25823ac7),
    UINT64_C(0xa086cfcd97bf97f4), UINT64_C(0xef340a98172aace5),
    UINT64_C(0xb23867fb2a35b28e), UINT64_C(0x84c8d4dfd2c63f3b),
    UINT64_C(0xc5dd44271ad3cdba), UINT64_C(0x936b9fcebb25c996),
    UINT64_C(0xdbac6c247d62a584), UINT64_C(0xa3ab66580d5fdaf6),
    UINT64_C(0xf3e2f893dec3f126), UINT64_C(0xb5b5ada8aaff80b8),
    UINT64_C(0x87625f056c7c4a8b), UINT64_C(0xc9bcff6034c13053),
    UINT64_C(0x964e858c91ba2655), UINT64_C(0xdff9772470297ebd),
    UINT64_C(0xa6dfbd9fb8e5b88f), UINT64_C(0xf8a95fcf88747d94),
    UINT64_C(0xb94470938fa89bcf), UINT64_C(0x8a08f0f8bf0f156b),
    UINT64_C(0xcdb02555653131b6), UINT64_C(0x993fe2c6d07b7fac),
    UINT64_C(0xe45c10c42a2b3b06), UINT64_C(0xaa242499697392d3),
    UINT64_C(0xfd87b5f28300ca0e), UINT64_C(0xbce5086492111aeb),
    UINT64_C(0x8cbccc096f5088cc), UINT64_C(0xd1b71758e219652c),
    UINT64_C(0x9c40000000000000), UINT64_C(0xe8d4a51000000000),
    UINT64_C(0xad78ebc5ac620000), UINT64_C(0x813f3978f8940984),
    UINT64_C(0xc097ce7bc90715b3), UINT64_C(0x8f7e32ce7bea5c70),
    UINT64_C(0xd5d238a4abe98068), UINT64_C(0x9f4f2726179a2245),
    UINT64_C(0xed63a231d4c4fb27), UINT64_C(0xb0de65388cc8ada8),
    UINT64_C(0x83c7088e1aab65db), UINT64_C(0xc45d1df942711d9a),
    UINT64_C(0x924d692ca61be758), UINT64_C(0xda01ee641a708dea),
    UINT64_C(0xa26da3999aef774a), UINT64_C(0xf209787bb47d6b85),
    UINT64_C(0xb454e4a179dd1877), UINT64_C(0x865b86925b9bc5c2),
    UINT64_C(0xc83553c5c8965d3d), UINT64_C(0x952ab45cfa97a0b3),
    UINT64_C(0xde469fbd99a05fe3), UINT64_C(0xa59bc234db398c25),
    UINT64_C(0xf6c69a72a3989f5c), UINT64_C(0xb7dcbf5354e9bece),
    UINT64_C(0x88fcf317f22241e2), UINT64_C(0xcc20ce9bd35c78a5),
    UINT64_C(0x98165af37b2153df), UINT64_C(0xe2a0b5dc971f303a),
    UINT64_C(0xa8d9d1535ce3b396), UINT64_C(0xfb9b7cd9a4a7443c),
    UINT64_C(0xbb764c4ca7a44410), UINT64_C(0x8bab8eefb6409c1a),
    UINT64_C(0xd01fef10a657842c), UINT64_C(0x9b10a4e5e9913129),
    UINT64_C(0xe7109bfba19c0c9d), UINT64_C(0xac2820d9623bf429),
    UINT64_C(0x80444b5e7aa7cf85), UINT64_C(0xbf21e44003acdd2d),
    UINT64_C(0x8e679c2f5e44ff8f), UINT64_C(0xd433179d9c8cb841),
    UINT64_C(0x9e19db92b4e31ba9), UINT64_C(0xeb96bf6ebadf77d9),
    UINT64_C(0xaf87023b9bf0ee6b),
};

//
//
//

/**
 * @brief Binary exponents of \ref json_cached_f.
 */
static const i16 json_cached_e[87] = {
    -1220, -1193, -1166, -1140, -1113, -1087, -1060, -1034, -1007, -980, -954,
    -927,  -901,  -874,  -847,  -821,  -794,  -768,  -741,  -715,  -688, -661,
    -635,  -608,  -582,  -555,  -529,  -502,  -475,  -449,  -422,  -396, -369,
    -343,  -316,  -289,  -263,  -236,  -210,  -183,  -157,  -130,  -103, -77,
    -50,   -24,   3,     30,    56,    83,    109,   136,   162,   189,  216,
    242,   269,   295,   322,   348,   375,   402,   428,   455,   481,  508,
    534,   561,   588,   614,   641,   667,   694,   720,   747,   774,  800,
    827,   853,   880,   907,   933,   960,   986,   1013,  1039,  1066,
};

//
//
//

/**
 * @brief Checks a word for any zero byte.
 *
 * @pre @c word is an arbitrary 64-bit value.
 *
 * @param word The word to inspect.
 *
 * @return `true` when any byte in @c word is zero.
 */
static inline b32 json_word_has_zero(u64 word) {
  return ((word - UINT64_C(0x0101010101010101)) & ~word &
          UINT64_C(0x8080808080808080)) != 0;
}

//
//
//

/**
 * @brief Checks a word for any byte the string code must inspect closely.
 *
 * @details Matches high-bit bytes, control bytes, quotes, backslashes, and
 * bytes below 0x20.
 *
 * @pre @c word is loaded from eight string bytes.
 *
 * @param word The word to inspect.
 *
 * @return `true` when any byte needs scalar handling.
 */
static inline b32 json_word_has_special(u64 word) {
  if (word & UINT64_C(0x8080808080808080))
    return true;

  if ((word - UINT64_C(0x2020202020202020)) & UINT64_C(0x8080808080808080))
    return true;

  if (json_word_has_zero(word ^ UINT64_C(0x2222222222222222)))
    return true;

  return json_word_has_zero(word ^ UINT64_C(0x5C5C5C5C5C5C5C5C));
}

//
//
//

/**
 * @brief Checks a word for bytes needing scalar string handling with @c quote.
 *
 * @details Matches high-bit bytes, control bytes, @c quote, and backslashes.
 * The other quote byte is treated as ordinary text.
 *
 * @pre @c word is loaded from eight string bytes and @c quote is `"` or `'`.
 *
 * @param word The word to inspect.
 * @param quote The string delimiter byte.
 *
 * @return `true` when any byte needs scalar handling.
 */
static inline b32 json_word_has_special_quote(u64 word, u8 quote) {
  if (word & UINT64_C(0x8080808080808080))
    return true;

  if ((word - UINT64_C(0x2020202020202020)) & UINT64_C(0x8080808080808080))
    return true;

  u64 quotes = (u64)quote * UINT64_C(0x0101010101010101);
  if (json_word_has_zero(word ^ quotes))
    return true;

  return json_word_has_zero(word ^ UINT64_C(0x5C5C5C5C5C5C5C5C));
}

//
//
//

/**
 * @brief Checks a 32-bit word for any zero byte.
 *
 * @pre @c word is an arbitrary 32-bit value.
 *
 * @param word The word to inspect.
 *
 * @return `true` when any byte in @c word is zero.
 */
static inline b32 json_word32_has_zero(u32 word) {
  return ((word - 0x01010101u) & ~word & 0x80808080u) != 0;
}

//
//
//

/**
 * @brief Checks a 32-bit word for any byte the string writer must handle.
 *
 * @details Matches high-bit bytes, control bytes, quotes, and backslashes.
 *
 * @pre @c word is loaded from four string bytes.
 *
 * @param word The word to inspect.
 *
 * @return `true` when any byte needs slow handling.
 */
static inline b32 json_word32_has_special(u32 word) {
  if (word & 0x80808080u)
    return true;
  if ((word - 0x20202020u) & 0x80808080u)
    return true;
  if (json_word32_has_zero(word ^ 0x22222222u))
    return true;
  return json_word32_has_zero(word ^ 0x5C5C5C5Cu);
}

//
//
//

/**
 * @brief Checks whether a byte is a JSON digit.
 *
 * @pre @c c is a byte value.
 *
 * @param c The byte to check.
 *
 * @return `true` when @c c is `0` through `9`, otherwise `false`.
 */
static inline b32 json_is_digit(u8 c) { return c >= '0' && c <= '9'; }

//
//
//

/**
 * @brief Checks whether a byte is a hexadecimal digit.
 *
 * @pre @c c is a byte value.
 *
 * @param c The byte to check.
 *
 * @return `true` when @c c is a hex digit, otherwise `false`.
 */
static inline b32 json_is_hex(u8 c) {
  return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') ||
         (c >= 'A' && c <= 'F');
}

//
//
//

/**
 * @brief Converts one hexadecimal digit to its value.
 *
 * @pre @c c must be a hex digit as checked by \ref json_is_hex().
 *
 * @param c The hex digit.
 *
 * @return The digit value from 0 to 15.
 */
static inline u32 json_hex_value(u8 c) {
  if (c >= '0' && c <= '9')
    return (u32)(c - '0');

  if (c >= 'a' && c <= 'f')
    return (u32)(c - 'a') + 10u;

  return (u32)(c - 'A') + 10u;
}

//
//
//

/**
 * @brief Reads four hex digits as a 16-bit code unit.
 *
 * @pre @c p must point at four hex digits.
 *
 * @param p The four hex digits.
 *
 * @return The decoded 16-bit code unit.
 */
static inline u32 json_hex4(const u8 *p) {
  return (json_hex_value(p[0]) << 12) | (json_hex_value(p[1]) << 8) |
         (json_hex_value(p[2]) << 4) | json_hex_value(p[3]);
}

//
//
//

/**
 * @brief Measures and validates one UTF-8 sequence.
 *
 * @details Rejects overlong forms, surrogates, values above `U+10FFFF`, stray
 * continuation bytes, and truncated sequences.
 *
 * @pre @c avail must be greater than `0` and @c bytes cannot be `null`.
 *
 * @param bytes The start of the sequence.
 * @param avail The number of readable bytes at @c bytes.
 *
 * @return The sequence length in bytes from 1 to 4, or `0` when invalid.
 */
static u64 json_utf8_len(const u8 *bytes, u64 avail) {
  u8 c = bytes[0];
  if (c < 0x80)
    return 1;

  if (c >= 0xC2 && c <= 0xDF)
    return avail >= 2 && (bytes[1] & 0xC0) == 0x80 ? 2 : 0;

  if (c == 0xE0)
    return avail >= 3 && bytes[1] >= 0xA0 && bytes[1] <= 0xBF &&
                   (bytes[2] & 0xC0) == 0x80
               ? 3
               : 0;

  if ((c >= 0xE1 && c <= 0xEC) || (c >= 0xEE && c <= 0xEF))
    return avail >= 3 && (bytes[1] & 0xC0) == 0x80 && (bytes[2] & 0xC0) == 0x80
               ? 3
               : 0;

  if (c == 0xED)
    return avail >= 3 && bytes[1] >= 0x80 && bytes[1] <= 0x9F &&
                   (bytes[2] & 0xC0) == 0x80
               ? 3
               : 0;

  if (c == 0xF0)
    return avail >= 4 && bytes[1] >= 0x90 && bytes[1] <= 0xBF &&
                   (bytes[2] & 0xC0) == 0x80 && (bytes[3] & 0xC0) == 0x80
               ? 4
               : 0;

  if (c >= 0xF1 && c <= 0xF3)
    return avail >= 4 && (bytes[1] & 0xC0) == 0x80 &&
                   (bytes[2] & 0xC0) == 0x80 && (bytes[3] & 0xC0) == 0x80
               ? 4
               : 0;

  if (c == 0xF4)
    return avail >= 4 && bytes[1] >= 0x80 && bytes[1] <= 0x8F &&
                   (bytes[2] & 0xC0) == 0x80 && (bytes[3] & 0xC0) == 0x80
               ? 4
               : 0;

  return 0;
}

//
//
//

/**
 * @brief Records the first error of a parse.
 *
 * @pre @c p must be valid and cannot be `null`.
 *
 * @param p The parser state.
 * @param message The static ASCII error message.
 * @param offset The byte offset where the error was found.
 */
static void json_fail(json_parser_t *p, const cstr *message, u64 offset) {
  if (p->message == null) {
    p->message = message;
    p->offset = offset;
  }
}

//
//
//

/**
 * @brief Allocates and initializes one value node.
 *
 * @pre @c p must be valid and cannot be `null`.
 *
 * @param p The parser state.
 *
 * @return The new value node, with an unset payload and no comments.
 */
static json_value_t *json_new_value(json_parser_t *p) {
  if (p->block == null || p->block_used == JSON_NODE_BLOCK) {
    p->block = arena_alloc(p->arena, json_value_t, JSON_NODE_BLOCK);
    p->block_used = 0;
  }

  json_value_t *value = &p->block[p->block_used++];
  value->comments = null;
  return value;
}

//
//
//

/**
 * @brief Allocates an empty string buffer of @c len content bytes.
 *
 * @details Reserves one spare byte at @c base[@c len] for the string
 * invariant, and zeroes that spare byte. Strings are packed into slabs cut
 * from the arena, so each string needs no individual arena allocation.
 *
 * @pre @c p must be valid and cannot be `null`.
 *
 * @param p The parser state.
 * @param len The content length in bytes.
 *
 * @return The allocated buffer, always non-`null`.
 */
static u8 *json_alloc_string(json_parser_t *p, u64 len) {
  u64 size = len + 1u;
  if (size > p->scratch_left) {
    u64 chunk = p->len < 4096u ? p->len : 4096u;
    if (chunk < size)
      chunk = size;

    p->scratch = arena_alloc(p->arena, u8, chunk);
    p->scratch_left = chunk;
  }

  u8 *base = p->scratch;
  p->scratch += size;
  p->scratch_left -= size;

  base[len] = '\0';
  return base;
}

//
//
//

/**
 * @brief Appends one pending comment to the parser.
 *
 * @pre @c p must be valid and cannot be `null` and the range must be readable.
 *
 * @param p The parser state.
 * @param kind The comment syntax.
 * @param start The first body byte offset.
 * @param len The body length in bytes.
 */
static void json_pending_append(json_parser_t *p, json_comment_kind_t kind,
                                u64 start, u64 len) {
  if (p->pending.len == p->pending_cap) {
    u64 next_cap = p->pending_cap ? p->pending_cap * 2u : 4u;
    json_comment_t *next = arena_alloc(p->arena, json_comment_t, next_cap);
    if (p->pending.len > 0)
      memcpy(next, p->pending.items, p->pending.len * sizeof(json_comment_t));

    p->pending.items = next;
    p->pending_cap = next_cap;
  }

  u8 *base = json_alloc_string(p, len);
  if (len > 0)
    memcpy(base, p->base + start, len);

  json_comment_t *comment = &p->pending.items[p->pending.len++];
  comment->kind = kind;
  comment->text.base = base;
  comment->text.len = len;
}

//
//
//

/**
 * @brief Moves pending comments onto a value's selected list.
 *
 * @pre @c p and @c value must be valid and cannot be `null`.
 *
 * @param p The parser state.
 * @param value The value receiving the comments.
 * @param slot The list to attach them to.
 */
static void json_take_pending(json_parser_t *p, json_value_t *value,
                              json_comment_slot_t slot) {
  if (p->pending.len == 0)
    return;

  if (value->comments == null) {
    value->comments = arena_alloc(p->arena, json_comments_t, 1);
    *value->comments = (json_comments_t){0};
  }

  json_comment_list_t *list = &value->comments->leading;
  if (slot == JSON_COMMENT_SLOT_TRAILING)
    list = &value->comments->trailing;
  else if (slot == JSON_COMMENT_SLOT_INNER)
    list = &value->comments->inner;

  *list = p->pending;
  p->pending = (json_comment_list_t){0};
  p->pending_cap = 0;
}

//
//
//

/**
 * @brief Allocates a value node and attaches pending leading comments.
 *
 * @pre @c p must be valid and cannot be `null`.
 *
 * @param p The parser state.
 *
 * @return The new value node, with an unset payload.
 */
static inline json_value_t *json_new_annotated_value(json_parser_t *p) {
  json_value_t *value = json_new_value(p);
  if (p->pending.len != 0)
    json_take_pending(p, value, JSON_COMMENT_SLOT_LEADING);

  return value;
}

//
//
//

/**
 * @brief Advances past JSON whitespace and JSONC comments.
 *
 * @details In strict mode recognizes only the four RFC 8259 whitespace
 * bytes: space, tab, line feed, and carriage return. In JSONC mode it also
 * skips and captures `//` line comments and non-nested C-style block comments.
 *
 * @pre @c p must be valid and cannot be `null`.
 *
 * @param p The parser state.
 */
static void json_skip_ws_jsonc(json_parser_t *p) {
  for (;;) {
    while (p->pos < p->len) {
      u8 c = p->base[p->pos];
      if (c == ' ' || c == '\t' || c == '\n' || c == '\r')
        p->pos++;
      else
        break;
    }

    if (p->pos + 1u >= p->len || p->base[p->pos] != '/')
      return;

    u8 next = p->base[p->pos + 1u];
    if (next == '/') {
      u64 body = p->pos + 2u;
      u64 end = body;
      while (end < p->len && p->base[end] != '\n' && p->base[end] != '\r')
        end++;

      json_pending_append(p, JSON_COMMENT_LINE, body, end - body);
      p->pos = end;
      continue;
    }

    if (next == '*') {
      u64 comment_start = p->pos;
      u64 body = p->pos + 2u;
      u64 end = body;
      while (end + 1u < p->len &&
             !(p->base[end] == '*' && p->base[end + 1u] == '/'))
        end++;

      if (end + 1u >= p->len) {
        json_fail(p, "unterminated block comment", comment_start);
        p->pos = p->len;
        return;
      }

      json_pending_append(p, JSON_COMMENT_BLOCK, body, end - body);
      p->pos = end + 2u;
      continue;
    }

    return;
  }
}

//
//
//

/**
 * @brief Advances past whitespace and JSONC comments from the slow path.
 *
 * @details Used when the current byte is one of the four RFC 8259 whitespace
 * bytes. After skipping whitespace it delegates to
 * \ref json_skip_ws_jsonc() in JSONC mode when a slash starts a comment.
 *
 * @pre @c p must be valid and cannot be `null`.
 *
 * @param p The parser state.
 */
static void json_skip_ws_slow(json_parser_t *p) {
  while (p->pos < p->len) {
    u8 c = p->base[p->pos];
    if (c == ' ' || c == '\t' || c == '\n' || c == '\r')
      p->pos++;
    else
      break;
  }

  if (p->jsonc && p->pos + 1u < p->len && p->base[p->pos] == '/')
    json_skip_ws_jsonc(p);
}

//
//
//

/**
 * @brief Advances past JSON whitespace and JSONC comments in the common case.
 *
 * @details Bytes above space return immediately unless JSONC mode sees a slash
 * followed by another byte. Whitespace delegates to \ref json_skip_ws_slow().
 *
 * @pre @c p must be valid and cannot be `null`.
 *
 * @param p The parser state.
 */
static inline void json_skip_ws(json_parser_t *p) {
  if (p->pos >= p->len)
    return;

  u8 c = p->base[p->pos];
  if (c > 0x20u) {
    if (p->jsonc && c == '/' && p->pos + 1u < p->len)
      json_skip_ws_jsonc(p);
    return;
  }

  if (c == ' ' || c == '\t' || c == '\n' || c == '\r')
    json_skip_ws_slow(p);
}

//
//
//

/**
 * @brief Extracts four hex digits from the input.
 *
 * @pre @c p must be valid and @c i must have four readable bytes.
 *
 * @param p The parser state.
 * @param i The offset of the first hex digit.
 *
 * @return The decoded 16-bit code unit.
 */
static u32 json_read_hex4(json_parser_t *p, u64 i) {
  return json_hex4(p->base + i);
}

//
//
//

/**
 * @brief Copies a small byte range without a library call.
 *
 * @details Overlapping head and tail copies cover lengths up to 15 bytes in
 * one or two word or dword moves; larger ranges use `memcpy()`.
 *
 * @pre @c dst and @c src must be valid for @c len bytes and must not overlap.
 *
 * @param dst The destination bytes.
 * @param src The source bytes.
 * @param len The number of bytes to copy.
 */
static inline void json_copy_bytes(u8 *dst, const u8 *src, u64 len) {
  if (len >= 16u) {
    memcpy(dst, src, len);
    return;
  }

  if (len >= 8u) {
    u64 head;
    u64 tail;
    memcpy(&head, src, sizeof head);
    memcpy(&tail, src + len - 8u, sizeof tail);
    memcpy(dst, &head, sizeof head);
    memcpy(dst + len - 8u, &tail, sizeof tail);
    return;
  }

  if (len >= 4u) {
    u32 head;
    u32 tail;
    memcpy(&head, src, sizeof head);
    memcpy(&tail, src + len - 4u, sizeof tail);
    memcpy(dst, &head, sizeof head);
    memcpy(dst + len - 4u, &tail, sizeof tail);
    return;
  }

  for (u64 i = 0; i < len; i++)
    dst[i] = src[i];
}

//
//
//

/**
 * @brief Parses a JSONC string containing escapes, UTF-8, or errors.
 *
 * @details Validates escapes and UTF-8, then decodes into the exact-size
 * arena buffer. The active quote byte may be `"` or `'`.
 *
 * @pre @c p must be valid, @c p->pos must point at @c quote, @c quote must be
 * `"` or `'`, and @c out cannot be `null`.
 *
 * @param p The parser state.
 * @param quote The string delimiter byte.
 * @param out The decoded string.
 *
 * @return `true` on success, or `false` with the parser error set.
 */
static b32 json_parse_string_slow_full(json_parser_t *p, u8 quote,
                                       string *out) {
  u64 start = p->pos + 1u;
  u64 i = start;

  for (;;) {
    while (i + 8u <= p->len) {
      u64 word;
      memcpy(&word, p->base + i, sizeof word);
      if (json_word_has_special_quote(word, quote))
        break;

      i += 8u;
    }

    while (i < p->len) {
      u8 c = p->base[i];
      if (c == quote || c == '\\' || c < 0x20u || c >= 0x80u)
        break;
      i++;
    }

    if (i >= p->len) {
      json_fail(p, "unterminated string", p->len);
      return false;
    }

    u8 c = p->base[i];
    if (c == quote) {
      u64 len = i - start;
      u8 *buf = json_alloc_string(p, len);
      if (len > 0)
        memcpy(buf, p->base + start, len);

      out->base = buf;
      out->len = len;

      p->pos = i + 1u;
      return true;
    }

    if (c == '\\')
      break;

    if (c < 0x20u) {
      json_fail(p, "control character in string", i);
      return false;
    }

    u64 seq = json_utf8_len(p->base + i, p->len - i);
    if (seq == 0) {
      json_fail(p, "invalid UTF-8 in string", i);
      return false;
    }

    i += seq;
  }

  u64 scan = i;
  while (scan < p->len) {
    u8 c = p->base[scan];
    if (c == quote)
      break;

    if (c < 0x20) {
      json_fail(p, "control character in string", scan);
      return false;
    }

    if (c == '\\') {
      if (scan + 1u >= p->len) {
        json_fail(p, "unterminated string", p->len);
        return false;
      }

      u8 e = p->base[scan + 1u];
      if (e == quote || e == '"' || e == '\\' || e == '/' || e == 'b' ||
          e == 'f' || e == 'n' || e == 'r' || e == 't')
        scan += 2u;
      else if (e == 'u') {
        if (scan + 5u >= p->len) {
          json_fail(p, "incomplete unicode escape", p->len);
          return false;
        }

        for (u64 k = 2u; k < 6u; k++)
          if (!json_is_hex(p->base[scan + k])) {
            json_fail(p, "invalid unicode escape", scan + k);
            return false;
          }

        scan += 6u;
      } else {
        json_fail(p, "invalid escape sequence", scan + 1u);
        return false;
      }

      continue;
    }

    if (c >= 0x80) {
      u64 seq = json_utf8_len(p->base + scan, p->len - scan);
      if (seq == 0) {
        json_fail(p, "invalid UTF-8 in string", scan);
        return false;
      }

      scan += seq;
      continue;
    }

    scan++;
  }

  if (scan >= p->len) {
    json_fail(p, "unterminated string", p->len);
    return false;
  }

  u64 raw_len = scan - start;
  u8 *buf = json_alloc_string(p, raw_len);
  u64 o = 0;
  i = start;
  while (i < scan) {
    u8 c = p->base[i];
    if (c != '\\') {
      buf[o++] = c;
      i++;
      continue;
    }

    u64 esc = i;
    u8 e = p->base[i + 1u];
    i += 2u;
    switch (e) {
    case '"':
      buf[o++] = '"';
      break;

    case '\'':
      buf[o++] = '\'';
      break;

    case '\\':
      buf[o++] = '\\';
      break;

    case '/':
      buf[o++] = '/';
      break;

    case 'b':
      buf[o++] = '\b';
      break;

    case 'f':
      buf[o++] = '\f';
      break;

    case 'n':
      buf[o++] = '\n';
      break;

    case 'r':
      buf[o++] = '\r';
      break;

    case 't':
      buf[o++] = '\t';
      break;

    case 'u': {
      u32 unit = json_read_hex4(p, i);
      i += 4u;
      u32 cp = unit;
      if (unit >= 0xD800u && unit <= 0xDBFFu) {
        if (i + 6u > scan || p->base[i] != '\\' || p->base[i + 1u] != 'u') {
          json_fail(p, "unpaired surrogate", esc);
          return false;
        }

        u32 low = json_read_hex4(p, i + 2u);
        if (low < 0xDC00u || low > 0xDFFFu) {
          json_fail(p, "unpaired surrogate", esc);
          return false;
        }

        i += 6u;
        cp = 0x10000u + ((unit - 0xD800u) << 10) + (low - 0xDC00u);
      } else if (unit >= 0xDC00u && unit <= 0xDFFFu) {
        json_fail(p, "unpaired surrogate", esc);
        return false;
      }

      if (cp <= 0x7Fu)
        buf[o++] = (u8)cp;
      else if (cp <= 0x7FFu) {
        buf[o++] = (u8)(0xC0u | (cp >> 6));
        buf[o++] = (u8)(0x80u | (cp & 0x3Fu));
      } else if (cp <= 0xFFFFu) {
        buf[o++] = (u8)(0xE0u | (cp >> 12));
        buf[o++] = (u8)(0x80u | ((cp >> 6) & 0x3Fu));
        buf[o++] = (u8)(0x80u | (cp & 0x3Fu));
      } else {
        buf[o++] = (u8)(0xF0u | (cp >> 18));
        buf[o++] = (u8)(0x80u | ((cp >> 12) & 0x3Fu));
        buf[o++] = (u8)(0x80u | ((cp >> 6) & 0x3Fu));
        buf[o++] = (u8)(0x80u | (cp & 0x3Fu));
      }

      break;
    }

    default:
      json_fail(p, "invalid escape sequence", esc);
      return false;
    }
  }

  buf[o] = '\0';
  out->base = buf;
  out->len = o;

  p->pos = scan + 1u;
  return true;
}

//
//
//

/**
 * @brief Parses an escaped, non-ASCII, or long JSONC string.
 *
 * @details Decodes escapes and UTF-8 in one pass while the current string slab
 * has room. Errors, unpaired surrogates, and strings that outgrow the slab
 * fall back to \ref json_parse_string_slow_full() with the parser state
 * untouched until a string is committed.
 *
 * @pre @c p must be valid, @c p->pos must point at @c quote, @c quote must be
 * `"` or `'`, and @c out cannot be `null`.
 *
 * @param p The parser state.
 * @param quote The string delimiter byte.
 * @param out The decoded string.
 *
 * @return `true` on success, or `false` with the parser error set.
 */
static b32 json_parse_string_slow(json_parser_t *p, u8 quote, string *out) {
  u64 start = p->pos + 1u;
  u64 i = start;
  u64 len = 0;
  u8 *dst = p->scratch;

  for (;;) {
    if (i >= p->len)
      return json_parse_string_slow_full(p, quote, out);

    u8 c = p->base[i];
    if (c == quote) {
      if (len >= p->scratch_left)
        return json_parse_string_slow_full(p, quote, out);

      dst[len] = '\0';
      p->scratch += len + 1u;
      p->scratch_left -= len + 1u;
      out->base = dst;
      out->len = len;
      p->pos = i + 1u;
      return true;
    }

    if (c == '\\') {
      if (i + 1u >= p->len)
        return json_parse_string_slow_full(p, quote, out);

      u8 e = p->base[i + 1u];
      if (e == 'u') {
        if (i + 5u >= p->len)
          return json_parse_string_slow_full(p, quote, out);

        for (u64 k = 2u; k < 6u; k++)
          if (!json_is_hex(p->base[i + k]))
            return json_parse_string_slow_full(p, quote, out);

        u32 cp = json_read_hex4(p, i + 2u);
        u64 adv = 6u;
        if (cp >= 0xD800u && cp <= 0xDBFFu) {
          if (i + 11u >= p->len || p->base[i + 6u] != '\\' ||
              p->base[i + 7u] != 'u')
            return json_parse_string_slow_full(p, quote, out);

          for (u64 k = 8u; k < 12u; k++)
            if (!json_is_hex(p->base[i + k]))
              return json_parse_string_slow_full(p, quote, out);

          u32 low = json_read_hex4(p, i + 8u);
          if (low < 0xDC00u || low > 0xDFFFu)
            return json_parse_string_slow_full(p, quote, out);

          cp = 0x10000u + ((cp - 0xD800u) << 10) + (low - 0xDC00u);
          adv = 12u;
        } else if (cp >= 0xDC00u && cp <= 0xDFFFu)
          return json_parse_string_slow_full(p, quote, out);

        u64 need = cp <= 0x7Fu     ? 1u
                   : cp <= 0x7FFu  ? 2u
                   : cp <= 0xFFFFu ? 3u
                                   : 4u;
        if (len + need >= p->scratch_left)
          return json_parse_string_slow_full(p, quote, out);

        if (cp <= 0x7Fu)
          dst[len++] = (u8)cp;
        else if (cp <= 0x7FFu) {
          dst[len++] = (u8)(0xC0u | (cp >> 6));
          dst[len++] = (u8)(0x80u | (cp & 0x3Fu));
        } else if (cp <= 0xFFFFu) {
          dst[len++] = (u8)(0xE0u | (cp >> 12));
          dst[len++] = (u8)(0x80u | ((cp >> 6) & 0x3Fu));
          dst[len++] = (u8)(0x80u | (cp & 0x3Fu));
        } else {
          dst[len++] = (u8)(0xF0u | (cp >> 18));
          dst[len++] = (u8)(0x80u | ((cp >> 12) & 0x3Fu));
          dst[len++] = (u8)(0x80u | ((cp >> 6) & 0x3Fu));
          dst[len++] = (u8)(0x80u | (cp & 0x3Fu));
        }

        i += adv;
        continue;
      }

      u8 decoded;
      if (e == quote)
        decoded = quote;
      else {
        switch (e) {
        case '"':
          decoded = '"';
          break;

        case '\\':
          decoded = '\\';
          break;

        case '/':
          decoded = '/';
          break;

        case 'b':
          decoded = '\b';
          break;

        case 'f':
          decoded = '\f';
          break;

        case 'n':
          decoded = '\n';
          break;

        case 'r':
          decoded = '\r';
          break;

        case 't':
          decoded = '\t';
          break;

        default:
          return json_parse_string_slow_full(p, quote, out);
        }
      }

      if (len + 1u >= p->scratch_left)
        return json_parse_string_slow_full(p, quote, out);

      dst[len++] = decoded;
      i += 2u;
      continue;
    }

    if (c < 0x20u)
      return json_parse_string_slow_full(p, quote, out);

    if (c < 0x80u) {
      if (len + 1u >= p->scratch_left)
        return json_parse_string_slow_full(p, quote, out);

      dst[len++] = c;
      i++;
      continue;
    }

    u64 seq = json_utf8_len(p->base + i, p->len - i);
    if (seq == 0)
      return json_parse_string_slow_full(p, quote, out);

    if (len + seq >= p->scratch_left)
      return json_parse_string_slow_full(p, quote, out);

    for (u64 k = 0; k < seq; k++)
      dst[len++] = p->base[i + k];

    i += seq;
  }
}

//
//
//

/**
 * @brief Parses a plain ASCII JSONC string with word-wide checks.
 *
 * @details Scans for the closing quote, then allocates and copies the string
 * in one step. Escapes, non-ASCII bytes, control bytes, and malformed input
 * fall back to \ref json_parse_string_slow().
 *
 * @pre @c p must be valid, @c p->pos must point at @c quote, @c quote must be
 * `"` or `'`, and @c out cannot be `null`.
 *
 * @param p The parser state.
 * @param quote The string delimiter byte.
 * @param out The decoded string.
 *
 * @return `true` on success, or `false` with the parser error set.
 */
static inline b32 json_parse_string_long(json_parser_t *p, u8 quote,
                                         string *out) {
  u64 start = p->pos + 1u;
  u64 i = start;
  while (i + 8u <= p->len) {
    u64 word;
    memcpy(&word, p->base + i, sizeof word);
    if (json_word_has_special_quote(word, quote))
      break;

    i += 8u;
  }

  while (i < p->len) {
    u8 c = p->base[i];
    if (c == quote || c == '\\' || c < 0x20u || c >= 0x80u)
      break;

    i++;
  }

  if (i < p->len && p->base[i] == quote) {
    u64 len = i - start;
    u8 *buf = json_alloc_string(p, len);
    if (len > 0)
      json_copy_bytes(buf, p->base + start, len);

    out->base = buf;
    out->len = len;
    p->pos = i + 1u;
    return true;
  }

  return json_parse_string_slow(p, quote, out);
}

//
//
//

/**
 * @brief Parses a string, copying plain ASCII directly into the string slab.
 *
 * @details Scans and copies plain ASCII in one pass while room remains in the
 * current slab. Escapes and non-ASCII bytes use the slow path; strings that
 * outgrow the slab use the word-wide path.
 *
 * @pre @c p must be valid, @c p->pos must point at @c quote, @c quote must be
 * `"` or `'`, and @c out cannot be `null`.
 *
 * @param p The parser state.
 * @param quote The string delimiter byte.
 * @param out The decoded string.
 *
 * @return `true` on success, or `false` with the parser error set.
 */
static inline b32 json_parse_string(json_parser_t *p, u8 quote, string *out) {
  u64 start = p->pos + 1u;
  u64 i = start;
  u64 len = 0;
  u8 *dst = p->scratch;

  for (;;) {
    if (i >= p->len)
      return json_parse_string_slow(p, quote, out);

    u8 c = p->base[i];
    if (c == quote) {
      if (len >= p->scratch_left)
        return json_parse_string_long(p, quote, out);

      dst[len] = '\0';
      p->scratch += len + 1u;
      p->scratch_left -= len + 1u;
      out->base = dst;
      out->len = len;
      p->pos = i + 1u;
      return true;
    }

    if (c == '\\' || c < 0x20u || c >= 0x80u)
      return json_parse_string_slow(p, quote, out);

    if (len + 1u >= p->scratch_left)
      return json_parse_string_long(p, quote, out);

    dst[len++] = c;
    i++;
  }
}

//
//
//

/**
 * @brief Parses a short decimal token directly into a real.
 *
 * @details Handles tokens with at most 15 significant digits and a decimal
 * exponent from -22 to 22 exactly, using one correctly rounded multiply or
 * divide. Returns `false` for anything else so the caller can fall back to
 * `strtod()`.
 *
 * @pre @c bytes must point at a token already checked by \ref
 * json_parse_number().
 *
 * @param bytes The token bytes.
 * @param len The token length in bytes.
 * @param out Receives the converted value.
 *
 * @return `true` when the fast path handled the token, otherwise `false`.
 */
static b32 json_parse_real_fast(const u8 *bytes, u64 len, f64 *out) {
  static const f64 pow10[23] = {
      1e0,  1e1,  1e2,  1e3,  1e4,  1e5,  1e6,  1e7,  1e8,  1e9,  1e10, 1e11,
      1e12, 1e13, 1e14, 1e15, 1e16, 1e17, 1e18, 1e19, 1e20, 1e21, 1e22,
  };

  u64 i = 0;
  b32 negative = false;
  if (i < len && bytes[i] == '-') {
    negative = true;
    i++;
  }

  u64 sig = 0;
  u32 sig_digits = 0;
  i64 frac_digits = 0;
  b32 dot = false;
  while (i < len) {
    u8 c = bytes[i];
    if (c == '.') {
      if (dot)
        return false;

      dot = true;
      i++;
      continue;
    }

    if (c == 'e' || c == 'E')
      break;
    if (!json_is_digit(c))
      return false;

    u32 d = (u32)(c - '0');
    if (dot)
      frac_digits++;

    if (sig != 0 || d != 0) {
      if (sig_digits >= 15u)
        return false;

      sig = sig * 10u + d;
      sig_digits++;
    }

    i++;
  }

  i64 exponent = 0;
  if (i < len && (bytes[i] == 'e' || bytes[i] == 'E')) {
    i++;

    b32 exp_negative = false;
    if (i < len && (bytes[i] == '+' || bytes[i] == '-')) {
      exp_negative = bytes[i] == '-';
      i++;
    }

    if (i >= len)
      return false;

    i64 magnitude = 0;
    while (i < len) {
      u8 c = bytes[i++];
      if (!json_is_digit(c))
        return false;
      if (magnitude < 1000000)
        magnitude = magnitude * 10 + (c - '0');
    }

    exponent = exp_negative ? -magnitude : magnitude;
  }

  if (i != len)
    return false;

  exponent -= frac_digits;
  if (exponent < -22 || exponent > 22)
    return false;

  if (sig == 0) {
    *out = negative ? -0.0 : 0.0;
    return true;
  }

  f64 value = (f64)sig;
  if (exponent >= 0)
    value *= pow10[exponent];
  else
    value /= pow10[-exponent];

  *out = negative ? -value : value;
  return true;
}

//
//
//

/**
 * @brief Converts a number token slice to a real number.
 *
 * @details Copies the token to a small stack buffer, calls `strtod()`, and
 * reports non-finite results. The JSON grammar has already been validated.
 *
 * @pre @c p must be valid, @c start <= @c end <= @c p->len, and
 * @c out_of_range cannot be `null`.
 *
 * @param p The parser state.
 * @param start The first byte of the token.
 * @param end The one-past-last byte of the token.
 * @param out Receives the converted value.
 * @param out_of_range Receives whether the value was out of range.
 *
 * @return `true` on success, or `false` on an error or out-of-range value.
 */
static b32 json_parse_real_token(json_parser_t *p, u64 start, u64 end, f64 *out,
                                 b32 *out_of_range) {
  *out_of_range = false;
  u64 len = end - start;
  if (json_parse_real_fast(p->base + start, len, out))
    return true;

  if (len >= JSON_MAX_NUMBER) {
    json_fail(p, "number is too long", start);
    return false;
  }

  cstr buf[JSON_MAX_NUMBER];
  memcpy(buf, p->base + start, len);
  buf[len] = '\0';

  cstr *parsed_end = null;
  f64 value = strtod(buf, &parsed_end);
  if (parsed_end != buf + len) {
    json_fail(p, "invalid number", start);
    return false;
  }

  if (!(value <= DBL_MAX && value >= -DBL_MAX)) {
    *out_of_range = true;
    return false;
  }

  *out = value;
  return true;
}

//
//
//

/**
 * @brief Stores a validated number token as an exact JSON_BIG value.
 *
 * @pre @c p must be valid, @c out cannot be `null`, and @c start <= @c end <=
 * @c p->len.
 *
 * @param p The parser state.
 * @param out Receives the big number value.
 * @param start The first byte of the token.
 * @param end The one-past-last byte of the token.
 *
 * @return `true` on success, or `false` with the parser error set.
 */
static b32 json_store_big(json_parser_t *p, json_value_t *out, u64 start,
                          u64 end) {
  u64 len = end - start;
  if (len >= JSON_MAX_NUMBER) {
    json_fail(p, "number is too long", start);
    return false;
  }

  u8 *base = json_alloc_string(p, len);
  memcpy(base, p->base + start, len);
  out->type = JSON_BIG;
  out->as.big = (string){.base = base, .len = len};
  p->pos = end;
  return true;
}

//
//
//

/**
 * @brief Parses a JSON number following the RFC 8259 grammar.
 *
 * @details Integer tokens that fit in `i64` or `u64` stay exact integers;
 * fractions and exponents become finite doubles. In big-number mode, tokens
 * outside those ranges are preserved exactly as \ref JSON_BIG instead.
 *
 * @pre @c p must be valid, @c p->pos must point at `-` or a digit, and
 * @c out cannot be `null`.
 *
 * @param p The parser state.
 * @param out Receives the parsed value.
 *
 * @return `true` on success, or `false` with the parser error set.
 */
static b32 json_parse_number(json_parser_t *p, json_value_t *out) {
  u64 start = p->pos;
  u64 i = start;
  b32 negative = false;

  if (p->base[i] == '-') {
    negative = true;
    i++;

    if (i >= p->len) {
      json_fail(p, "invalid number", start);
      return false;
    }
  }

  u64 magnitude = 0;
  b32 overflow = false;
  if (p->base[i] == '0') {
    i++;

    if (i < p->len && json_is_digit(p->base[i])) {
      json_fail(p, "leading zero in number", i);
      return false;
    }
  } else if (p->base[i] >= '1' && p->base[i] <= '9') {
    magnitude = (u64)(p->base[i] - '0');
    i++;
    while (i < p->len && json_is_digit(p->base[i])) {
      u64 d = (u64)(p->base[i] - '0');
      if (magnitude > (UINT64_MAX - d) / 10u)
        overflow = true;
      else
        magnitude = magnitude * 10u + d;

      i++;
    }
  } else {
    json_fail(p, "invalid number", i);
    return false;
  }

  b32 is_real = false;
  if (i < p->len && p->base[i] == '.') {
    is_real = true;
    i++;

    if (i >= p->len || !json_is_digit(p->base[i])) {
      json_fail(p, "expected digit after decimal point", i);
      return false;
    }

    while (i < p->len && json_is_digit(p->base[i]))
      i++;
  }

  if (i < p->len && (p->base[i] == 'e' || p->base[i] == 'E')) {
    is_real = true;
    i++;

    if (i < p->len && (p->base[i] == '+' || p->base[i] == '-'))
      i++;

    if (i >= p->len || !json_is_digit(p->base[i])) {
      json_fail(p, "expected digit in exponent", i);
      return false;
    }

    while (i < p->len && json_is_digit(p->base[i]))
      i++;
  }

  if (!is_real) {
    if (!overflow) {
      if (negative) {
        if (magnitude <= (u64)INT64_MAX) {
          out->type = JSON_INT;
          out->as.integer = -(i64)magnitude;
          p->pos = i;
          return true;
        }

        if (magnitude == (u64)INT64_MAX + 1u) {
          out->type = JSON_INT;
          out->as.integer = INT64_MIN;
          p->pos = i;
          return true;
        }
      } else {
        if (magnitude <= (u64)INT64_MAX) {
          out->type = JSON_INT;
          out->as.integer = (i64)magnitude;
          p->pos = i;
          return true;
        }

        out->type = JSON_UINT;
        out->as.uinteger = magnitude;
        p->pos = i;
        return true;
      }
    }

    if (p->big)
      return json_store_big(p, out, start, i);
  }

  f64 value = 0.0;
  b32 out_of_range = false;
  if (!json_parse_real_token(p, start, i, &value, &out_of_range)) {
    if (out_of_range && p->big)
      return json_store_big(p, out, start, i);

    if (out_of_range)
      json_fail(p, "number out of range", start);

    return false;
  }

  out->type = JSON_REAL;
  out->as.real = value;
  p->pos = i;
  return true;
}

//
//
//

/**
 * @brief Recovers the hidden block from an object's entry pointer.
 *
 * @pre @c entries must be non-`null` and come from an object block.
 *
 * @param entries The public entry pointer.
 *
 * @return The containing block.
 */
static json_object_block_t *json_object_block_of(json_object_entry_t *entries) {
  return (json_object_block_t *)((u8 *)entries -
                                 offsetof(json_object_block_t, entries));
}

//
//
//

/**
 * @brief Allocates an object block with @c cap entry slots.
 *
 * @pre @c p must be valid and cannot be `null`, and @c cap must be greater
 * than `0`.
 *
 * @param p The parser state.
 * @param cap The entry capacity.
 *
 * @return The new block, with its header initialized and no table built.
 */
static json_object_block_t *json_object_block_new(json_parser_t *p, u64 cap) {
  u64 size = offsetof(json_object_block_t, entries) +
             cap * sizeof(json_object_entry_t);
  json_object_block_t *block =
      (json_object_block_t *)__arena_alloc(p->arena, size);
  block->header.cap = cap;
  block->header.table_len = 0;
  block->header.slots = null;
  return block;
}

//
//
//

/**
 * @brief Grows an object's entry array and copies its entries.
 *
 * @details The hidden header, including any hash table, is preserved. Entry
 * indexes stay unchanged because entries are copied in order.
 *
 * @pre @c p must be valid, @c block cannot be `null`, and @c len must not
 * exceed the old capacity.
 *
 * @param p The parser state.
 * @param block The object block to grow.
 * @param len The number of live entries.
 */
static void json_object_grow(json_parser_t *p, json_object_block_t **block,
                             u64 len) {
  u64 old_cap = (*block) ? (*block)->header.cap : 0u;
  u64 cap =
      old_cap ? old_cap + old_cap / 2u + old_cap % 2u : JSON_OBJECT_MIN_CAP;

  json_object_block_t *next = json_object_block_new(p, cap);
  if (*block) {
    next->header.table_len = (*block)->header.table_len;
    next->header.slots = (*block)->header.slots;
    memcpy(next->entries, (*block)->entries, len * sizeof(json_object_entry_t));
  }

  *block = next;
}

//
//
//

/**
 * @brief Computes the FNV-1a hash of a key.
 *
 * @pre @c key must be valid and cannot be `null`.
 *
 * @param key The key to hash.
 *
 * @return The 64-bit hash value.
 */
static u64 json_hash_key(const string *key) {
  u64 hash = 14695981039346656037ULL;
  for (u64 i = 0; i < key->len; i++) {
    hash ^= key->base[i];
    hash *= 1099511628211ULL;
  }

  return hash;
}

//
//
//

/**
 * @brief Compares two keys by exact bytes.
 *
 * @pre @c a and @c b must be valid and cannot be `null`.
 *
 * @param a The first key.
 * @param b The second key.
 *
 * @return `true` when both keys have the same length and bytes.
 */
static inline b32 json_key_equal(const string *a, const string *b) {
  u64 len = a->len;
  if (len != b->len)
    return false;

  const u8 *x = a->base;
  const u8 *y = b->base;
  if (len >= 16u)
    return memcmp(x, y, len) == 0;

  if (len >= 8u) {
    u64 xh, xl, yh, yl;
    memcpy(&xh, x, sizeof xh);
    memcpy(&xl, x + len - sizeof xl, sizeof xl);
    memcpy(&yh, y, sizeof yh);
    memcpy(&yl, y + len - sizeof yl, sizeof yl);
    return xh == yh && xl == yl;
  }

  if (len >= 4u) {
    u32 xh, xl, yh, yl;
    memcpy(&xh, x, sizeof xh);
    memcpy(&xl, x + len - sizeof xl, sizeof xl);
    memcpy(&yh, y, sizeof yh);
    memcpy(&yl, y + len - sizeof yl, sizeof yl);
    return xh == yh && xl == yl;
  }

  for (u64 i = 0; i < len; i++)
    if (x[i] != y[i])
      return false;

  return true;
}

//
//
//

/**
 * @brief Finds an existing key in an object block.
 *
 * @details Uses the hash table when built, otherwise scans entries backwards
 * so the last inserted duplicate wins.
 *
 * @pre @c block may be `null`, @c key cannot be `null`, and @c index cannot be
 * `null`.
 *
 * @param block The object block to search, or `null`.
 * @param len The number of live entries.
 * @param key The key to find.
 * @param index Receives the matching entry index.
 *
 * @return `true` when found, `false` otherwise.
 */
static b32 json_object_find_entry(json_object_block_t *block, u64 len,
                                  const string *key, u64 *index) {
  if (block == null || len == 0)
    return false;

  json_object_header_t *header = &block->header;
  if (header->table_len > 0 && header->slots) {
    u64 mask = header->table_len - 1u;
    u64 slot = json_hash_key(key) & mask;
    while (header->slots[slot] != 0) {
      u64 pos = (u64)(header->slots[slot] - 1u);
      if (pos < len && json_key_equal(&block->entries[pos].key, key)) {
        *index = pos;
        return true;
      }

      slot = (slot + 1u) & mask;
    }

    return false;
  }

  for (u64 i = len; i > 0; i--)
    if (json_key_equal(&block->entries[i - 1u].key, key)) {
      *index = i - 1u;
      return true;
    }

  return false;
}

//
//
//

/**
 * @brief Updates an object's hash table after appending an entry.
 *
 * @details A table is first built once an object reaches
 * \ref JSON_OBJECT_TABLE_MIN entries, rebuilt and doubled when the load
 * exceeds one half, and otherwise receives only the new entry.
 *
 * @pre @c p must be valid, @c block cannot be `null`, all @c len entries must
 * be initialized, and @c index must be less than @c len.
 *
 * @param p The parser state.
 * @param block The object block to update.
 * @param len The number of live entries.
 * @param index The index of the newly appended entry.
 */
static void json_object_rehash(json_parser_t *p, json_object_block_t *block,
                               u64 len, u64 index) {
  json_object_header_t *header = &block->header;
  u64 table_len = header->table_len;

  if (table_len == 0) {
    if (len < JSON_OBJECT_TABLE_MIN)
      return;

    table_len = JSON_OBJECT_TABLE_MIN * 2u;
  } else if (len * 2u > table_len)
    table_len *= 2u;
  else {
    u64 mask = table_len - 1u;
    u64 slot = json_hash_key(&block->entries[index].key) & mask;
    while (header->slots[slot] != 0)
      slot = (slot + 1u) & mask;

    header->slots[slot] = (u32)(index + 1u);
    return;
  }

  u32 *slots = (u32 *)__arena_alloc_zeroed(p->arena, table_len * sizeof(u32));
  u64 mask = table_len - 1u;
  for (u64 i = 0; i < len; i++) {
    u64 slot = json_hash_key(&block->entries[i].key) & mask;
    while (slots[slot] != 0)
      slot = (slot + 1u) & mask;

    slots[slot] = (u32)(i + 1u);
  }

  header->table_len = table_len;
  header->slots = slots;
}

//
//
//

/**
 * @brief Appends one element to a growing array of value pointers.
 *
 * @pre @c p and @c items cannot be `null`, @c len and @c cap cannot be `null`,
 * and @c item cannot be `null`.
 *
 * @param p The parser state.
 * @param items The element array pointer.
 * @param len The current element count.
 * @param cap The current capacity.
 * @param item The element to append.
 */
static void json_array_push(json_parser_t *p, json_value_t ***items, u64 *len,
                            u64 *cap, json_value_t *item) {
  if (*len == *cap) {
    u64 next_cap = *cap ? *cap + *cap / 2u + *cap % 2u : JSON_ARRAY_MIN_CAP;
    json_value_t **next = arena_alloc(p->arena, json_value_t *, next_cap);
    if (*len > 0)
      memcpy(next, *items, *len * sizeof(json_value_t *));

    *items = next;
    *cap = next_cap;
  }

  (*items)[(*len)++] = item;
}

//
//
//

/**
 * @brief Parses one JSON value.
 *
 * @pre @c p must be valid and @c depth must not exceed \ref JSON_MAX_DEPTH.
 *
 * @param p The parser state.
 * @param depth The current container nesting depth.
 *
 * @return The value, or `null` with the parser error set.
 */
static json_value_t *json_parse_value(json_parser_t *p, u64 depth);

//
//
//

/**
 * @brief Parses an array and its elements.
 *
 * @pre @c p must be valid, @c p->pos must point at `[`, and @c depth must not
 * exceed \ref JSON_MAX_DEPTH.
 *
 * @param p The parser state.
 * @param depth The current container nesting depth.
 *
 * @return The array value, or `null` with the parser error set.
 */
static json_value_t *json_parse_array(json_parser_t *p, u64 depth) {
  u64 start = p->pos;
  if (depth >= JSON_MAX_DEPTH) {
    json_fail(p, "maximum nesting depth exceeded", start);
    return null;
  }

  p->pos++;
  json_value_t *value = json_new_annotated_value(p);
  value->type = JSON_ARRAY;

  json_value_t **items = null;
  u64 len = 0;
  u64 cap = 0;

  json_skip_ws(p);
  if (p->pos < p->len && p->base[p->pos] == ']') {
    json_take_pending(p, value, JSON_COMMENT_SLOT_INNER);
    p->pos++;
    value->as.array.items = null;
    value->as.array.len = 0;
    return value;
  }

  for (;;) {
    json_value_t *item = json_parse_value(p, depth + 1u);
    if (item == null)
      return null;

    json_array_push(p, &items, &len, &cap, item);
    json_skip_ws(p);
    if (p->pos >= p->len) {
      json_fail(p, "unterminated array", p->len);
      return null;
    }

    if (p->base[p->pos] == ',') {
      json_take_pending(p, item, JSON_COMMENT_SLOT_TRAILING);
      p->pos++;
      json_skip_ws(p);
      if (p->pos < p->len && p->base[p->pos] == ']') {
        json_fail(p, "trailing comma in array", p->pos);
        return null;
      }

      continue;
    }

    if (p->base[p->pos] == ']') {
      json_take_pending(p, value, JSON_COMMENT_SLOT_INNER);
      p->pos++;
      break;
    }

    json_fail(p, "expected ',' or ']' in array", p->pos);
    return null;
  }

  value->as.array.items = items;
  value->as.array.len = len;
  return value;
}

//
//
//

/**
 * @brief Parses an object and its key/value entries.
 *
 * @details Duplicate keys overwrite the earlier value in place, keeping the
 * first key's position. Objects past a small threshold build a hash table for
 * duplicate detection and later lookups.
 *
 * @pre @c p must be valid, @c p->pos must point at `{`, and @c depth must not
 * exceed \ref JSON_MAX_DEPTH.
 *
 * @param p The parser state.
 * @param depth The current container nesting depth.
 *
 * @return The object value, or `null` with the parser error set.
 */
static json_value_t *json_parse_object(json_parser_t *p, u64 depth) {
  u64 start = p->pos;
  if (depth >= JSON_MAX_DEPTH) {
    json_fail(p, "maximum nesting depth exceeded", start);
    return null;
  }

  p->pos++;
  json_value_t *value = json_new_annotated_value(p);
  value->type = JSON_OBJECT;

  json_object_block_t *block = null;
  u64 len = 0;

  json_skip_ws(p);
  if (p->pos < p->len && p->base[p->pos] == '}') {
    json_take_pending(p, value, JSON_COMMENT_SLOT_INNER);
    p->pos++;
    value->as.object.entries = null;
    value->as.object.len = 0;
    return value;
  }

  for (;;) {
    json_skip_ws(p);
    if (p->pos >= p->len) {
      json_fail(p, "unterminated object", p->len);
      return null;
    }

    u8 quote = p->base[p->pos];
    if (quote != '"' && !(p->jsonc && quote == '\'')) {
      json_fail(p, "expected string key in object", p->pos);
      return null;
    }

    string key;
    if (!json_parse_string(p, quote, &key))
      return null;

    json_skip_ws(p);
    if (p->pos >= p->len || p->base[p->pos] != ':') {
      json_fail(p, "expected ':' after object key",
                p->pos < p->len ? p->pos : p->len);
      return null;
    }

    p->pos++;
    json_value_t *entry_value = json_parse_value(p, depth + 1u);
    if (entry_value == null)
      return null;

    u64 existing = 0;
    if (json_object_find_entry(block, len, &key, &existing))
      block->entries[existing].value = entry_value;
    else {
      if (len >= (u64)UINT32_MAX - 1u) {
        json_fail(p, "object has too many entries", start);
        return null;
      }

      if (block == null || len == block->header.cap)
        json_object_grow(p, &block, len);

      block->entries[len].key = key;
      block->entries[len].value = entry_value;
      len++;
      json_object_rehash(p, block, len, len - 1u);
    }

    json_skip_ws(p);
    if (p->pos >= p->len) {
      json_fail(p, "unterminated object", p->len);
      return null;
    }

    if (p->base[p->pos] == ',') {
      json_take_pending(p, entry_value, JSON_COMMENT_SLOT_TRAILING);
      p->pos++;
      json_skip_ws(p);
      if (p->pos < p->len && p->base[p->pos] == '}') {
        json_fail(p, "trailing comma in object", p->pos);
        return null;
      }

      continue;
    }

    if (p->base[p->pos] == '}') {
      json_take_pending(p, value, JSON_COMMENT_SLOT_INNER);
      p->pos++;
      break;
    }

    json_fail(p, "expected ',' or '}' in object", p->pos);
    return null;
  }

  value->as.object.entries = block ? block->entries : null;
  value->as.object.len = len;
  return value;
}

//
//
//

static json_value_t *json_parse_value(json_parser_t *p, u64 depth) {
  json_skip_ws(p);
  if (p->pos >= p->len) {
    json_fail(p, "unexpected end of input", p->len);
    return null;
  }

  u8 c = p->base[p->pos];
  if (c == '"' || (p->jsonc && c == '\'')) {
    json_value_t *value = json_new_annotated_value(p);
    value->type = JSON_STRING;
    if (!json_parse_string(p, c, &value->as.string))
      return null;

    return value;
  }

  if (c == '-' || json_is_digit(c)) {
    json_value_t *value = json_new_annotated_value(p);
    if (!json_parse_number(p, value))
      return null;

    return value;
  }

  if (c == '{')
    return json_parse_object(p, depth);

  if (c == '[')
    return json_parse_array(p, depth);

  if (c == 'n') {
    if (p->len - p->pos < 4u || memcmp(p->base + p->pos, "null", 4u) != 0) {
      json_fail(p, "invalid literal", p->pos);
      return null;
    }

    p->pos += 4u;
    json_value_t *value = json_new_annotated_value(p);
    value->type = JSON_NULL;
    return value;
  }

  if (c == 't') {
    if (p->len - p->pos < 4u || memcmp(p->base + p->pos, "true", 4u) != 0) {
      json_fail(p, "invalid literal", p->pos);
      return null;
    }

    p->pos += 4u;
    json_value_t *value = json_new_annotated_value(p);
    value->type = JSON_BOOL;
    value->as.boolean = true;
    return value;
  }

  if (c == 'f') {
    if (p->len - p->pos < 5u || memcmp(p->base + p->pos, "false", 5u) != 0) {
      json_fail(p, "invalid literal", p->pos);
      return null;
    }

    p->pos += 5u;
    json_value_t *value = json_new_annotated_value(p);
    value->type = JSON_BOOL;
    value->as.boolean = false;
    return value;
  }

  json_fail(p, "unexpected character", p->pos);
  return null;
}

//
//
//

/**
 * @brief Clears an error structure to its success state.
 *
 * @pre @c err may be `null`.
 *
 * @param err The error structure to clear, or `null`.
 */
static void json_clear_error(json_error_t *err) {
  if (err == null)
    return;

  err->message = null;
  err->offset = 0;
  err->line = 0;
  err->column = 0;
}

//
//
//

/**
 * @brief Computes the line and column of an error offset.
 *
 * @pre @c err cannot be `null` and @c offset must not exceed @c p->len.
 *
 * @param err The error structure to fill.
 * @param p The parser state.
 * @param offset The failure byte offset.
 */
static void json_set_error_location(json_error_t *err, const json_parser_t *p,
                                    u64 offset) {
  u64 line = 1;
  u64 column = 1;
  for (u64 i = 0; i < offset; i++)
    if (p->base[i] == '\n') {
      line++;
      column = 1;
    } else
      column++;

  err->offset = offset;
  err->line = (u32)line;
  err->column = (u32)column;
}

//
//
//

/**
 * @brief Grows the writer buffer for additional bytes.
 *
 * @pre @c w must be valid and cannot be `null`.
 *
 * @param w The writer state.
 * @param extra The additional bytes needed after @c w->cursor.
 *
 * @return `true` when capacity was made available, otherwise `false`.
 */
static b32 json_writer_grow(json_writer_t *w, u64 extra) {
  if (w->failed)
    return false;

  u64 len = (u64)(w->cursor - w->base);
  if (extra > UINT64_MAX - len) {
    w->failed = true;
    w->end = w->cursor;
    return false;
  }

  u64 need = len + extra;
  u64 old_cap = (u64)(w->end - w->base);
  if (need <= old_cap)
    return true;

  u64 cap = old_cap ? old_cap : 16u;
  while (cap < need) {
    if (cap > UINT64_MAX / 2u) {
      cap = need;
      break;
    }

    cap *= 2u;
  }

  u8 *base = arena_alloc(w->arena, u8, cap);
  if (len > 0)
    memcpy(base, w->base, len);

  w->base = base;
  w->cursor = base + len;
  w->end = base + cap;
  return true;
}

//
//
//

/**
 * @brief Ensures room for @c extra bytes in a writer.
 *
 * @pre @c w must be valid and cannot be `null`.
 *
 * @param w The writer state.
 * @param extra The additional bytes needed.
 *
 * @return `true` when room is available, otherwise `false`.
 */
static inline b32 json_ensure(json_writer_t *w, u64 extra) {
  if (extra <= (u64)(w->end - w->cursor))
    return true;

  return json_writer_grow(w, extra);
}

//
//
//

/**
 * @brief Appends raw bytes to a writer.
 *
 * @pre @c w must be valid and cannot be `null`; @c bytes cannot be `null` when
 * @c len is greater than `0`.
 *
 * @param w The writer state.
 * @param bytes The bytes to append.
 * @param len The number of bytes.
 */
static inline void json_emit(json_writer_t *w, const u8 *bytes, u64 len) {
  if (len == 0 || !json_ensure(w, len))
    return;

  json_copy_bytes(w->cursor, bytes, len);
  w->cursor += len;
}

//
//
//

/**
 * @brief Appends one byte to a writer.
 *
 * @pre @c w must be valid and cannot be `null`.
 *
 * @param w The writer state.
 * @param byte The byte to append.
 */
static inline void json_emit_byte(json_writer_t *w, u8 byte) {
  if (!json_ensure(w, 1u))
    return;

  *w->cursor++ = byte;
}

//
//
//

/**
 * @brief Checks whether the writer is at the start of a line.
 *
 * @details A buffer with no bytes written or whose last byte is a newline is
 * at the start of a line. Only used by pretty output.
 *
 * @pre @c w must be valid and cannot be `null`.
 *
 * @param w The writer state.
 *
 * @return `true` when no non-newline byte follows the last newline.
 */
static inline b32 json_at_line_start(const json_writer_t *w) {
  return w->cursor == w->base || w->cursor[-1] == '\n';
}

//
//
//

/**
 * @brief Appends the configured newline sequence to a writer.
 *
 * @pre @c w must be valid and cannot be `null`.
 *
 * @param w The writer state.
 */
static void json_emit_newline(json_writer_t *w) {
  if (w->newline == JSON_NEWLINE_CRLF)
    json_emit_byte(w, '\r');
  json_emit_byte(w, '\n');
}

//
//
//

/**
 * @brief Appends indentation for one nesting level to a writer.
 *
 * @details Emits one tab per level, or the configured number of spaces per
 * level with `0` selecting two spaces.
 *
 * @pre @c w must be valid and cannot be `null`.
 *
 * @param w The writer state.
 * @param level The zero-based nesting level to indent.
 */
static void json_emit_indent(json_writer_t *w, u64 level) {
  if (level == 0 || w->failed)
    return;

  if (w->indent_kind == JSON_INDENT_TABS) {
    for (u64 i = 0; i < level && !w->failed; i++)
      json_emit_byte(w, '\t');
    return;
  }

  u64 width = w->indent_width ? w->indent_width : 2u;
  if (level > UINT64_MAX / width) {
    w->failed = true;
    return;
  }

  u64 spaces = level * width;
  static const cstr chunk[] = "                                ";
  while (spaces >= 32u) {
    json_emit(w, (const u8 *)chunk, 32u);
    spaces -= 32u;
    if (w->failed)
      return;
  }

  if (spaces > 0)
    json_emit(w, (const u8 *)chunk, spaces);
}

//
//
//

/**
 * @brief Starts a new line at the requested indentation level.
 *
 * @details Emits a newline unless the writer is already at the start of a
 * line, then emits indentation for @c level. Used before container entries,
 * close delimiters, and inner comments.
 *
 * @pre @c w must be valid and cannot be `null`.
 *
 * @param w The writer state.
 * @param level The zero-based nesting level to indent.
 */
static void json_emit_break_indent(json_writer_t *w, u64 level) {
  if (!json_at_line_start(w))
    json_emit_newline(w);
  json_emit_indent(w, level);
}

//
//
//

/**
 * @brief Appends a colon and the configured pretty spacing to a writer.
 *
 * @pre @c w must be valid and cannot be `null`.
 *
 * @param w The writer state.
 */
static inline void json_emit_colon(json_writer_t *w) {
  json_emit_byte(w, ':');
  if (w->pretty && w->colon_style == JSON_COLON_SPACE)
    json_emit_byte(w, ' ');
}

//
//
//

/**
 * @brief Appends a string containing escapes, quotes, or non-ASCII bytes.
 *
 * @details Emits the minimal RFC 8259 escapes and copies valid UTF-8 through
 * unchanged. Fails on invalid UTF-8.
 *
 * @pre @c w and @c str must be valid and cannot be `null`.
 *
 * @param w The writer state.
 * @param str The string to escape.
 *
 * @return `true` on success, or `false` on invalid UTF-8.
 */
static b32 json_emit_string_slow(json_writer_t *w, const string *str) {
  static const cstr hex[] = "0123456789abcdef";

  if (str->len <= 64u) {
    if (!json_ensure(w, str->len * 6u + 2u))
      return false;

    u8 *out = w->cursor;
    *out++ = '"';
    for (u64 i = 0; i < str->len; i++) {
      u8 c = str->base[i];
      if (c == '"' || c == '\\') {
        *out++ = '\\';
        *out++ = c;
      } else if (c < 0x20u) {
        const cstr *named = null;
        switch (c) {
        case '\b':
          named = "\\b";
          break;

        case '\f':
          named = "\\f";
          break;

        case '\n':
          named = "\\n";
          break;

        case '\r':
          named = "\\r";
          break;

        case '\t':
          named = "\\t";
          break;

        default:
          break;
        }

        if (named != null) {
          *out++ = (u8)named[0];
          *out++ = (u8)named[1];
        } else {
          *out++ = '\\';
          *out++ = 'u';
          *out++ = '0';
          *out++ = '0';
          *out++ = (u8)hex[(c >> 4) & 0x0Fu];
          *out++ = (u8)hex[c & 0x0Fu];
        }
      } else if (c >= 0x80u) {
        u64 seq = json_utf8_len(str->base + i, str->len - i);
        if (seq == 0)
          return false;

        for (u64 k = 0; k < seq; k++)
          *out++ = str->base[i + k];

        i += seq - 1u;
      } else
        *out++ = c;
    }

    *out++ = '"';
    w->cursor = out;
    return true;
  }

  json_emit_byte(w, '"');
  u64 chunk = 0;
  u64 i = 0;
  while (i < str->len) {
    u8 c = str->base[i];
    if (c == '"' || c == '\\' || c < 0x20u) {
      if (i > chunk)
        json_emit(w, str->base + chunk, i - chunk);

      if (c == '"' || c == '\\') {
        cstr escaped[2] = {'\\', (cstr)c};
        json_emit(w, (const u8 *)escaped, 2u);
      } else {
        const cstr *named = null;
        switch (c) {
        case '\b':
          named = "\\b";
          break;

        case '\f':
          named = "\\f";
          break;

        case '\n':
          named = "\\n";
          break;

        case '\r':
          named = "\\r";
          break;

        case '\t':
          named = "\\t";
          break;

        default:
          break;
        }

        if (named != null)
          json_emit(w, (const u8 *)named, 2u);
        else {
          cstr escaped[6] = {
              '\\', 'u', '0', '0', hex[(c >> 4) & 0x0Fu], hex[c & 0x0Fu]};
          json_emit(w, (const u8 *)escaped, 6u);
        }
      }

      i++;
      chunk = i;
      continue;
    }

    if (c >= 0x80u) {
      u64 seq = json_utf8_len(str->base + i, str->len - i);
      if (seq == 0)
        return false;

      i += seq;
      continue;
    }

    i++;
  }

  if (i > chunk)
    json_emit(w, str->base + chunk, i - chunk);

  json_emit_byte(w, '"');
  return !w->failed;
}

//
//
//

/**
 * @brief Appends a plain or escaped JSON string, including quotes.
 *
 * @details Scans for bytes needing escapes with word-wide checks, then either
 * copies in one step or falls back to \ref json_emit_string_slow().
 *
 * @pre @c w and @c str must be valid and cannot be `null`.
 *
 * @param w The writer state.
 * @param str The string to escape.
 *
 * @return `true` on success, or `false` on invalid UTF-8.
 */
static inline b32 json_emit_string_long(json_writer_t *w, const string *str) {
  u64 scan = 0;
  while (scan + 8u <= str->len) {
    u64 word;
    memcpy(&word, str->base + scan, sizeof word);
    if (json_word_has_special(word))
      return json_emit_string_slow(w, str);

    scan += 8u;
  }

  if (scan < str->len) {
    u64 rest = str->len - scan;
    if (rest >= 4u) {
      u32 head;
      u32 tail;
      memcpy(&head, str->base + scan, sizeof head);
      memcpy(&tail, str->base + str->len - sizeof tail, sizeof tail);
      if (json_word32_has_special(head) || json_word32_has_special(tail))
        return json_emit_string_slow(w, str);
    } else
      while (scan < str->len) {
        u8 c = str->base[scan];
        if (c == '"' || c == '\\' || c < 0x20u || c >= 0x80u)
          return json_emit_string_slow(w, str);
        scan++;
      }
  }

  if (!json_ensure(w, str->len + 2u))
    return false;

  u8 *out = w->cursor;
  out[0] = '"';
  if (str->len > 0)
    json_copy_bytes(out + 1, str->base, str->len);

  out[str->len + 1] = '"';
  w->cursor += str->len + 2u;
  return true;
}

//
//
//

/**
 * @brief Appends an escaped JSON string, including quotes.
 *
 * @details Short strings are scanned and copied into the output buffer in
 * one pass when room is already available. Longer strings and escapes use the
 * word scan and slow path.
 *
 * @pre @c w and @c str must be valid and cannot be `null`.
 *
 * @param w The writer state.
 * @param str The string to escape.
 *
 * @return `true` on success, or `false` on invalid UTF-8.
 */
static inline b32 json_emit_string(json_writer_t *w, const string *str) {
  u64 len = str->len;
  if (len < 32u && (u64)(w->end - w->cursor) >= len + 2u) {
    u8 *out = w->cursor;
    out[0] = '"';
    for (u64 i = 0; i < len; i++) {
      u8 c = str->base[i];
      if (c == '"' || c == '\\' || c < 0x20u || c >= 0x80u)
        return json_emit_string_slow(w, str);

      out[i + 1u] = c;
    }

    out[len + 1u] = '"';
    w->cursor += len + 2u;
    return true;
  }

  return json_emit_string_long(w, str);
}

//
//
//

/**
 * @brief Counts the decimal digits of an unsigned 64-bit integer.
 *
 * @pre @c value is any 64-bit unsigned integer.
 *
 * @param value The value to measure.
 *
 * @return The digit count from 1 to 20.
 */
static inline u32 json_u64_digits(u64 value) {
  if (value < 10u)
    return 1;

  if (value < 100u)
    return 2;

  if (value < 1000u)
    return 3;

  if (value < 10000u)
    return 4;

  if (value < 100000u)
    return 5;

  if (value < 1000000u)
    return 6;

  if (value < 10000000u)
    return 7;

  if (value < 100000000u)
    return 8;

  if (value < 1000000000u)
    return 9;

  if (value < 10000000000u)
    return 10;

  if (value < 100000000000u)
    return 11;

  if (value < 1000000000000u)
    return 12;

  if (value < 10000000000000u)
    return 13;

  if (value < 100000000000000u)
    return 14;

  if (value < 1000000000000000u)
    return 15;

  if (value < 10000000000000000u)
    return 16;

  if (value < 100000000000000000u)
    return 17;

  if (value < 1000000000000000000u)
    return 18;

  if (value < UINT64_C(10000000000000000000))
    return 19;

  return 20;
}

//
//
//

/**
 * @brief Appends an integer with optional sign directly to a writer.
 *
 * @pre @c w must be valid and cannot be `null`.
 *
 * @param w The writer state.
 * @param magnitude The unsigned magnitude to write.
 * @param negative Whether to prefix a minus sign.
 */
static void json_emit_integer(json_writer_t *w, u64 magnitude, b32 negative) {
  u32 digits = json_u64_digits(magnitude);
  u32 len = digits + (negative ? 1u : 0u);
  if (!json_ensure(w, len))
    return;

  cstr *p = (cstr *)w->cursor + len;
  w->cursor += len;
  while (magnitude >= 100u) {
    u64 quotient = magnitude / 100u;
    u32 remainder = (u32)(magnitude - quotient * 100u);

    *--p = json_digits_lut[remainder * 2u + 1u];
    *--p = json_digits_lut[remainder * 2u];
    magnitude = quotient;
  }

  if (magnitude >= 10u) {
    *--p = json_digits_lut[magnitude * 2u + 1u];
    *--p = json_digits_lut[magnitude * 2u];
  } else
    *--p = (cstr)('0' + magnitude);

  if (negative)
    *--p = '-';
}

//
//
//

/**
 * @brief Converts a finite double into a Grisu2 significand and exponent.
 *
 * @pre @c value must be finite and nonzero.
 *
 * @param value The double to decompose.
 *
 * @return The normalized mantissa and exponent.
 */
static JSON_FORCE_INLINE json_diy_fp_t json_diy_fp_from_double(f64 value) {
  union {
    f64 d;
    u64 u;
  } bits = {.d = value};

  u32 biased = (u32)((bits.u >> 52) & 0x7FFu);
  u64 significand = bits.u & UINT64_C(0x000FFFFFFFFFFFFF);
  if (biased != 0)
    return (json_diy_fp_t){significand + (UINT64_C(1) << 52),
                           (i32)biased - 1075};

  return (json_diy_fp_t){significand, -1074};
}

//
//
//

/**
 * @brief Multiplies two Grisu2 floating point values.
 *
 * @pre @c a and @c b must be valid values.
 *
 * @param a The left value.
 * @param b The right value.
 *
 * @return The rounded 64-bit product.
 */
static json_diy_fp_t json_diy_fp_mul(json_diy_fp_t a, json_diy_fp_t b) {
#if defined(__SIZEOF_INT128__)
  __extension__ typedef unsigned __int128 json_u128_t;
  json_u128_t p = (json_u128_t)a.f * (json_u128_t)b.f;
  u64 high = (u64)(p >> 64);
  u64 low = (u64)p;
  if (low & (UINT64_C(1) << 63))
    high++;

  return (json_diy_fp_t){high, a.e + b.e + 64};
#else
  const u64 mask = UINT64_C(0xFFFFFFFF);
  u64 ah = a.f >> 32;
  u64 al = a.f & mask;
  u64 bh = b.f >> 32;
  u64 bl = b.f & mask;
  u64 albl = al * bl;
  u64 ahbl = ah * bl;
  u64 albh = al * bh;
  u64 ahbh = ah * bh;
  u64 mid = (albl >> 32) + (ahbl & mask) + (albh & mask) + (UINT64_C(1) << 31);

  return (json_diy_fp_t){ahbh + (ahbl >> 32) + (albh >> 32) + (mid >> 32),
                         a.e + b.e + 64};
#endif
}

//
//
//

/**
 * @brief Normalizes a Grisu2 value so its highest bit is set.
 *
 * @pre @c value must have a nonzero mantissa.
 *
 * @param value The value to normalize.
 *
 * @return The normalized value.
 */
static json_diy_fp_t json_diy_fp_normalize(json_diy_fp_t value) {
#if defined(_MSC_VER)
  unsigned long index;
  _BitScanReverse64(&index, value.f);
  i32 shift = 63 - (i32)index;
#else
  i32 shift = __builtin_clzll(value.f);
#endif
  return (json_diy_fp_t){value.f << shift, value.e - shift};
}

//
//
//

/**
 * @brief Computes the upper and lower rounding boundaries of a double.
 *
 * @pre @c value must be valid and positive.
 *
 * @param value The decomposed double.
 * @param minus Receives the lower boundary.
 * @param plus Receives the upper boundary.
 */
static JSON_FORCE_INLINE void json_diy_fp_boundaries(json_diy_fp_t value,
                                                     json_diy_fp_t *minus,
                                                     json_diy_fp_t *plus) {
  json_diy_fp_t pl =
      json_diy_fp_normalize((json_diy_fp_t){(value.f << 1) + 1, value.e - 1});
  json_diy_fp_t mi = value.f == (UINT64_C(1) << 52)
                         ? (json_diy_fp_t){(value.f << 2) - 1, value.e - 2}
                         : (json_diy_fp_t){(value.f << 1) - 1, value.e - 1};
  mi = json_diy_fp_normalize(mi);
  if (mi.e < pl.e)
    mi.f >>= pl.e - mi.e;
  else
    mi.f <<= mi.e - pl.e;

  mi.e = pl.e;
  *minus = mi;
  *plus = pl;
}

//
//
//

/**
 * @brief Looks up the cached power of ten for an exponent.
 *
 * @pre @c e must be a finite binary exponent.
 *
 * @param e The binary exponent.
 * @param decimal_exponent Receives the decimal exponent offset.
 *
 * @return The cached power of ten.
 */
static JSON_FORCE_INLINE json_diy_fp_t
json_get_cached_power(i32 e, i32 *decimal_exponent) {
  f64 dk = (-61 - e) * 0.30102999566398114 + 347.0;
  i32 k = (i32)dk;
  if (dk - k > 0.0)
    k++;

  u32 index = (u32)((k >> 3) + 1);
  *decimal_exponent = -(-348 + (i32)(index << 3));
  return (json_diy_fp_t){json_cached_f[index], json_cached_e[index]};
}

//
//
//

/**
 * @brief Adjusts the last generated digit to the nearest value.
 *
 * @pre @c buffer must have at least @c len bytes.
 *
 * @param buffer The digit buffer.
 * @param len The number of digits.
 * @param delta The allowed error.
 * @param rest The remaining error.
 * @param ten_kappa The place value of the last digit.
 * @param wp_w The upper boundary offset.
 */
static JSON_FORCE_INLINE void json_grisu_round(cstr *buffer, i32 len, u64 delta,
                                               u64 rest, u64 ten_kappa,
                                               u64 wp_w) {
  while (rest < wp_w && delta - rest >= ten_kappa &&
         (rest + ten_kappa < wp_w || wp_w - rest > rest + ten_kappa - wp_w)) {
    buffer[len - 1]--;
    rest += ten_kappa;
  }
}

//
//
//

/**
 * @brief Counts the decimal digits in a 32-bit value.
 *
 * @pre @c n must be less than 10^10.
 *
 * @param n The value to measure.
 *
 * @return The digit count from 1 to 10.
 */
static u32 json_count_digits(u32 n) {
  if (n < 10)
    return 1;

  if (n < 100)
    return 2;

  if (n < 1000)
    return 3;

  if (n < 10000)
    return 4;

  if (n < 100000)
    return 5;

  if (n < 1000000)
    return 6;

  if (n < 10000000)
    return 7;

  if (n < 100000000)
    return 8;

  if (n < 1000000000)
    return 9;

  return 10;
}

//
//
//

/**
 * @brief Generates the shortest decimal digits of a Grisu2 value.
 *
 * @pre @c W, @c Mp and @c length must be valid and cannot be `null`.
 *
 * @param W The scaled double value.
 * @param Mp The scaled upper boundary.
 * @param delta The scaled boundary width.
 * @param buffer Receives the digits.
 * @param length Receives the digit count.
 * @param decimal_exponent Receives the decimal exponent offset.
 */
static JSON_FORCE_INLINE void json_digit_gen(json_diy_fp_t W, json_diy_fp_t Mp,
                                             u64 delta, cstr *buffer,
                                             i32 *length,
                                             i32 *decimal_exponent) {
  static const u32 pow10u[10] = {
      1, 10, 100, 1000, 10000, 100000, 1000000, 10000000, 100000000, 1000000000,
  };

  json_diy_fp_t one = {UINT64_C(1) << -Mp.e, Mp.e};
  json_diy_fp_t wp_w = {Mp.f - W.f, Mp.e};
  u32 p1 = (u32)(Mp.f >> -one.e);
  u64 p2 = Mp.f & (one.f - 1);
  i32 kappa = (i32)json_count_digits(p1);
  *length = 0;

  while (kappa > 0) {
    u32 d;
    switch (kappa) {
    case 10:
      d = p1 / 1000000000;
      p1 %= 1000000000;
      break;

    case 9:
      d = p1 / 100000000;
      p1 %= 100000000;
      break;

    case 8:
      d = p1 / 10000000;
      p1 %= 10000000;
      break;

    case 7:
      d = p1 / 1000000;
      p1 %= 1000000;
      break;

    case 6:
      d = p1 / 100000;
      p1 %= 100000;
      break;

    case 5:
      d = p1 / 10000;
      p1 %= 10000;
      break;

    case 4:
      d = p1 / 1000;
      p1 %= 1000;
      break;

    case 3:
      d = p1 / 100;
      p1 %= 100;
      break;

    case 2:
      d = p1 / 10;
      p1 %= 10;
      break;

    case 1:
      d = p1;
      p1 = 0;
      break;

    default:
      d = 0;
      break;
    }

    if (d || *length)
      buffer[(*length)++] = (cstr)('0' + d);

    kappa--;
    u64 tmp = ((u64)p1 << -one.e) + p2;
    if (tmp <= delta) {
      *decimal_exponent += kappa;
      json_grisu_round(buffer, *length, delta, tmp,
                       (u64)pow10u[kappa] << -one.e, wp_w.f);
      return;
    }
  }

  for (;;) {
    p2 *= 10;
    delta *= 10;
    cstr d = (cstr)(p2 >> -one.e);
    if (d || *length)
      buffer[(*length)++] = (cstr)('0' + d);

    p2 &= one.f - 1;
    kappa--;
    if (p2 < delta) {
      *decimal_exponent += kappa;
      json_grisu_round(buffer, *length, delta, p2, one.f,
                       wp_w.f * pow10u[-kappa]);
      return;
    }
  }
}

//
//
//

/**
 * @brief Converts a positive finite double into Grisu2 digits.
 *
 * @pre @c value must be finite and positive.
 *
 * @param value The double to format.
 * @param buffer Receives the digit buffer.
 * @param length Receives the digit count.
 * @param decimal_exponent Receives the decimal exponent offset.
 */
static JSON_FORCE_INLINE void json_grisu2(f64 value, cstr *buffer, i32 *length,
                                          i32 *decimal_exponent) {
  json_diy_fp_t v = json_diy_fp_from_double(value);
  json_diy_fp_t wm, wp;
  json_diy_fp_boundaries(v, &wm, &wp);
  json_diy_fp_t cmk = json_get_cached_power(wp.e, decimal_exponent);
  json_diy_fp_t W = json_diy_fp_mul(json_diy_fp_normalize(v), cmk);
  json_diy_fp_t Wp = json_diy_fp_mul(wp, cmk);
  json_diy_fp_t Wm = json_diy_fp_mul(wm, cmk);

  Wm.f++;
  Wp.f--;
  json_digit_gen(W, Wp, Wp.f - Wm.f, buffer, length, decimal_exponent);
}

//
//
//

/**
 * @brief Writes a small decimal exponent.
 *
 * @pre @c buffer must have room for at least four bytes.
 *
 * @param exponent The exponent to write.
 * @param buffer Receives the digits.
 */
static JSON_FORCE_INLINE void json_write_exponent(i32 exponent, cstr *buffer) {
  if (exponent < 0) {
    *buffer++ = '-';
    exponent = -exponent;
  }

  if (exponent >= 100) {
    *buffer++ = (cstr)('0' + exponent / 100);
    exponent %= 100;
    const cstr *digits = json_digits_lut + exponent * 2;
    *buffer++ = digits[0];
    *buffer++ = digits[1];
  } else if (exponent >= 10) {
    const cstr *digits = json_digits_lut + exponent * 2;
    *buffer++ = digits[0];
    *buffer++ = digits[1];
  } else
    *buffer++ = (cstr)('0' + exponent);

  *buffer = '\0';
}

//
//
//

/**
 * @brief Places the decimal point in a Grisu2 digit buffer.
 *
 * @pre @c buffer must have room for at least 32 bytes.
 *
 * @param buffer The digits to rewrite in place.
 * @param length The number of digits.
 * @param exponent The decimal exponent offset.
 */
static JSON_FORCE_INLINE void json_prettify(cstr *buffer, i32 length,
                                            i32 exponent) {
  i32 kk = length + exponent;
  if (length <= kk && kk <= 21) {
    for (i32 i = length; i < kk; i++)
      buffer[i] = '0';

    buffer[kk] = '.';
    buffer[kk + 1] = '0';
    buffer[kk + 2] = '\0';
  } else if (0 < kk && kk <= 21) {
    memmove(&buffer[kk + 1], &buffer[kk], (u64)(length - kk));
    buffer[kk] = '.';
    buffer[length + 1] = '\0';
  } else if (-6 < kk && kk <= 0) {
    i32 offset = 2 - kk;
    memmove(&buffer[offset], &buffer[0], (u64)length);
    buffer[0] = '0';
    buffer[1] = '.';
    for (i32 i = 2; i < offset; i++)
      buffer[i] = '0';

    buffer[length + offset] = '\0';
  } else if (length == 1) {
    buffer[1] = 'e';
    json_write_exponent(kk - 1, &buffer[2]);
  } else {
    memmove(&buffer[2], &buffer[1], (u64)(length - 1));
    buffer[1] = '.';
    buffer[length + 1] = 'e';
    json_write_exponent(kk - 1, &buffer[length + 2]);
  }
}

//
//
//

/**
 * @brief Formats a finite double into a stack buffer.
 *
 * @details Uses a Grisu2 port adapted from RapidJSON's MIT-licensed `dtoa.h`
 * by Milo Yip, with the power-of-two boundary alignment fixed.
 *
 * @pre @c buffer must have room for at least 32 bytes and @c value must be
 * finite.
 *
 * @param value The finite double to format.
 * @param buffer Receives the NUL-terminated decimal form.
 *
 * @return The number of bytes written, excluding the terminator.
 */
static JSON_FORCE_INLINE u64 json_format_real(f64 value, cstr *buffer) {
  if (value == 0.0) {
    buffer[0] = '0';
    buffer[1] = '\0';
    return 1;
  }

  cstr *out = buffer;
  if (value < 0) {
    *out++ = '-';
    value = -value;
  }

  i32 length = 0;
  i32 exponent = 0;
  json_grisu2(value, out, &length, &exponent);
  json_prettify(out, length, exponent);

  return (u64)strlen(buffer);
}

//
//
//

/**
 * @brief Appends a real number using the shortest round-trip form.
 *
 * @pre @c w must be valid and cannot be `null`, and @c value must be finite.
 *
 * @param w The writer state.
 * @param value The finite real to write.
 *
 * @return `true` on success, or `false` on a non-finite value.
 */
static JSON_FORCE_INLINE b32 json_emit_real(json_writer_t *w, f64 value) {
  if (!(value == value && value <= DBL_MAX && value >= -DBL_MAX))
    return false;

  cstr buf[32];
  u64 len = json_format_real(value, buf);
  json_emit(w, (const u8 *)buf, len);
  return true;
}

//
//
//

/**
 * @brief Appends one JSONC comment to a writer.
 *
 * @details Rejects line comment bodies containing a newline or block comment
 * bodies containing a closing block delimiter, so the emitted comment stays
 * valid.
 *
 * @pre @c w and @c comment must be valid and cannot be `null`.
 *
 * @param w The writer state.
 * @param comment The comment to emit.
 *
 * @return `true` on success, or `false` on an invalid comment body.
 */
static b32 json_emit_comment(json_writer_t *w, const json_comment_t *comment) {
  if (comment->kind == JSON_COMMENT_LINE) {
    for (u64 i = 0; i < comment->text.len; i++) {
      u8 c = comment->text.base[i];
      if (c == '\n' || c == '\r')
        return false;
    }

    json_emit(w, (const u8 *)"//", 2u);
    json_emit(w, comment->text.base, comment->text.len);
    json_emit_byte(w, '\n');
    return !w->failed;
  }

  if (comment->kind == JSON_COMMENT_BLOCK) {
    for (u64 i = 0; i + 1u < comment->text.len; i++)
      if (comment->text.base[i] == '*' && comment->text.base[i + 1u] == '/')
        return false;

    json_emit(w, (const u8 *)"/*", 2u);
    json_emit(w, comment->text.base, comment->text.len);
    json_emit(w, (const u8 *)"*/", 2u);
    return !w->failed;
  }

  return false;
}

//
//
//

/**
 * @brief Appends a list of JSONC comments to a writer.
 *
 * @pre @c w and @c list must be valid and cannot be `null`.
 *
 * @param w The writer state.
 * @param list The comments to emit.
 *
 * @return `true` on success, or `false` on an invalid comment body.
 */
static b32 json_emit_comments(json_writer_t *w,
                              const json_comment_list_t *list) {
  if (list->len == 0)
    return true;
  if (list->items == null)
    return false;

  for (u64 i = 0; i < list->len; i++)
    if (!json_emit_comment(w, &list->items[i]))
      return false;

  return true;
}

//
//
//

/**
 * @brief Appends one JSONC comment to a pretty writer.
 *
 * @details Matches \ref json_emit_comment(), but ends line comments with the
 * configured newline sequence.
 *
 * @pre @c w and @c comment must be valid and cannot be `null`.
 *
 * @param w The writer state.
 * @param comment The comment to emit.
 *
 * @return `true` on success, or `false` on an invalid comment body.
 */
static b32 json_emit_comment_pretty(json_writer_t *w,
                                    const json_comment_t *comment) {
  if (comment->kind == JSON_COMMENT_LINE) {
    for (u64 i = 0; i < comment->text.len; i++) {
      u8 c = comment->text.base[i];
      if (c == '\n' || c == '\r')
        return false;
    }

    json_emit(w, (const u8 *)"//", 2u);
    json_emit(w, comment->text.base, comment->text.len);
    json_emit_newline(w);
    return !w->failed;
  }

  if (comment->kind == JSON_COMMENT_BLOCK) {
    for (u64 i = 0; i + 1u < comment->text.len; i++)
      if (comment->text.base[i] == '*' && comment->text.base[i + 1u] == '/')
        return false;

    json_emit(w, (const u8 *)"/*", 2u);
    json_emit(w, comment->text.base, comment->text.len);
    json_emit(w, (const u8 *)"*/", 2u);
    return !w->failed;
  }

  return false;
}

//
//
//

/**
 * @brief Appends a list of JSONC comments to a pretty writer.
 *
 * @pre @c w and @c list must be valid and cannot be `null`.
 *
 * @param w The writer state.
 * @param list The comments to emit.
 *
 * @return `true` on success, or `false` on an invalid comment body.
 */
static b32 json_emit_comments_pretty(json_writer_t *w,
                                     const json_comment_list_t *list) {
  if (list->len == 0)
    return true;
  if (list->items == null)
    return false;

  for (u64 i = 0; i < list->len; i++)
    if (!json_emit_comment_pretty(w, &list->items[i]))
      return false;

  return true;
}

//
//
//

/**
 * @brief Checks whether a string is a valid JSON number token.
 *
 * @details Accepts the RFC 8259 number grammar exactly; no conversion or
 * length cap is applied.
 *
 * @pre @c token cannot be `null`.
 *
 * @param token The token to validate.
 *
 * @return `true` when @c token is a non-empty valid JSON number.
 */
static JSON_FORCE_INLINE b32 json_number_valid(const string *token) {
  if (token->base == null || token->len == 0)
    return false;

  const u8 *base = token->base;
  u64 i = 0;
  if (base[i] == '-')
    i++;

  if (i >= token->len)
    return false;

  if (base[i] == '0') {
    i++;
  } else if (base[i] >= '1' && base[i] <= '9') {
    i++;
    while (i < token->len && json_is_digit(base[i]))
      i++;
  } else {
    return false;
  }

  if (i < token->len && base[i] == '.') {
    i++;
    if (i >= token->len || !json_is_digit(base[i]))
      return false;

    while (i < token->len && json_is_digit(base[i]))
      i++;
  }

  if (i < token->len && (base[i] == 'e' || base[i] == 'E')) {
    i++;
    if (i < token->len && (base[i] == '+' || base[i] == '-'))
      i++;

    if (i >= token->len || !json_is_digit(base[i]))
      return false;

    while (i < token->len && json_is_digit(base[i]))
      i++;
  }

  return i == token->len;
}

//
//
//

/**
 * @brief Emits a pretty JSONC comma before a value's trailing comments.
 *
 * @details Moves the comma between siblings ahead of the current value's
 * trailing comments so a trailing line comment does not push the comma to the
 * start of the next line. The frame records the early comma so the unwind step
 * skips it.
 *
 * @pre @c w must be valid and cannot be `null`; @c stack must be valid and
 * cannot be `null` when @c depth is greater than zero.
 *
 * @param w The writer state.
 * @param stack The active container stack.
 * @param depth The number of active container frames.
 */
static inline void json_emit_early_comma(json_writer_t *w,
                                         json_write_frame_pretty_t *stack,
                                         u64 depth) {
  if (!w->pretty || !w->jsonc || depth == 0)
    return;

  json_write_frame_pretty_t *frame = &stack[depth - 1u];
  const json_value_t *container = frame->container;
  u64 len = container->type == JSON_ARRAY ? container->as.array.len
                                          : container->as.object.len;
  if (frame->index + 1u < len) {
    json_emit_byte(w, ',');
    frame->comma_emitted = true;
  }
}

//
//
//

/**
 * @brief Writes one value tree with an explicit container stack.
 *
 * @pre @c w and @c value must be valid and cannot be `null`.
 *
 * @param w The writer state.
 * @param value The value to write.
 *
 * @return `true` on success, or `false` on invalid UTF-8, a non-finite real,
 * an invalid big-number token, or an unknown type tag.
 */
static b32 json_write_value(json_writer_t *w, const json_value_t *value) {
  json_write_frame_t local[64];
  json_write_frame_t *stack = local;
  u64 stack_cap = sizeof local / sizeof local[0];
  u64 depth = 0;

  for (;;) {
    if (w->jsonc && value->comments != null) {
      if (!json_emit_comments(w, &value->comments->leading))
        return false;
    }

    switch (value->type) {
    case JSON_NULL:
      json_emit(w, (const u8 *)"null", 4u);
      break;

    case JSON_BOOL:
      if (value->as.boolean)
        json_emit(w, (const u8 *)"true", 4u);
      else
        json_emit(w, (const u8 *)"false", 5u);
      break;

    case JSON_INT: {
      i64 integer = value->as.integer;
      if (integer < 0)
        json_emit_integer(w, (u64)(-(integer + 1)) + 1u, true);
      else
        json_emit_integer(w, (u64)integer, false);
      break;
    }

    case JSON_UINT:
      json_emit_integer(w, value->as.uinteger, false);
      break;

    case JSON_REAL:
      if (!json_emit_real(w, value->as.real))
        return false;
      break;

    case JSON_BIG:
      if (!json_number_valid(&value->as.big))
        return false;

      json_emit(w, value->as.big.base, value->as.big.len);
      break;

    case JSON_STRING:
      if (!json_emit_string(w, &value->as.string))
        return false;
      break;

    case JSON_ARRAY:
      json_emit_byte(w, '[');
      if (value->as.array.len > 0) {
        if (depth == stack_cap) {
          u64 next_cap = stack_cap * 2u;
          json_write_frame_t *next =
              arena_alloc(w->arena, json_write_frame_t, next_cap);

          memcpy(next, stack, depth * sizeof(json_write_frame_t));
          stack = next;
          stack_cap = next_cap;
        }

        stack[depth++] = (json_write_frame_t){value, 0};
        value = value->as.array.items[0];
        continue;
      }

      if (w->jsonc && value->comments != null) {
        if (!json_emit_comments(w, &value->comments->inner))
          return false;
      }

      json_emit_byte(w, ']');
      break;

    case JSON_OBJECT:
      json_emit_byte(w, '{');
      if (value->as.object.len > 0) {
        if (depth == stack_cap) {
          u64 next_cap = stack_cap * 2u;
          json_write_frame_t *next =
              arena_alloc(w->arena, json_write_frame_t, next_cap);
          memcpy(next, stack, depth * sizeof(json_write_frame_t));
          stack = next;
          stack_cap = next_cap;
        }

        stack[depth++] = (json_write_frame_t){value, 0};
        if (!json_emit_string(w, &value->as.object.entries[0].key))
          return false;

        json_emit_byte(w, ':');
        value = value->as.object.entries[0].value;
        continue;
      }

      if (w->jsonc && value->comments != null) {
        if (!json_emit_comments(w, &value->comments->inner))
          return false;
      }

      json_emit_byte(w, '}');
      break;

    default:
      return false;
    }

    if (w->jsonc && value->comments != null)
      if (!json_emit_comments(w, &value->comments->trailing))
        return false;

    for (;;) {
      if (depth == 0)
        return !w->failed;

      json_write_frame_t *frame = &stack[depth - 1u];
      const json_value_t *container = frame->container;
      if (container->type == JSON_ARRAY) {
        frame->index++;
        if (frame->index < container->as.array.len) {
          json_emit_byte(w, ',');
          value = container->as.array.items[frame->index];
          break;
        }

        if (w->jsonc && container->comments != null)
          if (!json_emit_comments(w, &container->comments->inner))
            return false;

        json_emit_byte(w, ']');
        depth--;
        if (w->jsonc && container->comments != null)
          if (!json_emit_comments(w, &container->comments->trailing))
            return false;
      } else {
        frame->index++;
        if (frame->index < container->as.object.len) {
          json_emit_byte(w, ',');
          if (!json_emit_string(
                  w, &container->as.object.entries[frame->index].key))
            return false;

          json_emit_byte(w, ':');
          value = container->as.object.entries[frame->index].value;
          break;
        }

        if (w->jsonc && container->comments != null)
          if (!json_emit_comments(w, &container->comments->inner))
            return false;

        json_emit_byte(w, '}');
        depth--;
        if (w->jsonc && container->comments != null)
          if (!json_emit_comments(w, &container->comments->trailing))
            return false;
      }
    }
  }
}

//
//
//

/**
 * @brief Writes one pretty value tree with an explicit container stack.
 *
 * @pre @c w and @c value must be valid and cannot be `null`.
 *
 * @param w The writer state.
 * @param value The value to write.
 *
 * @return `true` on success, or `false` on invalid UTF-8, a non-finite real,
 * an invalid big-number token, or an unknown type tag.
 */
static b32 json_write_value_pretty(json_writer_t *w,
                                   const json_value_t *value) {
  json_write_frame_pretty_t local[64];
  json_write_frame_pretty_t *stack = local;
  u64 stack_cap = sizeof local / sizeof local[0];
  u64 depth = 0;

  for (;;) {
    if (w->jsonc && value->comments != null) {
      if (!json_emit_comments_pretty(w, &value->comments->leading))
        return false;
    }

    if (w->pretty && json_at_line_start(w))
      json_emit_indent(w, depth);

    switch (value->type) {
    case JSON_NULL:
      json_emit(w, (const u8 *)"null", 4u);
      break;

    case JSON_BOOL:
      if (value->as.boolean)
        json_emit(w, (const u8 *)"true", 4u);
      else
        json_emit(w, (const u8 *)"false", 5u);
      break;

    case JSON_INT: {
      i64 integer = value->as.integer;
      if (integer < 0)
        json_emit_integer(w, (u64)(-(integer + 1)) + 1u, true);
      else
        json_emit_integer(w, (u64)integer, false);
      break;
    }

    case JSON_UINT:
      json_emit_integer(w, value->as.uinteger, false);
      break;

    case JSON_REAL:
      if (!json_emit_real(w, value->as.real))
        return false;
      break;

    case JSON_BIG:
      if (!json_number_valid(&value->as.big))
        return false;

      json_emit(w, value->as.big.base, value->as.big.len);
      break;

    case JSON_STRING:
      if (!json_emit_string(w, &value->as.string))
        return false;
      break;

    case JSON_ARRAY:
      json_emit_byte(w, '[');
      if (value->as.array.len > 0) {
        if (w->pretty)
          json_emit_break_indent(w, depth + 1u);

        if (depth == stack_cap) {
          u64 next_cap = stack_cap * 2u;
          json_write_frame_pretty_t *next =
              arena_alloc(w->arena, json_write_frame_pretty_t, next_cap);

          memcpy(next, stack, depth * sizeof(json_write_frame_pretty_t));
          stack = next;
          stack_cap = next_cap;
        }

        stack[depth++] = (json_write_frame_pretty_t){value, 0, false};
        value = value->as.array.items[0];
        continue;
      }

      if (w->jsonc && value->comments != null) {
        if (w->pretty && value->comments->inner.len > 0)
          json_emit_break_indent(w, depth + 1u);
        if (!json_emit_comments_pretty(w, &value->comments->inner))
          return false;
        if (w->pretty && value->comments->inner.len > 0)
          json_emit_break_indent(w, depth);
      }

      json_emit_byte(w, ']');
      break;

    case JSON_OBJECT:
      json_emit_byte(w, '{');
      if (value->as.object.len > 0) {
        if (w->pretty)
          json_emit_break_indent(w, depth + 1u);

        if (depth == stack_cap) {
          u64 next_cap = stack_cap * 2u;
          json_write_frame_pretty_t *next =
              arena_alloc(w->arena, json_write_frame_pretty_t, next_cap);
          memcpy(next, stack, depth * sizeof(json_write_frame_pretty_t));
          stack = next;
          stack_cap = next_cap;
        }

        stack[depth++] = (json_write_frame_pretty_t){value, 0, false};
        if (!json_emit_string(w, &value->as.object.entries[0].key))
          return false;

        json_emit_colon(w);
        value = value->as.object.entries[0].value;
        continue;
      }

      if (w->jsonc && value->comments != null) {
        if (w->pretty && value->comments->inner.len > 0)
          json_emit_break_indent(w, depth + 1u);
        if (!json_emit_comments_pretty(w, &value->comments->inner))
          return false;
        if (w->pretty && value->comments->inner.len > 0)
          json_emit_break_indent(w, depth);
      }

      json_emit_byte(w, '}');
      break;

    default:
      return false;
    }

    json_emit_early_comma(w, stack, depth);

    if (w->jsonc && value->comments != null)
      if (!json_emit_comments_pretty(w, &value->comments->trailing))
        return false;

    for (;;) {
      if (depth == 0)
        return !w->failed;

      json_write_frame_pretty_t *frame = &stack[depth - 1u];
      const json_value_t *container = frame->container;
      if (container->type == JSON_ARRAY) {
        frame->index++;
        if (frame->index < container->as.array.len) {
          if (!frame->comma_emitted)
            json_emit_byte(w, ',');
          frame->comma_emitted = false;
          if (w->pretty)
            json_emit_break_indent(w, depth);
          value = container->as.array.items[frame->index];
          break;
        }

        if (w->jsonc && container->comments != null) {
          if (w->pretty && container->comments->inner.len > 0)
            json_emit_break_indent(w, depth);
          if (!json_emit_comments_pretty(w, &container->comments->inner))
            return false;
        }

        if (w->pretty)
          json_emit_break_indent(w, depth - 1u);
        json_emit_byte(w, ']');
        depth--;
        json_emit_early_comma(w, stack, depth);
        if (w->jsonc && container->comments != null)
          if (!json_emit_comments_pretty(w, &container->comments->trailing))
            return false;
      } else {
        frame->index++;
        if (frame->index < container->as.object.len) {
          if (!frame->comma_emitted)
            json_emit_byte(w, ',');
          frame->comma_emitted = false;
          if (w->pretty)
            json_emit_break_indent(w, depth);
          if (!json_emit_string(
                  w, &container->as.object.entries[frame->index].key))
            return false;

          json_emit_colon(w);
          value = container->as.object.entries[frame->index].value;
          break;
        }

        if (w->jsonc && container->comments != null) {
          if (w->pretty && container->comments->inner.len > 0)
            json_emit_break_indent(w, depth);
          if (!json_emit_comments_pretty(w, &container->comments->inner))
            return false;
        }

        if (w->pretty)
          json_emit_break_indent(w, depth - 1u);
        json_emit_byte(w, '}');
        depth--;
        json_emit_early_comma(w, stack, depth);
        if (w->jsonc && container->comments != null)
          if (!json_emit_comments_pretty(w, &container->comments->trailing))
            return false;
      }
    }
  }
}

//
//
//

/**
 * @brief Parses a JSON or JSONC document into an arena-owned value tree.
 *
 * @pre @c arena and @c src must be valid and cannot be `null`.
 *
 * @param arena The arena to allocate the result from.
 * @param src The input text.
 * @param err Optional destination for failure details, or `null`.
 * @param jsonc Whether to accept comments and single-quoted strings.
 * @param big Whether to preserve out-of-range numbers as \ref JSON_BIG.
 *
 * @return The root value, or `null` when parsing fails.
 */
static json_value_t *json_parse_impl(arena_t *arena, const string *src,
                                     json_error_t *err, b32 jsonc, b32 big) {
  htils_assert(arena != null && "Arena cannot be null.");
  htils_assert(src != null && "Source string cannot be null.");
  json_clear_error(err);

  temp_arena_t temp = temp_arena_new(arena);
  json_parser_t parser = {
      .arena = arena,
      .base = src->base,
      .len = src->len,
      .pos = 0,
      .jsonc = jsonc,
      .big = big,
      .message = null,
      .offset = 0,
      .block = null,
      .block_used = 0,
      .scratch = null,
      .scratch_left = 0,
      .pending = {0},
      .pending_cap = 0,
  };

  json_skip_ws(&parser);
  json_value_t *root = null;
  if (parser.pos >= parser.len)
    json_fail(&parser, "unexpected end of input", parser.len);
  else
    root = json_parse_value(&parser, 0);

  if (root != null) {
    json_skip_ws(&parser);
    if (parser.message != null)
      root = null;
    else if (parser.pos != parser.len) {
      json_fail(&parser, "unexpected trailing content", parser.pos);
      root = null;
    } else
      json_take_pending(&parser, root, JSON_COMMENT_SLOT_TRAILING);
  }

  if (root == null) {
    temp_arena_free(temp);
    if (err != null) {
      const cstr *message = parser.message ? parser.message : "invalid JSON";
      u64 offset = parser.offset <= parser.len ? parser.offset : parser.len;
      err->message = message;
      json_set_error_location(err, &parser, offset);
    }

    return null;
  }

  return root;
}

//
//
//

/**
 * @brief Writes a compact value tree into a builder with optional comments.
 *
 * @details Kept separate from the pretty options path so the compiler can
 * specialize \ref json_write() and \ref json_write_jsonc() with the comment
 * flag constant, matching their throughput before pretty support existed.
 *
 * @pre @c builder and @c value must be valid and cannot be `null`.
 *
 * @param builder The builder to append to.
 * @param value The root value to write.
 * @param jsonc Whether to emit attached comments.
 * @param trailing_newline Whether to append a newline after the root value.
 * @param newline The line ending for @c trailing_newline.
 *
 * @return `true` on success, or `false` on a write failure.
 */
static b32 json_write_impl_compact(string_builder_t *builder,
                                   const json_value_t *value, b32 jsonc,
                                   b32 trailing_newline,
                                   json_newline_kind_t newline) {
  htils_assert(builder != null && "Builder cannot be null.");
  htils_assert(value != null && "Value cannot be null.");

  json_writer_t writer = {
      .arena = builder->arena,
      .base = builder->str->base,
      .cursor = builder->str->base + builder->str->len,
      .end = builder->str->base + builder->cap,
      .failed = false,
      .jsonc = jsonc,
      .trailing_newline = trailing_newline,
      .newline = newline,
  };

  if (!json_write_value(&writer, value) || writer.failed)
    return false;

  if (writer.trailing_newline) {
    json_emit_newline(&writer);
    if (writer.failed)
      return false;
  }

  builder->str->base = writer.base;
  builder->str->len = (u64)(writer.cursor - writer.base);
  builder->cap = (u64)(writer.end - writer.base);
  return true;
}

//
//
//

/**
 * @brief Writes a value tree into a builder with explicit options.
 *
 * @pre @c builder and @c value must be valid and cannot be `null`; @c options
 * may be `null` for compact strict JSON.
 *
 * @param builder The builder to append to.
 * @param value The root value to write.
 * @param options Formatting options, or `null` for compact defaults.
 *
 * @return `true` on success, or `false` on a write failure.
 */
static b32 json_write_impl(string_builder_t *builder, const json_value_t *value,
                           const json_write_options_t *options) {
  htils_assert(builder != null && "Builder cannot be null.");
  htils_assert(value != null && "Value cannot be null.");

  json_write_options_t defaults = {0};
  if (options == null)
    options = &defaults;

  json_writer_t writer = {
      .arena = builder->arena,
      .base = builder->str->base,
      .cursor = builder->str->base + builder->str->len,
      .end = builder->str->base + builder->cap,
      .failed = false,
      .jsonc = options->jsonc,
      .pretty = options->pretty,
      .trailing_newline = options->trailing_newline,
      .indent_width = options->indent_width,
      .indent_kind = options->indent_kind,
      .newline = options->newline,
      .colon_style = options->colon_style,
  };

  if (!json_write_value_pretty(&writer, value) || writer.failed)
    return false;

  if (writer.trailing_newline) {
    json_emit_newline(&writer);
    if (writer.failed)
      return false;
  }

  builder->str->base = writer.base;
  builder->str->len = (u64)(writer.cursor - writer.base);
  builder->cap = (u64)(writer.end - writer.base);
  return true;
}

//
//
//

json_value_t *json_parse(arena_t *arena, const string *src, json_error_t *err) {
  return json_parse_impl(arena, src, err, false, false);
}

json_value_t *json_parse_big(arena_t *arena, const string *src,
                             json_error_t *err) {
  return json_parse_impl(arena, src, err, false, true);
}

json_value_t *json_parse_jsonc(arena_t *arena, const string *src,
                               json_error_t *err) {
  return json_parse_impl(arena, src, err, true, false);
}

json_value_t *json_parse_jsonc_big(arena_t *arena, const string *src,
                                   json_error_t *err) {
  return json_parse_impl(arena, src, err, true, true);
}

b32 json_write(string_builder_t *builder, const json_value_t *value) {
  return json_write_impl_compact(builder, value, false, false, JSON_NEWLINE_LF);
}

b32 json_write_jsonc(string_builder_t *builder, const json_value_t *value) {
  return json_write_impl_compact(builder, value, true, false, JSON_NEWLINE_LF);
}

b32 json_write_opts(string_builder_t *builder, const json_value_t *value,
                    const json_write_options_t *options) {
  json_write_options_t defaults = {0};
  if (options == null)
    options = &defaults;

  if (!options->pretty)
    return json_write_impl_compact(builder, value, options->jsonc,
                                   options->trailing_newline, options->newline);

  return json_write_impl(builder, value, options);
}

const json_value_t *json_object_get(const json_value_t *object,
                                    const string *key) {
  htils_assert(object != null && "Value cannot be null.");
  htils_assert(key != null && "Key cannot be null.");
  if (object->type != JSON_OBJECT)
    return null;

  json_object_entry_t *entries = object->as.object.entries;
  u64 len = object->as.object.len;
  if (entries == null || len == 0)
    return null;

  json_object_block_t *block = json_object_block_of(entries);
  u64 index = 0;
  if (!json_object_find_entry(block, len, key, &index))
    return null;

  return entries[index].value;
}

const json_value_t *json_array_get(const json_value_t *array, u64 index) {
  htils_assert(array != null && "Value cannot be null.");
  if (array->type != JSON_ARRAY || index >= array->as.array.len)
    return null;

  return array->as.array.items[index];
}
