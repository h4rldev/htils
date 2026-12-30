/***********************************/

#include <float.h>
#include <stdlib.h>
#include <string.h>

#include <htils/assert.h>
#include <htils/basictypes.h>
#include <htils/kdl.h>

/***********************************/

/** The default maximum child nesting depth. */
#define KDL_MAX_DEPTH 512u

/** The maximum length of a numeric token, exclusive. */
#define KDL_MAX_NUMBER 512u

/** The number of frames in the validator's local stack. */
#define KDL_LOCAL_FRAMES (KDL_MAX_DEPTH + 1u)

/** The size of the validator's local multiline buffer. */
#define KDL_LOCAL_STRING 1024u

/** Bit set when an ASCII byte is KDL unicode-space. */
#define KDL_ASCII_SPACE 0x01u

/** Bit set when an ASCII byte is a KDL newline sequence. */
#define KDL_ASCII_NEWLINE 0x02u

/** Bit set when an ASCII byte can appear in a KDL identifier. */
#define KDL_ASCII_IDENT 0x04u

/** Bit set when an ASCII byte is a plain literal string byte. */
#define KDL_ASCII_STRING 0x08u

/** Marks a function as always inlined. */
#if defined(_MSC_VER)
#define KDL_FORCE_INLINE __forceinline
#elif defined(__GNUC__) || defined(__clang__)
#define KDL_FORCE_INLINE inline __attribute__((always_inline))
#else
#define KDL_FORCE_INLINE inline
#endif

//
//
//

/**
 * @brief A 64-bit floating point mantissa and binary exponent.
 *
 * @details Used by the Grisu2 decimal conversion path.
 */
typedef struct kdl_diy_fp {
  u64 f; /**< Normalized mantissa. */
  i32 e; /**< Binary exponent. */
} kdl_diy_fp_t;

//
//
//

/**
 * @brief The package states of a node on the parser frame stack.
 */
typedef enum kdl_frame_state {
  KDL_FRAME_HEADER,         /**< Parsing entries before any child block. */
  KDL_FRAME_CHILDREN,       /**< Inside a real child block. */
  KDL_FRAME_SKIP_CHILDREN,  /**< Inside a slashdashed child block. */
  KDL_FRAME_PRE_CHILDREN,   /**< After a slashdashed child block. */
  KDL_FRAME_AFTER_CHILDREN, /**< After a real child block closed. */
} kdl_frame_state_t;

//
//
//

/**
 * @brief One open node on the parser's iterative frame stack.
 */
typedef struct kdl_frame {
  kdl_frame_state_t state; /**< Which part of the node is being scanned. */
  kdl_frame_state_t prev;  /**< State restored after a skipped block. */
  b32 mute;                /**< Suppress events for this node and children. */
  b32 have_sep;            /**< Separator already consumed after an entry. */
} kdl_frame_t;

//
//
//

/**
 * @brief Mutable parser state shared by the pull parser and validator.
 */
typedef struct kdl_parser {
  arena_t *arena;      /**< Arena for parser state and rewritten bytes. */
  arena_t *scratch;    /**< Scratch arena for decoded event strings. */
  u64 scratch_pos;     /**< Scratch position cleared on every next call. */
  const u8 *base;      /**< Bytes being parsed. */
  u64 len;             /**< Length of @c base in bytes. */
  u64 pos;             /**< Current byte offset. */
  u32 max_depth;       /**< Maximum open child blocks. */
  u32 depth;           /**< Number of currently open child blocks. */
  b32 validate_only;   /**< Suppress events and decoded output storage. */
  b32 started;         /**< Document prologue has been consumed. */
  b32 eof_reached;     /**< End of document event has been returned. */
  b32 failed;          /**< A syntax error was recorded. */
  b32 finished;        /**< Validation reached the end without error. */
  const cstr *message; /**< Static error message, or `null`. */
  u64 err_offset;      /**< Error byte offset. */
  u32 err_line;        /**< One-based error line. */
  u32 err_column;      /**< One-based error byte column. */
  kdl_frame_t *frames; /**< Open node frames. */
  u64 frame_len;       /**< Frames currently in use. */
  u64 frame_cap;       /**< Frames allocated in @c frames. */
} kdl_parser_t;

//
//
//

/**
 * @brief A growable byte buffer used while decoding strings.
 *
 * @details Starts on caller-provided stack storage when available, then grows
 * by allocating from @c arena and copying the current contents. The arena may
 * be a scratch arena whose lifetime the caller manages.
 */
typedef struct kdl_buffer {
  u8 *base;       /**< Current bytes. */
  u64 len;        /**< Bytes used. */
  u64 cap;        /**< Bytes available in @c base. */
  arena_t *arena; /**< Arena used when growth is needed. */
} kdl_buffer_t;

//
//
//

/**
 * @brief The output layout state of a KDL writer.
 */
typedef enum kdl_writer_state {
  KDL_WRITER_EMPTY,    /**< No node emitted yet. */
  KDL_WRITER_HEADER,   /**< Current node header is open. */
  KDL_WRITER_CHILDREN, /**< Just opened a child block, no child emitted. */
  KDL_WRITER_COMPLETE, /**< Current node is complete. */
  KDL_WRITER_FINISHED, /**< Finish succeeded. */
} kdl_writer_state_t;

//
//
//

/**
 * @brief Mutable writer state.
 */
typedef struct kdl_writer {
  arena_t *arena;            /**< Arena for writer state. */
  string_builder_t *builder; /**< Builder receiving output. */
  u64 start_len;             /**< Builder length before the first emit. */
  u64 start_cap;             /**< Builder capacity before the first emit. */
  u8 *start_base;            /**< Builder base before the first emit. */
  u64 depth;                 /**< Current child nesting depth. */
  u32 indent;                /**< Spaces per nesting level. */
  b32 quote_all_names;       /**< Quote every node and property name. */
  b32 ascii_only;            /**< Escape non-ASCII string code points. */
  b32 trailing_newline;      /**< Append a newline on finish. */
  b32 failed;                /**< A failure occurred and was rolled back. */
  b32 after_newline;         /**< Output currently ends just after LF. */
  kdl_writer_state_t state;  /**< Current emission state. */
} kdl_writer_t;

//
//
//

/**
 * @brief ASCII classification flags used by the scanner fast paths.
 *
 * @details Indexed only for bytes below 0x80; the bits are
 * \ref KDL_ASCII_SPACE, \ref KDL_ASCII_NEWLINE, \ref KDL_ASCII_IDENT, and
 * \ref KDL_ASCII_STRING.
 */
static const u8 kdl_ascii_flags[128] = {
    0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x09u, 0x02u,
    0x02u, 0x02u, 0x02u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u,
    0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x09u,
    0x0Cu, 0x00u, 0x08u, 0x0Cu, 0x0Cu, 0x0Cu, 0x0Cu, 0x08u, 0x08u, 0x0Cu, 0x0Cu,
    0x0Cu, 0x0Cu, 0x0Cu, 0x08u, 0x0Cu, 0x0Cu, 0x0Cu, 0x0Cu, 0x0Cu, 0x0Cu, 0x0Cu,
    0x0Cu, 0x0Cu, 0x0Cu, 0x0Cu, 0x08u, 0x0Cu, 0x08u, 0x0Cu, 0x0Cu, 0x0Cu, 0x0Cu,
    0x0Cu, 0x0Cu, 0x0Cu, 0x0Cu, 0x0Cu, 0x0Cu, 0x0Cu, 0x0Cu, 0x0Cu, 0x0Cu, 0x0Cu,
    0x0Cu, 0x0Cu, 0x0Cu, 0x0Cu, 0x0Cu, 0x0Cu, 0x0Cu, 0x0Cu, 0x0Cu, 0x0Cu, 0x0Cu,
    0x0Cu, 0x0Cu, 0x0Cu, 0x08u, 0x00u, 0x08u, 0x0Cu, 0x0Cu, 0x0Cu, 0x0Cu, 0x0Cu,
    0x0Cu, 0x0Cu, 0x0Cu, 0x0Cu, 0x0Cu, 0x0Cu, 0x0Cu, 0x0Cu, 0x0Cu, 0x0Cu, 0x0Cu,
    0x0Cu, 0x0Cu, 0x0Cu, 0x0Cu, 0x0Cu, 0x0Cu, 0x0Cu, 0x0Cu, 0x0Cu, 0x0Cu, 0x0Cu,
    0x0Cu, 0x0Cu, 0x08u, 0x0Cu, 0x08u, 0x0Cu, 0x00u,
};

/**
 * @brief Two-digit decimal pairs used by the writer.
 */
static const cstr kdl_digits_lut[] = "0001020304050607080910111213141516171819"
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
static const u64 kdl_cached_f[87] = {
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
 * @brief Binary exponents of \ref kdl_cached_f.
 */
static const i16 kdl_cached_e[87] = {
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
 * @brief Decodes one UTF-8 sequence into a Unicode scalar value.
 *
 * @pre
 * - @c bytes must be valid and cannot be `null`.
 * - @c avail must be greater than 0.
 * - @c out cannot be `null`.
 *
 * @param bytes The bytes to decode.
 * @param avail The number of readable bytes at @c bytes.
 * @param out Receives the decoded code point.
 *
 * @return The bytes consumed from 1 to 4, or `0` for invalid UTF-8.
 */
static u64 kdl_utf8_decode(const u8 *bytes, u64 avail, u32 *out) {
  u8 c = bytes[0];
  if (c < 0x80u) {
    *out = c;
    return 1;
  }

  if (c >= 0xC2u && c <= 0xDFu) {
    if (avail >= 2u && (bytes[1] & 0xC0u) == 0x80u) {
      *out = ((u32)(c & 0x1Fu) << 6u) | (u32)(bytes[1] & 0x3Fu);
      return 2;
    }

    return 0;
  }

  if (c == 0xE0u) {
    if (avail >= 3u && bytes[1] >= 0xA0u && bytes[1] <= 0xBFu &&
        (bytes[2] & 0xC0u) == 0x80u) {
      *out = ((u32)(c & 0x0Fu) << 12u) | ((u32)(bytes[1] & 0x3Fu) << 6u) |
             (u32)(bytes[2] & 0x3Fu);
      return 3;
    }

    return 0;
  }

  if ((c >= 0xE1u && c <= 0xECu) || (c >= 0xEEu && c <= 0xEFu)) {
    if (avail >= 3u && (bytes[1] & 0xC0u) == 0x80u &&
        (bytes[2] & 0xC0u) == 0x80u) {
      *out = ((u32)(c & 0x0Fu) << 12u) | ((u32)(bytes[1] & 0x3Fu) << 6u) |
             (u32)(bytes[2] & 0x3Fu);
      return 3;
    }

    return 0;
  }

  if (c == 0xEDu) {
    if (avail >= 3u && bytes[1] >= 0x80u && bytes[1] <= 0x9Fu &&
        (bytes[2] & 0xC0u) == 0x80u) {
      *out = ((u32)(c & 0x0Fu) << 12u) | ((u32)(bytes[1] & 0x3Fu) << 6u) |
             (u32)(bytes[2] & 0x3Fu);
      return 3;
    }

    return 0;
  }

  if (c == 0xF0u) {
    if (avail >= 4u && bytes[1] >= 0x90u && bytes[1] <= 0xBFu &&
        (bytes[2] & 0xC0u) == 0x80u && (bytes[3] & 0xC0u) == 0x80u) {
      *out = ((u32)(c & 0x07u) << 18u) | ((u32)(bytes[1] & 0x3Fu) << 12u) |
             ((u32)(bytes[2] & 0x3Fu) << 6u) | (u32)(bytes[3] & 0x3Fu);
      return 4;
    }

    return 0;
  }

  if (c >= 0xF1u && c <= 0xF3u) {
    if (avail >= 4u && (bytes[1] & 0xC0u) == 0x80u &&
        (bytes[2] & 0xC0u) == 0x80u && (bytes[3] & 0xC0u) == 0x80u) {
      *out = ((u32)(c & 0x07u) << 18u) | ((u32)(bytes[1] & 0x3Fu) << 12u) |
             ((u32)(bytes[2] & 0x3Fu) << 6u) | (u32)(bytes[3] & 0x3Fu);
      return 4;
    }

    return 0;
  }

  if (c == 0xF4u) {
    if (avail >= 4u && bytes[1] >= 0x80u && bytes[1] <= 0x8Fu &&
        (bytes[2] & 0xC0u) == 0x80u && (bytes[3] & 0xC0u) == 0x80u) {
      *out = ((u32)(c & 0x07u) << 18u) | ((u32)(bytes[1] & 0x3Fu) << 12u) |
             ((u32)(bytes[2] & 0x3Fu) << 6u) | (u32)(bytes[3] & 0x3Fu);
      return 4;
    }

    return 0;
  }

  return 0;
}

//
//
//

/**
 * @brief Encodes a Unicode scalar value as UTF-8.
 *
 * @pre @c cp must be a valid Unicode scalar value and @c out cannot be
 * `null`.
 *
 * @param cp The code point to encode.
 * @param out Receives between one and four bytes.
 *
 * @return The number of bytes written.
 */
static u64 kdl_utf8_encode(u32 cp, u8 *out) {
  if (cp < 0x80u) {
    out[0] = (u8)cp;
    return 1;
  }

  if (cp < 0x800u) {
    out[0] = (u8)(0xC0u | (cp >> 6u));
    out[1] = (u8)(0x80u | (cp & 0x3Fu));
    return 2;
  }

  if (cp < 0x10000u) {
    out[0] = (u8)(0xE0u | (cp >> 12u));
    out[1] = (u8)(0x80u | ((cp >> 6u) & 0x3Fu));
    out[2] = (u8)(0x80u | (cp & 0x3Fu));
    return 3;
  }

  out[0] = (u8)(0xF0u | (cp >> 18u));
  out[1] = (u8)(0x80u | ((cp >> 12u) & 0x3Fu));
  out[2] = (u8)(0x80u | ((cp >> 6u) & 0x3Fu));
  out[3] = (u8)(0x80u | (cp & 0x3Fu));
  return 4;
}

//
//
//

/**
 * @brief Checks whether a code point is a disallowed literal in KDL.
 *
 * @details Covers C0 controls except tab and newline controls, DEL, bidi
 * controls, and the byte order mark. Surrogates cannot be decoded as scalars.
 *
 * @param cp The code point to test.
 *
 * @return `true` when the code point must not appear literally.
 */
static b32 kdl_is_disallowed(u32 cp) {
  if (cp <= 0x08u)
    return true;

  if (cp >= 0x0Eu && cp <= 0x1Fu)
    return true;

  if (cp == 0x7Fu)
    return true;

  if ((cp >= 0x200Eu && cp <= 0x200Fu) || (cp >= 0x202Au && cp <= 0x202Eu) ||
      (cp >= 0x2066u && cp <= 0x2069u))
    return true;

  return cp == 0xFEFFu;
}

//
//
//

/**
 * @brief Checks whether a code point is KDL unicode-space.
 *
 * @param cp The code point to test.
 *
 * @return `true` when @c cp is non-newline unicode whitespace.
 */
static b32 kdl_is_unicode_space(u32 cp) {
  if (cp == 0x09u || cp == 0x20u || cp == 0xA0u || cp == 0x1680u)
    return true;

  if (cp >= 0x2000u && cp <= 0x200Au)
    return true;

  return cp == 0x202Fu || cp == 0x205Fu || cp == 0x3000u;
}

//
//
//

/**
 * @brief Checks whether a code point is a KDL newline.
 *
 * @details CRLF is handled at the byte scanner, not here.
 *
 * @param cp The code point to test.
 *
 * @return `true` when @c cp is a newline code point.
 */
static b32 kdl_is_newline_cp(u32 cp) {
  return cp == 0x0Au || cp == 0x0Bu || cp == 0x0Cu || cp == 0x0Du ||
         cp == 0x85u || cp == 0x2028u || cp == 0x2029u;
}

//
//
//

/**
 * @brief Checks whether a code point can appear in a KDL identifier.
 *
 * @pre @c cp must be a decoded literal code point from valid input.
 *
 * @param cp The code point to test.
 *
 * @return `true` when @c cp is an identifier character.
 */
static b32 kdl_is_ident_char(u32 cp) {
  if (kdl_is_unicode_space(cp) || kdl_is_newline_cp(cp) ||
      kdl_is_disallowed(cp))
    return false;

  switch (cp) {
  case '\\':
  case '/':
  case '(':
  case ')':
  case '{':
  case '}':
  case ';':
  case '[':
  case ']':
  case '"':
  case '#':
  case '=':
    return false;

  default:
    return true;
  }
}

//
//
//

/**
 * @brief Checks whether a code point is a literal string character.
 *
 * @details Excludes disallowed literal code points; quotes, backslashes, and
 * newlines are handled by the string scanners.
 *
 * @param cp The code point to test.
 *
 * @return `true` when @c cp is a literal string scalar.
 */
static b32 kdl_is_string_char(u32 cp) {
  if (kdl_is_disallowed(cp) || kdl_is_newline_cp(cp))
    return false;

  return true;
}

//
//
//

/**
 * @brief Records the first syntax error of a parser.
 *
 * @details Computes the one-based line and byte column once, using KDL's full
 * newline set with CRLF treated as one newline.
 *
 * @pre @c p must be valid and cannot be `null`.
 *
 * @param p The parser state.
 * @param message The static ASCII error message.
 * @param offset The failing byte offset.
 *
 * @return Always `false`.
 */
static b32 kdl_fail(kdl_parser_t *p, const cstr *message, u64 offset) {
  if (p->failed)
    return false;

  p->failed = true;
  p->message = message;
  if (offset > p->len)
    offset = p->len;

  p->err_offset = offset;
  u64 i = 0;
  u64 line = 1;
  u64 column = 1;
  if (offset >= 3u && p->len >= 3u && p->base[0] == 0xEFu &&
      p->base[1] == 0xBBu && p->base[2] == 0xBFu)
    i = 3u;

  while (i < offset) {
    u8 ch = p->base[i];
    u64 adv = 1;
    if (ch == '\r') {
      line++;
      column = 1;
      adv = (i + 1u < offset && p->base[i + 1u] == '\n') ? 2u : 1u;
    } else if (ch == '\n' || ch == 0x0Bu || ch == 0x0Cu) {
      line++;
      column = 1;
    } else if (ch == 0xC2u && i + 1u < p->len && p->base[i + 1u] == 0x85u) {
      line++;
      column = 1;
      adv = 2;
    } else if (ch == 0xE2u && i + 2u < p->len && p->base[i + 1u] == 0x80u &&
               (p->base[i + 2u] == 0xA8u || p->base[i + 2u] == 0xA9u)) {
      line++;
      column = 1;
      adv = 3;
    } else
      column++;

    i += adv;
  }

  p->err_line = (u32)line;
  p->err_column = (u32)column;
  return false;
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
static void kdl_clear_error(kdl_error_t *err) {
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
 * @brief Copies a parser's recorded failure into an error structure.
 *
 * @pre @c p must be valid and cannot be `null`.
 *
 * @param p The parser state.
 * @param err Optional destination, or `null`.
 */
static void kdl_set_error(const kdl_parser_t *p, kdl_error_t *err) {
  if (err == null)
    return;

  err->message = p->message;
  err->offset = p->err_offset;
  err->line = p->err_line;
  err->column = p->err_column;
}

//
//
//

/**
 * @brief Decodes one literal code point at a parser offset.
 *
 * @details Rejects invalid UTF-8 and disallowed literal code points.
 *
 * @pre
 * - @c p must be valid and cannot be `null`.
 * - @c pos must not exceed @c p->len.
 * - @c out cannot be `null`.
 *
 * @param p The parser state.
 * @param pos The byte offset to decode.
 * @param out Receives the code point.
 * @param bytes Receives the byte length.
 *
 * @return `true` on success, or `false` with the parser error set.
 */
static b32 kdl_decode_literal(kdl_parser_t *p, u64 pos, u32 *out, u64 *bytes) {
  if (pos >= p->len)
    return kdl_fail(p, "unexpected end of input", pos);

  u64 n = kdl_utf8_decode(p->base + pos, p->len - pos, out);
  if (n == 0)
    return kdl_fail(p, "invalid UTF-8", pos);

  if (kdl_is_disallowed(*out))
    return kdl_fail(p, "disallowed literal code point", pos);

  *bytes = n;
  return true;
}

//
//
//

/**
 * @brief Returns the length of a newline sequence at an offset.
 *
 * @details Recognizes CRLF, CR, LF, NEL, VT, FF, LS, and PS. Returns zero when
 * no newline starts at @c pos; invalid or disallowed bytes are left to the
 * caller's literal decoder.
 *
 * @pre
 * - @c p must be valid and cannot be `null`.
 * - @c pos must not exceed @c p->len.
 *
 * @param p The parser state.
 * @param pos The byte offset to inspect.
 *
 * @return The newline byte length, or `0` when not a newline.
 */
static u64 kdl_newline_len(const kdl_parser_t *p, u64 pos) {
  if (pos >= p->len)
    return 0;

  u8 c = p->base[pos];
  if (c == '\r')
    return (pos + 1u < p->len && p->base[pos + 1u] == '\n') ? 2u : 1u;

  if (c == '\n' || c == 0x0Bu || c == 0x0Cu)
    return 1;

  if (c == 0xC2u && pos + 1u < p->len && p->base[pos + 1u] == 0x85u)
    return 2;

  if (c == 0xE2u && pos + 2u < p->len && p->base[pos + 1u] == 0x80u &&
      (p->base[pos + 2u] == 0xA8u || p->base[pos + 2u] == 0xA9u))
    return 3;

  return 0;
}

//
//
//

/**
 * @brief Consumes one literal unicode-space code point if present.
 *
 * @pre @c p must be valid and cannot be `null`.
 *
 * @param p The parser state.
 * @param consumed Receives whether a space code point was consumed.
 *
 * @return `true` on success, or `false` with the parser error set.
 */
static b32 kdl_take_space(kdl_parser_t *p, b32 *consumed) {
  *consumed = false;
  if (p->pos >= p->len)
    return true;

  u8 c = p->base[p->pos];
  if (c < 0x80u) {
    if (kdl_ascii_flags[c] & KDL_ASCII_SPACE) {
      p->pos++;
      *consumed = true;
    }

    return true;
  }

  u32 cp = 0;
  u64 n = 0;
  if (!kdl_decode_literal(p, p->pos, &cp, &n))
    return false;

  if (kdl_is_unicode_space(cp)) {
    p->pos += n;
    *consumed = true;
  }

  return true;
}

//
//
//

/**
 * @brief Consumes one newline sequence if present.
 *
 * @pre @c p must be valid and cannot be `null`.
 *
 * @param p The parser state.
 * @param consumed Receives whether a newline was consumed.
 *
 * @return `true` on success, or `false` with the parser error set.
 */
static b32 kdl_take_newline(kdl_parser_t *p, b32 *consumed) {
  u64 n = kdl_newline_len(p, p->pos);
  if (n > 0) {
    p->pos += n;
    *consumed = true;
  } else
    *consumed = false;

  return true;
}

//
//
//

/**
 * @brief Skips a nested block comment.
 *
 * @details Rejects invalid UTF-8, disallowed literal code points, and an
 * unterminated comment. The parser must be positioned at an opening block
 * comment delimiter.
 *
 * @pre
 * - @c p must be valid and cannot be `null`.
 * - @c p->pos must point at an opening block comment delimiter.
 *
 * @param p The parser state.
 *
 * @return `true` on success, or `false` with the parser error set.
 */
static b32 kdl_skip_block_comment(kdl_parser_t *p) {
  u64 start = p->pos;
  p->pos += 2u;
  u64 depth = 1;
  while (depth > 0) {
    if (p->pos >= p->len)
      return kdl_fail(p, "unterminated block comment", start);

    u8 c = p->base[p->pos];
    if (c == '/' && p->pos + 1u < p->len && p->base[p->pos + 1u] == '*') {
      depth++;
      p->pos += 2u;
      continue;
    }

    if (c == '*' && p->pos + 1u < p->len && p->base[p->pos + 1u] == '/') {
      depth--;
      p->pos += 2u;
      continue;
    }

    u32 cp = 0;
    u64 n = 0;
    if (!kdl_decode_literal(p, p->pos, &cp, &n))
      return false;

    p->pos += n;
  }

  return true;
}

//
//
//

/**
 * @brief Skips a single-line comment through its newline or EOF.
 *
 * @details The parser must be positioned at `//`. The trailing newline, when
 * present, is consumed as part of the comment.
 *
 * @pre
 * - @c p must be valid and cannot be `null`.
 * - @c p->pos must point at `//`.
 *
 * @param p The parser state.
 *
 * @return `true` on success, or `false` with the parser error set.
 */
static b32 kdl_skip_line_comment(kdl_parser_t *p) {
  p->pos += 2u;
  while (p->pos < p->len) {
    u64 nl = kdl_newline_len(p, p->pos);
    if (nl > 0) {
      p->pos += nl;
      return true;
    }

    u32 cp = 0;
    u64 n = 0;
    if (!kdl_decode_literal(p, p->pos, &cp, &n))
      return false;

    p->pos += n;
  }

  return true;
}

//
//
//

/**
 * @brief Skips a KDL line continuation.
 *
 * @details Starts at a backslash. Consumes surrounding whitespace, then one
 * line comment, newline, or EOF as required by the grammar.
 *
 * @pre
 * - @c p must be valid and cannot be `null`.
 * - @c p->pos must point at `\\`.
 *
 * @param p The parser state.
 *
 * @return `true` on success, or `false` with the parser error set.
 */
static b32 kdl_skip_escline(kdl_parser_t *p) {
  u64 start = p->pos;
  p->pos++;
  b32 any = false;
  while (p->pos < p->len) {
    u8 c = p->base[p->pos];
    if (c == '/' && p->pos + 1u < p->len && p->base[p->pos + 1u] == '*') {
      if (!kdl_skip_block_comment(p))
        return false;

      any = true;
      continue;
    }

    b32 space = false;
    if (!kdl_take_space(p, &space))
      return false;

    if (space) {
      any = true;
      continue;
    }

    break;
  }

  (void)any;
  if (p->pos >= p->len)
    return true;

  if (p->base[p->pos] == '/' && p->pos + 1u < p->len &&
      p->base[p->pos + 1u] == '/')
    return kdl_skip_line_comment(p);

  b32 nl = false;
  if (!kdl_take_newline(p, &nl))
    return false;

  if (!nl)
    return kdl_fail(p, "invalid line continuation", start);

  return true;
}

//
//
//

/**
 * @brief Skips zero or more inline node-space items.
 *
 * @details Handles unicode-space, block comments, and line continuations, but
 * never a literal newline or a line comment.
 *
 * @pre
 * - @c p must be valid and cannot be `null`.
 * - @c any may be `null`.
 *
 * @param p The parser state.
 * @param any Receives whether at least one item was consumed, or `null`.
 *
 * @return `true` on success, or `false` with the parser error set.
 */
static b32 kdl_skip_node_space(kdl_parser_t *p, b32 *any) {
  b32 used = false;
  for (;;) {
    if (p->pos >= p->len)
      break;

    u8 c = p->base[p->pos];
    if (c == '\\') {
      if (!kdl_skip_escline(p))
        return false;

      used = true;
      continue;
    }

    if (c == '/' && p->pos + 1u < p->len && p->base[p->pos + 1u] == '*') {
      if (!kdl_skip_block_comment(p))
        return false;

      used = true;
      continue;
    }

    b32 space = false;
    if (!kdl_take_space(p, &space))
      return false;

    if (!space)
      break;

    used = true;
  }

  if (any != null)
    *any = used;

  return true;
}

//
//
//

/**
 * @brief Skips zero or more line-space items between nodes.
 *
 * @details Handles node-space, newlines, and single-line comments.
 *
 * @pre @c p must be valid and cannot be `null`.
 *
 * @param p The parser state.
 *
 * @return `true` on success, or `false` with the parser error set.
 */
static b32 kdl_skip_line_space(kdl_parser_t *p) {
  for (;;) {
    if (p->pos >= p->len)
      return true;

    u8 c = p->base[p->pos];
    if (c == '\\') {
      if (!kdl_skip_escline(p))
        return false;

      continue;
    }

    if (c == '/' && p->pos + 1u < p->len) {
      u8 next = p->base[p->pos + 1u];
      if (next == '*') {
        if (!kdl_skip_block_comment(p))
          return false;

        continue;
      }

      if (next == '/') {
        if (!kdl_skip_line_comment(p))
          return false;

        continue;
      }
    }

    b32 nl = false;
    if (!kdl_take_newline(p, &nl))
      return false;

    if (nl)
      continue;

    b32 space = false;
    if (!kdl_take_space(p, &space))
      return false;

    if (!space)
      return true;
  }
}

//
//
//

/**
 * @brief Copies bytes into a buffer, growing it when needed.
 *
 * @pre
 * - @c buf and @c arena must be valid and cannot be `null`.
 * - @c bytes may be `null` only when @c len is `0`.
 *
 * @param buf The buffer to append to.
 * @param bytes The bytes to copy.
 * @param len The number of bytes to copy.
 *
 * @return `true` on success.
 */
static b32 kdl_buf_append(kdl_buffer_t *buf, const u8 *bytes, u64 len) {
  if (len == 0)
    return true;

  u64 need = buf->len + len;
  if (need > buf->cap) {
    u64 cap = buf->cap > 0 ? buf->cap : KDL_LOCAL_STRING;
    while (cap < need) {
      if (cap > UINT64_MAX / 2u) {
        cap = need;
        break;
      }

      cap *= 2u;
    }

    u8 *next = arena_alloc(buf->arena, u8, cap + 1u);
    if (buf->len > 0)
      memcpy(next, buf->base, buf->len);

    buf->base = next;
    buf->cap = cap;
  }

  memcpy(buf->base + buf->len, bytes, len);
  buf->len += len;
  return true;
}

//
//
//

/**
 * @brief Appends one byte to a buffer.
 *
 * @pre @c buf must be valid and cannot be `null`.
 *
 * @param buf The buffer to append to.
 * @param byte The byte to append.
 *
 * @return `true` on success.
 */
static b32 kdl_buf_byte(kdl_buffer_t *buf, u8 byte) {
  return kdl_buf_append(buf, &byte, 1u);
}

//
//
//

/**
 * @brief Initializes a buffer over optional local storage.
 *
 * @pre
 * - @c buf must be valid and cannot be `null`.
 * - @c arena must be valid and cannot be `null`.
 * - @c local may be `null` only when @c local_cap is `0`.
 *
 * @param buf The buffer to initialize.
 * @param arena The arena used when growth is needed.
 * @param local Optional stack storage.
 * @param local_cap The size of @c local in bytes.
 */
static void kdl_buf_init(kdl_buffer_t *buf, arena_t *arena, u8 *local,
                         u64 local_cap) {
  buf->base = local;
  buf->len = 0;
  buf->cap = local_cap;
  buf->arena = arena;
}

/**
 * @brief Finishes a buffer as a decoded string with a spare NUL byte.
 *
 * @pre
 * - @c buf must be valid and cannot be `null`.
 * - @c out cannot be `null`.
 *
 * @param buf The buffer holding the decoded bytes.
 * @param out Receives the string header.
 *
 * @return `true` on success.
 */
static b32 kdl_buf_string(kdl_buffer_t *buf, string *out) {
  if (buf->cap <= buf->len) {
    u64 cap = buf->cap > 0 ? buf->cap : KDL_LOCAL_STRING;
    while (cap <= buf->len)
      cap *= 2u;

    u8 *next = arena_alloc(buf->arena, u8, cap + 1u);
    if (buf->len > 0)
      memcpy(next, buf->base, buf->len);

    buf->base = next;
    buf->cap = cap;
  }

  buf->base[buf->len] = '\0';
  out->base = buf->base;
  out->len = buf->len;
  return true;
}

//
//
//

/**
 * @brief Maps one simple KDL escape letter to its output byte.
 *
 * @param c The letter after a backslash.
 * @param out Receives the escaped byte.
 *
 * @return `true` when @c c is a simple escape, otherwise `false`.
 */
static b32 kdl_simple_escape(u8 c, u8 *out) {
  switch (c) {
  case '"':
    *out = '"';
    return true;

  case '\\':
    *out = '\\';
    return true;

  case 'b':
    *out = 0x08u;
    return true;

  case 'f':
    *out = 0x0Cu;
    return true;

  case 'n':
    *out = '\n';
    return true;

  case 'r':
    *out = '\r';
    return true;

  case 't':
    *out = '\t';
    return true;

  case 's':
    *out = ' ';
    return true;

  default:
    return false;
  }
}

//
//
//

/**
 * @brief Converts one hexadecimal digit.
 *
 * @param c The byte to inspect.
 *
 * @return The digit value from 0 to 15, or `-1` when not hexadecimal.
 */
static i32 kdl_hex_value(u8 c) {
  if (c >= '0' && c <= '9')
    return (i32)(c - '0');

  if (c >= 'a' && c <= 'f')
    return (i32)(c - 'a') + 10;

  if (c >= 'A' && c <= 'F')
    return (i32)(c - 'A') + 10;

  return -1;
}

//
//
//

/**
 * @brief Parses a KDL `\u{...}` escape starting at the `u`.
 *
 * @details Accepts one to six hexadecimal digits for a Unicode scalar value
 * no larger than U+10FFFF, excluding surrogates.
 *
 * @pre @c p must be valid and cannot be `null` and @c u_pos must point at
 * `u`.
 *
 * @param p The parser state.
 * @param u_pos The offset of the `u`.
 * @param cp Receives the decoded code point.
 * @param after Receives the offset just past the closing `}`.
 *
 * @return `true` on success, or `false` with the parser error set.
 */
static b32 kdl_parse_u_escape(kdl_parser_t *p, u64 u_pos, u32 *cp, u64 *after) {
  u64 i = u_pos + 1u;
  if (i >= p->len || p->base[i] != '{')
    return kdl_fail(p, "invalid unicode escape", u_pos);

  i++;
  u64 digits = 0;
  u32 value = 0;
  while (i < p->len) {
    i32 d = kdl_hex_value(p->base[i]);
    if (d < 0)
      break;

    if (digits >= 6u)
      return kdl_fail(p, "invalid unicode escape", u_pos);

    value = (value << 4u) | (u32)d;
    digits++;
    i++;
  }

  if (digits == 0 || i >= p->len || p->base[i] != '}')
    return kdl_fail(p, "invalid unicode escape", u_pos);

  if (value > 0x10FFFFu || (value >= 0xD800u && value <= 0xDFFFu))
    return kdl_fail(p, "invalid unicode escape", u_pos);

  *cp = value;
  *after = i + 1u;
  return true;
}

//
//
//

/**
 * @brief Checks whether a byte span contains only unicode-space code points.
 *
 * @pre @c bytes must be valid and cannot be `null` when @c len is greater
 * than `0`.
 *
 * @param bytes The validated UTF-8 bytes to inspect.
 * @param len The number of bytes.
 *
 * @return `true` when every code point is unicode-space.
 */
static b32 kdl_span_is_spaces(const u8 *bytes, u64 len) {
  u64 i = 0;
  while (i < len) {
    u32 cp = 0;
    u64 n = kdl_utf8_decode(bytes + i, len - i, &cp);
    if (n == 0 || !kdl_is_unicode_space(cp))
      return false;

    i += n;
  }

  return true;
}

//
//
//

/**
 * @brief Parses a single-line quoted string.
 *
 * @details Validates escapes and copies to a buffer only when an escape is
 * present and a decoded value is requested. Plain strings borrow a slice of
 * the source.
 *
 * @pre @c p must be valid, cannot be `null`, and @c p->pos must point at the
 * opening quote.
 *
 * @param p The parser state.
 * @param out Optional decoded string, or `null` to validate only.
 *
 * @return `true` on success, or `false` with the parser error set.
 */
static b32 kdl_parse_single_quoted(kdl_parser_t *p, string *out) {
  u64 open = p->pos;
  p->pos++;
  u64 content = p->pos;
  b32 simple = true;
  b32 want = out != null;
  kdl_buffer_t buf;
  kdl_buf_init(&buf, p->scratch, null, 0);

  for (;;) {
    if (p->pos >= p->len)
      return kdl_fail(p, "unterminated string", open);

    u8 c = p->base[p->pos];
    if (c == '"') {
      u64 end = p->pos;
      p->pos++;
      if (!want) {
        if (out != null)
          *out = (string){0};

        return true;
      }

      if (simple) {
        out->base = (u8 *)(p->base + content);
        out->len = end - content;
        return true;
      }

      return kdl_buf_string(&buf, out);
    }

    if (c == '\\') {
      u64 esc = p->pos;
      if (want && simple) {
        kdl_buf_init(&buf, p->scratch, null, 0);
        if (esc > content)
          (void)kdl_buf_append(&buf, p->base + content, esc - content);

        simple = false;
      }

      p->pos++;
      if (p->pos >= p->len)
        return kdl_fail(p, "unterminated string", open);

      u64 nl = kdl_newline_len(p, p->pos);
      b32 ws = nl > 0;
      if (ws) {
        p->pos += nl;
        for (;;) {
          u64 next_nl = kdl_newline_len(p, p->pos);
          if (next_nl > 0) {
            p->pos += next_nl;
            continue;
          }

          b32 space = false;
          if (!kdl_take_space(p, &space))
            return false;

          if (!space)
            break;
        }

        continue;
      }

      b32 space = false;
      if (!kdl_take_space(p, &space))
        return false;

      if (space) {
        for (;;) {
          u64 next_nl = kdl_newline_len(p, p->pos);
          if (next_nl > 0) {
            p->pos += next_nl;
            continue;
          }

          b32 next_space = false;
          if (!kdl_take_space(p, &next_space))
            return false;

          if (!next_space)
            break;
        }

        continue;
      }

      u8 ch = p->base[p->pos];
      u8 decoded = 0;
      if (kdl_simple_escape(ch, &decoded)) {
        p->pos++;
        if (want)
          (void)kdl_buf_byte(&buf, decoded);

        continue;
      }

      if (ch == 'u') {
        u32 cp = 0;
        u64 after = 0;
        if (!kdl_parse_u_escape(p, p->pos, &cp, &after))
          return false;

        p->pos = after;
        if (want) {
          u8 enc[4];
          u64 n = kdl_utf8_encode(cp, enc);
          (void)kdl_buf_append(&buf, enc, n);
        }

        continue;
      }

      return kdl_fail(p, "invalid string escape", esc);
    }

    u64 nl = kdl_newline_len(p, p->pos);
    if (nl > 0)
      return kdl_fail(p, "newline in single-line string", p->pos);

    u32 cp = 0;
    u64 n = 0;
    if (!kdl_decode_literal(p, p->pos, &cp, &n))
      return false;

    if (!kdl_is_string_char(cp))
      return kdl_fail(p, "disallowed literal code point", p->pos);

    if (want && !simple)
      (void)kdl_buf_append(&buf, p->base + p->pos, n);

    p->pos += n;
  }
}

//
//
//

/**
 * @brief Parses a single-line raw string.
 *
 * @pre @c p must be valid, cannot be `null`, and @c p->pos must point at the
 * first leading hash. @c hashes must be greater than 0.
 *
 * @param p The parser state.
 * @param hashes The number of leading hashes.
 * @param out Optional decoded string, or `null` to validate only.
 *
 * @return `true` on success, or `false` with the parser error set.
 */
static b32 kdl_parse_single_raw(kdl_parser_t *p, u64 hashes, string *out) {
  u64 open = p->pos;
  p->pos += hashes;
  if (p->pos >= p->len || p->base[p->pos] != '"')
    return kdl_fail(p, "invalid raw string", open);

  p->pos++;
  u64 content = p->pos;
  for (;;) {
    if (p->pos >= p->len)
      return kdl_fail(p, "unterminated raw string", open);

    u64 nl = kdl_newline_len(p, p->pos);
    if (nl > 0)
      return kdl_fail(p, "newline in single-line raw string", p->pos);

    u8 c = p->base[p->pos];
    if (c == '"') {
      b32 closes = p->len - p->pos > hashes;
      for (u64 i = 1; closes && i <= hashes; i++)
        if (p->base[p->pos + i] != '#')
          closes = false;

      if (closes) {
        u64 end = p->pos;
        p->pos += hashes + 1u;
        if (out != null) {
          out->base = (u8 *)(p->base + content);
          out->len = end - content;
        }

        return true;
      }

      p->pos++;
      continue;
    }

    u32 cp = 0;
    u64 n = 0;
    if (!kdl_decode_literal(p, p->pos, &cp, &n))
      return false;

    if (!kdl_is_string_char(cp))
      return kdl_fail(p, "disallowed literal code point", p->pos);

    p->pos += n;
  }
}

//
//
//

/**
 * @brief Dedents and decodes a multiline string buffer in place.
 *
 * @details Strips the final line's whitespace prefix from every non-blank
 * line, turns whitespace-only lines empty, then decodes preserved backslash
 * escapes in place when @c escapes is true.
 *
 * @pre
 * - @c p must be valid and cannot be `null`.
 * - @c buf must be valid and cannot be `null`.
 * - @c prefix must point into @c buf or be `null` when @c prefix_len is `0`.
 *
 * @param p The parser state.
 * @param buf The buffer holding content after whitespace-escape resolution.
 * @param prefix The final line's whitespace prefix bytes.
 * @param prefix_len The prefix length in bytes.
 * @param open The opening delimiter offset for error reporting.
 * @param escapes Whether preserved raw escapes must be decoded.
 * @param out Optional decoded string, or `null` to validate only.
 *
 * @return `true` on success, or `false` with the parser error set.
 */
static b32 kdl_finish_multiline(kdl_parser_t *p, kdl_buffer_t *buf,
                                const u8 *prefix, u64 prefix_len, u64 open,
                                b32 escapes, string *out) {
  u64 content_len = buf->len;
  u64 r = 0;
  u64 w = 0;
  while (r < content_len) {
    u64 line_start = r;
    u64 e = r;
    while (e < content_len && buf->base[e] != '\n')
      e++;

    u64 line_len = e - line_start;
    b32 blank = true;
    u64 i = line_start;
    while (i < e) {
      u32 cp = 0;
      u64 n = kdl_utf8_decode(buf->base + i, e - i, &cp);
      if (n == 0 || !kdl_is_unicode_space(cp)) {
        blank = false;
        break;
      }

      i += n;
    }

    if (!blank) {
      if (line_len < prefix_len ||
          memcmp(buf->base + line_start, prefix, prefix_len) != 0)
        return kdl_fail(p, "multiline string line has wrong indentation", open);

      u64 copy_start = line_start + prefix_len;
      u64 copy_len = e - copy_start;
      if (copy_len > 0) {
        memmove(buf->base + w, buf->base + copy_start, copy_len);
        w += copy_len;
      }
    }

    r = e;
    if (r < content_len) {
      buf->base[w++] = '\n';
      r++;
    }
  }

  buf->len = w;
  if (escapes) {
    r = 0;
    w = 0;
    while (r < buf->len) {
      if (buf->base[r] != '\\') {
        buf->base[w++] = buf->base[r++];
        continue;
      }

      u64 esc = r;
      if (r + 1u >= buf->len)
        return kdl_fail(p, "invalid string escape", open);

      u8 c = buf->base[r + 1u];
      u8 decoded = 0;
      if (kdl_simple_escape(c, &decoded)) {
        buf->base[w++] = decoded;
        r += 2u;
        continue;
      }

      if (c == 'u') {
        u64 i = r + 2u;
        if (i >= buf->len || buf->base[i] != '{')
          return kdl_fail(p, "invalid unicode escape", esc);

        i++;
        u64 digits = 0;
        u32 cp = 0;
        while (i < buf->len) {
          i32 d = kdl_hex_value(buf->base[i]);
          if (d < 0)
            break;

          if (digits >= 6u)
            return kdl_fail(p, "invalid unicode escape", esc);

          cp = (cp << 4u) | (u32)d;
          digits++;
          i++;
        }

        if (digits == 0 || i >= buf->len || buf->base[i] != '}' ||
            cp > 0x10FFFFu || (cp >= 0xD800u && cp <= 0xDFFFu))
          return kdl_fail(p, "invalid unicode escape", esc);

        u8 enc[4];
        u64 n = kdl_utf8_encode(cp, enc);
        memcpy(buf->base + w, enc, n);
        w += n;
        r = i + 1u;
        continue;
      }

      return kdl_fail(p, "invalid string escape", open);
    }

    buf->len = w;
  }

  if (out != null)
    return kdl_buf_string(buf, out);

  if (buf->cap > buf->len)
    buf->base[buf->len] = '\0';

  return true;
}

//
//
//

/**
 * @brief Parses a multiline quoted string.
 *
 * @pre @c p must be valid, cannot be `null`, and @c p->pos must point at the
 * opening `"""`.
 *
 * @param p The parser state.
 * @param out Optional decoded string, or `null` to validate only.
 *
 * @return `true` on success, or `false` with the parser error set.
 */
static b32 kdl_parse_multiline_quoted(kdl_parser_t *p, string *out) {
  u64 open = p->pos;
  if (p->len - p->pos < 3u || p->base[p->pos] != '"' ||
      p->base[p->pos + 1u] != '"' || p->base[p->pos + 2u] != '"')
    return kdl_fail(p, "invalid multiline string", open);

  p->pos += 3u;
  u64 nl = kdl_newline_len(p, p->pos);
  if (nl == 0)
    return kdl_fail(p, "multiline string must start with a newline", open);

  p->pos += nl;
  u8 local[KDL_LOCAL_STRING];
  arena_t *arena =
      out != null ? p->scratch : (p->validate_only ? p->arena : p->scratch);
  kdl_buffer_t buf;
  if (out != null)
    kdl_buf_init(&buf, arena, null, 0);
  else
    kdl_buf_init(&buf, arena, local, sizeof local);

  u64 line_start = 0;
  for (;;) {
    if (p->pos >= p->len)
      return kdl_fail(p, "unterminated multiline string", open);

    u64 next_nl = kdl_newline_len(p, p->pos);
    if (next_nl > 0) {
      p->pos += next_nl;
      (void)kdl_buf_byte(&buf, '\n');
      line_start = buf.len;
      continue;
    }

    u8 c = p->base[p->pos];
    if (c == '"') {
      if (p->len - p->pos >= 3u && p->base[p->pos + 1u] == '"' &&
          p->base[p->pos + 2u] == '"') {
        u64 final_len = buf.len - line_start;
        const u8 *prefix = buf.base + line_start;
        if (!kdl_span_is_spaces(prefix, final_len))
          return kdl_fail(p, "closing quotes must be on a whitespace-only line",
                          p->pos);

        buf.len = line_start > 0 ? line_start - 1u : 0;
        p->pos += 3u;
        return kdl_finish_multiline(p, &buf, prefix, final_len, open, true,
                                    out);
      }

      (void)kdl_buf_byte(&buf, c);
      p->pos++;
      continue;
    }

    if (c == '\\') {
      u64 esc = p->pos;
      p->pos++;
      if (p->pos >= p->len)
        return kdl_fail(p, "unterminated multiline string", open);

      b32 ws = false;
      for (;;) {
        u64 wnl = kdl_newline_len(p, p->pos);
        if (wnl > 0) {
          p->pos += wnl;
          ws = true;
          continue;
        }

        b32 space = false;
        if (!kdl_take_space(p, &space))
          return false;

        if (!space)
          break;

        ws = true;
      }

      if (ws)
        continue;

      c = p->base[p->pos];
      u8 decoded = 0;
      if (kdl_simple_escape(c, &decoded)) {
        p->pos++;
        (void)kdl_buf_append(&buf, p->base + esc, p->pos - esc);
        continue;
      }

      if (c == 'u') {
        u32 cp = 0;
        u64 after = 0;
        if (!kdl_parse_u_escape(p, p->pos, &cp, &after))
          return false;

        p->pos = after;
        (void)kdl_buf_append(&buf, p->base + esc, p->pos - esc);
        continue;
      }

      return kdl_fail(p, "invalid string escape", esc);
    }

    u32 cp = 0;
    u64 n = 0;
    if (!kdl_decode_literal(p, p->pos, &cp, &n))
      return false;

    if (!kdl_is_string_char(cp))
      return kdl_fail(p, "disallowed literal code point", p->pos);

    (void)kdl_buf_append(&buf, p->base + p->pos, n);
    p->pos += n;
  }
}

//
//
//

/**
 * @brief Parses a multiline raw string.
 *
 * @pre @c p must be valid, cannot be `null`, and @c p->pos must point at the
 * first leading hash. @c hashes must be greater than 0.
 *
 * @param p The parser state.
 * @param hashes The number of leading hashes.
 * @param out Optional decoded string, or `null` to validate only.
 *
 * @return `true` on success, or `false` with the parser error set.
 */
static b32 kdl_parse_multiline_raw(kdl_parser_t *p, u64 hashes, string *out) {
  u64 open = p->pos;
  if (p->len - p->pos < hashes + 3u)
    return kdl_fail(p, "invalid multiline raw string", open);

  for (u64 i = 0; i < hashes; i++)
    if (p->base[p->pos + i] != '#')
      return kdl_fail(p, "invalid multiline raw string", open);

  u64 q = p->pos + hashes;
  if (p->base[q] != '"' || p->base[q + 1u] != '"' || p->base[q + 2u] != '"')
    return kdl_fail(p, "invalid multiline raw string", open);

  p->pos = q + 3u;
  u64 nl = kdl_newline_len(p, p->pos);
  if (nl == 0)
    return kdl_fail(p, "multiline raw string must start with a newline", open);

  p->pos += nl;
  u8 local[KDL_LOCAL_STRING];
  arena_t *arena =
      out != null ? p->scratch : (p->validate_only ? p->arena : p->scratch);
  kdl_buffer_t buf;
  if (out != null)
    kdl_buf_init(&buf, arena, null, 0);
  else
    kdl_buf_init(&buf, arena, local, sizeof local);

  u64 line_start = 0;
  for (;;) {
    if (p->pos >= p->len)
      return kdl_fail(p, "unterminated multiline raw string", open);

    u64 next_nl = kdl_newline_len(p, p->pos);
    if (next_nl > 0) {
      p->pos += next_nl;
      (void)kdl_buf_byte(&buf, '\n');
      line_start = buf.len;
      continue;
    }

    if (p->base[p->pos] == '"') {
      b32 closes = p->len - p->pos > hashes + 3u;
      if (p->len - p->pos >= hashes + 3u && p->base[p->pos + 1u] == '"' &&
          p->base[p->pos + 2u] == '"')
        closes = true;
      else
        closes = false;

      for (u64 i = 0; closes && i < hashes; i++)
        if (p->base[p->pos + 3u + i] != '#')
          closes = false;

      if (closes) {
        u64 final_len = buf.len - line_start;
        const u8 *prefix = buf.base + line_start;
        if (!kdl_span_is_spaces(prefix, final_len))
          return kdl_fail(p, "closing quotes must be on a whitespace-only line",
                          p->pos);

        buf.len = line_start > 0 ? line_start - 1u : 0;
        p->pos += 3u + hashes;
        return kdl_finish_multiline(p, &buf, prefix, final_len, open, false,
                                    out);
      }

      (void)kdl_buf_byte(&buf, '"');
      p->pos++;
      continue;
    }

    u32 cp = 0;
    u64 n = 0;
    if (!kdl_decode_literal(p, p->pos, &cp, &n))
      return false;

    if (!kdl_is_string_char(cp))
      return kdl_fail(p, "disallowed literal code point", p->pos);

    (void)kdl_buf_append(&buf, p->base + p->pos, n);
    p->pos += n;
  }
}

//
//
//

/**
 * @brief Counts leading hashes of a raw string at an offset.
 *
 * @pre @c base cannot be `null` when @c len is greater than `0`.
 *
 * @param base The input bytes.
 * @param len The input length.
 * @param pos The starting offset.
 *
 * @return The number of consecutive `#` bytes.
 */
static u64 kdl_hash_count(const u8 *base, u64 len, u64 pos) {
  u64 n = 0;
  while (pos + n < len && base[pos + n] == '#')
    n++;

  return n;
}

/**
 * @brief Checks whether a byte is an ASCII decimal digit.
 *
 * @param c The byte to inspect.
 *
 * @return `true` when @c c is `0` through `9`.
 */
static KDL_FORCE_INLINE b32 kdl_is_digit(u8 c) { return c >= '0' && c <= '9'; }

//
//
//

/**
 * @brief Converts a KDL real token using a short exact fast path.
 *
 * @details Handles at most 15 significant digits and exponents from -22 to
 * 22 with one correctly rounded operation. Returns `false` for other tokens
 * so the caller can fall back to `strtod()`.
 *
 * @param bytes The underscore-free token bytes.
 * @param len The token length.
 * @param out Receives the converted value.
 *
 * @return `true` when the fast path handled the token, otherwise `false`.
 */
static b32 kdl_parse_real_fast(const u8 *bytes, u64 len, f64 *out) {
  static const f64 pow10[23] = {
      1e0,  1e1,  1e2,  1e3,  1e4,  1e5,  1e6,  1e7,  1e8,  1e9,  1e10, 1e11,
      1e12, 1e13, 1e14, 1e15, 1e16, 1e17, 1e18, 1e19, 1e20, 1e21, 1e22,
  };

  u64 i = 0;
  b32 negative = false;
  if (i < len && (bytes[i] == '-' || bytes[i] == '+')) {
    negative = bytes[i] == '-';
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

    if (!kdl_is_digit(c))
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
      if (!kdl_is_digit(c))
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
 * @brief Converts a validated decimal real token to a double.
 *
 * @details Copies the token without underscores into a small stack buffer,
 * uses the fast path when possible, and falls back to `strtod()`. Reports
 * whether a finite result was produced.
 *
 * @pre
 * - @c bytes must be valid and cannot be `null`.
 * - @c len must be less than `KDL_MAX_NUMBER`.
 * - @c out and @c finite cannot be `null`.
 *
 * @param bytes The raw token bytes.
 * @param len The token length.
 * @param out Receives the converted double.
 * @param finite Receives whether the result is finite.
 *
 * @return `true` when the token converted, or `false` on a bad token.
 */
static b32 kdl_convert_real(const u8 *bytes, u64 len, f64 *out, b32 *finite) {
  cstr buf[KDL_MAX_NUMBER];
  u64 o = 0;
  for (u64 i = 0; i < len; i++) {
    if (bytes[i] == '_')
      continue;

    buf[o++] = (cstr)bytes[i];
  }

  buf[o] = '\0';
  *finite = true;
  if (kdl_parse_real_fast((const u8 *)buf, o, out))
    return true;

  cstr *parsed_end = null;
  f64 value = strtod(buf, &parsed_end);
  if (parsed_end != buf + o)
    return false;

  if (!(value <= DBL_MAX && value >= -DBL_MAX)) {
    *finite = false;
    return true;
  }

  *out = value;
  return true;
}

//
//
//

/**
 * @brief Parses one KDL number token from a byte buffer.
 *
 * @details Consumes the longest token starting at @c start, validates its
 * grammar, enforces the numeric token length cap, and classifies it as
 * \ref KDL_VALUE_INT, \ref KDL_VALUE_UINT, \ref KDL_VALUE_REAL, or
 * \ref KDL_VALUE_BIG. Keyword numbers are preserved as BIG tokens.
 *
 * @pre
 * - @c base cannot be `null` when @c len is greater than `0`.
 * - @c start must not exceed @c len.
 * - @c out, @c end_out, @c msg, and @c err_at cannot be `null`.
 *
 * @param base The bytes to scan.
 * @param len The number of bytes.
 * @param start The token start offset.
 * @param out Receives the parsed value.
 * @param end_out Receives the one-past-end offset.
 * @param msg Receives a static error message on failure.
 * @param err_at Receives the error offset on failure.
 *
 * @return `true` on success, or `false` with @c msg and @c err_at set.
 */
static b32 kdl_number_parse(const u8 *base, u64 len, u64 start,
                            kdl_value_t *out, u64 *end_out, const cstr **msg,
                            u64 *err_at) {
  *out = (kdl_value_t){0};
  u64 i = start;
  if (i >= len) {
    *msg = "expected number";
    *err_at = i;
    return false;
  }

  if (base[i] == '#') {
    const cstr *kw = null;
    u64 kw_len = 0;
    if (len - i >= 4u && memcmp(base + i, "#inf", 4u) == 0) {
      kw = "#inf";
      kw_len = 4u;
    } else if (len - i >= 5u && memcmp(base + i, "#-inf", 5u) == 0) {
      kw = "#-inf";
      kw_len = 5u;
    } else if (len - i >= 4u && memcmp(base + i, "#nan", 4u) == 0) {
      kw = "#nan";
      kw_len = 4u;
    }

    (void)kw;
    if (kw_len == 0) {
      *msg = "invalid keyword number";
      *err_at = i;
      return false;
    }

    out->type = KDL_VALUE_BIG;
    out->as.text = (string){.base = (u8 *)(base + i), .len = kw_len};
    *end_out = i + kw_len;
    return true;
  }

  b32 negative = false;
  if (base[i] == '+' || base[i] == '-') {
    negative = base[i] == '-';
    i++;

    if (i >= len) {
      *msg = "invalid number";
      *err_at = start;
      return false;
    }
  }

  u64 digits_start = i;
  u32 radix = 10;
  b32 prefixed = false;
  if (base[i] == '0' && i + 1u < len &&
      (base[i + 1u] == 'x' || base[i + 1u] == 'o' || base[i + 1u] == 'b')) {
    prefixed = true;
    u8 p = base[i + 1u];
    radix = p == 'x' ? 16u : (p == 'o' ? 8u : 2u);
    i += 2u;
    digits_start = i;
    if (i >= len) {
      *msg = "invalid number";
      *err_at = start;
      return false;
    }

    i32 dv = base[i] < 0x80u ? kdl_hex_value(base[i]) : -1;
    b32 first_ok = dv >= 0 && (u32)dv < radix;
    if (!first_ok) {
      *msg = "invalid number";
      *err_at = i;
      return false;
    }

    i++;
    while (i < len) {
      u8 c = base[i];
      if (c == '_') {
        i++;
        continue;
      }

      dv = c < 0x80u ? kdl_hex_value(c) : -1;
      if (dv < 0 || (u32)dv >= radix)
        break;

      i++;
    }
  } else {
    if (!kdl_is_digit(base[i])) {
      *msg = "invalid number";
      *err_at = i;
      return false;
    }

    i++;
    while (i < len && (kdl_is_digit(base[i]) || base[i] == '_'))
      i++;

    if (i < len && base[i] == '.') {
      i++;
      if (i >= len || !kdl_is_digit(base[i])) {
        *msg = "expected digit after decimal point";
        *err_at = i;
        return false;
      }

      i++;
      while (i < len && (kdl_is_digit(base[i]) || base[i] == '_'))
        i++;
    }

    if (i < len && (base[i] == 'e' || base[i] == 'E')) {
      i++;
      if (i < len && (base[i] == '+' || base[i] == '-'))
        i++;

      if (i >= len || !kdl_is_digit(base[i])) {
        *msg = "expected digit in exponent";
        *err_at = i;
        return false;
      }

      i++;
      while (i < len && (kdl_is_digit(base[i]) || base[i] == '_'))
        i++;
    }
  }

  u64 end = i;
  if (end - start >= KDL_MAX_NUMBER) {
    *msg = "number is too long";
    *err_at = start;
    return false;
  }

  b32 is_real = false;
  if (!prefixed)
    for (u64 j = digits_start; j < end; j++)
      if (base[j] == '.' || base[j] == 'e' || base[j] == 'E') {
        is_real = true;
        break;
      }

  if (!is_real) {
    u64 mag = 0;
    b32 overflow = false;
    for (u64 j = digits_start; j < end; j++) {
      u8 c = base[j];
      if (c == '_')
        continue;

      u32 d = c >= '0' && c <= '9'
                  ? (u32)(c - '0')
                  : (c >= 'a' && c <= 'f' ? (u32)(c - 'a') + 10u
                                          : (u32)(c - 'A') + 10u);
      if (mag > (UINT64_MAX - d) / radix)
        overflow = true;
      else
        mag = mag * radix + d;
    }

    if (!overflow) {
      if (negative) {
        if (mag <= (u64)INT64_MAX) {
          out->type = KDL_VALUE_INT;
          out->as.integer = -(i64)mag;
          *end_out = end;
          return true;
        }

        if (mag == (u64)INT64_MAX + 1u) {
          out->type = KDL_VALUE_INT;
          out->as.integer = INT64_MIN;
          *end_out = end;
          return true;
        }
      } else if (mag <= (u64)INT64_MAX) {
        out->type = KDL_VALUE_INT;
        out->as.integer = (i64)mag;
        *end_out = end;
        return true;
      } else {
        out->type = KDL_VALUE_UINT;
        out->as.unsigned_integer = mag;
        *end_out = end;
        return true;
      }
    }

    out->type = KDL_VALUE_BIG;
    out->as.text = (string){.base = (u8 *)(base + start), .len = end - start};
    *end_out = end;
    return true;
  }

  f64 value = 0.0;
  b32 finite = true;
  if (!kdl_convert_real(base + start, end - start, &value, &finite)) {
    *msg = "invalid number";
    *err_at = start;
    return false;
  }

  if (finite) {
    out->type = KDL_VALUE_REAL;
    out->as.real = value;
    *end_out = end;
    return true;
  }

  out->type = KDL_VALUE_BIG;
  out->as.text = (string){.base = (u8 *)(base + start), .len = end - start};
  *end_out = end;
  return true;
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
static inline u32 kdl_u64_digits(u64 value) {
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
static KDL_FORCE_INLINE kdl_diy_fp_t kdl_diy_fp_from_double(f64 value) {
  union {
    f64 d;
    u64 u;
  } bits = {.d = value};

  u32 biased = (u32)((bits.u >> 52) & 0x7FFu);
  u64 significand = bits.u & UINT64_C(0x000FFFFFFFFFFFFF);
  if (biased != 0)
    return (kdl_diy_fp_t){significand + (UINT64_C(1) << 52),
                          (i32)biased - 1075};

  return (kdl_diy_fp_t){significand, -1074};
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
static kdl_diy_fp_t kdl_diy_fp_mul(kdl_diy_fp_t a, kdl_diy_fp_t b) {
#if defined(__SIZEOF_INT128__)
  __extension__ typedef unsigned __int128 kdl_u128_t;
  kdl_u128_t p = (kdl_u128_t)a.f * (kdl_u128_t)b.f;
  u64 high = (u64)(p >> 64);
  u64 low = (u64)p;
  if (low & (UINT64_C(1) << 63))
    high++;

  return (kdl_diy_fp_t){high, a.e + b.e + 64};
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

  return (kdl_diy_fp_t){ahbh + (ahbl >> 32) + (albh >> 32) + (mid >> 32),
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
static kdl_diy_fp_t kdl_diy_fp_normalize(kdl_diy_fp_t value) {
#if defined(_MSC_VER)
  unsigned long index;
  _BitScanReverse64(&index, value.f);
  i32 shift = 63 - (i32)index;
#else
  i32 shift = __builtin_clzll(value.f);
#endif
  return (kdl_diy_fp_t){value.f << shift, value.e - shift};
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
static KDL_FORCE_INLINE void kdl_diy_fp_boundaries(kdl_diy_fp_t value,
                                                   kdl_diy_fp_t *minus,
                                                   kdl_diy_fp_t *plus) {
  kdl_diy_fp_t pl =
      kdl_diy_fp_normalize((kdl_diy_fp_t){(value.f << 1) + 1, value.e - 1});
  kdl_diy_fp_t mi = value.f == (UINT64_C(1) << 52)
                        ? (kdl_diy_fp_t){(value.f << 2) - 1, value.e - 2}
                        : (kdl_diy_fp_t){(value.f << 1) - 1, value.e - 1};
  mi = kdl_diy_fp_normalize(mi);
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
static KDL_FORCE_INLINE kdl_diy_fp_t
kdl_get_cached_power(i32 e, i32 *decimal_exponent) {
  f64 dk = (-61 - e) * 0.30102999566398114 + 347.0;
  i32 k = (i32)dk;
  if (dk - k > 0.0)
    k++;

  u32 index = (u32)((k >> 3) + 1);
  *decimal_exponent = -(-348 + (i32)(index << 3));
  return (kdl_diy_fp_t){kdl_cached_f[index], kdl_cached_e[index]};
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
static KDL_FORCE_INLINE void kdl_grisu_round(cstr *buffer, i32 len, u64 delta,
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
static u32 kdl_count_digits(u32 n) {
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
static KDL_FORCE_INLINE void kdl_digit_gen(kdl_diy_fp_t W, kdl_diy_fp_t Mp,
                                           u64 delta, cstr *buffer, i32 *length,
                                           i32 *decimal_exponent) {
  static const u32 pow10u[10] = {
      1, 10, 100, 1000, 10000, 100000, 1000000, 10000000, 100000000, 1000000000,
  };

  kdl_diy_fp_t one = {UINT64_C(1) << -Mp.e, Mp.e};
  kdl_diy_fp_t wp_w = {Mp.f - W.f, Mp.e};
  u32 p1 = (u32)(Mp.f >> -one.e);
  u64 p2 = Mp.f & (one.f - 1);
  i32 kappa = (i32)kdl_count_digits(p1);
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
      kdl_grisu_round(buffer, *length, delta, tmp, (u64)pow10u[kappa] << -one.e,
                      wp_w.f);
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
      kdl_grisu_round(buffer, *length, delta, p2, one.f,
                      wp_w.f * (-kappa < 9 ? pow10u[-kappa] : 0u));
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
static KDL_FORCE_INLINE void kdl_grisu2(f64 value, cstr *buffer, i32 *length,
                                        i32 *decimal_exponent) {
  kdl_diy_fp_t v = kdl_diy_fp_from_double(value);
  kdl_diy_fp_t wm, wp;
  kdl_diy_fp_boundaries(v, &wm, &wp);
  kdl_diy_fp_t cmk = kdl_get_cached_power(wp.e, decimal_exponent);
  kdl_diy_fp_t W = kdl_diy_fp_mul(kdl_diy_fp_normalize(v), cmk);
  kdl_diy_fp_t Wp = kdl_diy_fp_mul(wp, cmk);
  kdl_diy_fp_t Wm = kdl_diy_fp_mul(wm, cmk);

  Wm.f++;
  Wp.f--;
  kdl_digit_gen(W, Wp, Wp.f - Wm.f, buffer, length, decimal_exponent);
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
static KDL_FORCE_INLINE void kdl_write_exponent(i32 exponent, cstr *buffer) {
  if (exponent < 0) {
    *buffer++ = '-';
    exponent = -exponent;
  }

  if (exponent >= 100) {
    *buffer++ = (cstr)('0' + exponent / 100);
    exponent %= 100;
    const cstr *digits = kdl_digits_lut + exponent * 2;
    *buffer++ = digits[0];
    *buffer++ = digits[1];
  } else if (exponent >= 10) {
    const cstr *digits = kdl_digits_lut + exponent * 2;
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
static KDL_FORCE_INLINE void kdl_prettify(cstr *buffer, i32 length,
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
    kdl_write_exponent(kk - 1, &buffer[2]);
  } else {
    memmove(&buffer[2], &buffer[1], (u64)(length - 1));
    buffer[1] = '.';
    buffer[length + 1] = 'e';
    kdl_write_exponent(kk - 1, &buffer[length + 2]);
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
static KDL_FORCE_INLINE u64 kdl_format_real(f64 value, cstr *buffer) {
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
  kdl_grisu2(value, out, &length, &exponent);
  kdl_prettify(out, length, exponent);

  return (u64)strlen(buffer);
}

//
//
//

/**
 * @brief Parses one bare identifier string.
 *
 * @details Scans identifier code points, validates UTF-8 and literal code point
 * rules, enforces KDL identifier start restrictions, and rejects the reserved
 * keyword identifiers.
 *
 * @pre @c p must be valid and cannot be `null`.
 *
 * @param p The parser state.
 * @param out Optional decoded string, or `null` to validate only.
 *
 * @return `true` on success, or `false` with the parser error set.
 */
static b32 kdl_parse_identifier(kdl_parser_t *p, string *out) {
  u64 start = p->pos;
  u64 i = start;
  while (i < p->len) {
    u8 c = p->base[i];
    if (c < 0x80u) {
      if (!(kdl_ascii_flags[c] & KDL_ASCII_IDENT))
        break;

      i++;
      continue;
    }

    u32 cp = 0;
    u64 n = 0;
    if (!kdl_decode_literal(p, i, &cp, &n))
      return false;

    if (!kdl_is_ident_char(cp))
      break;

    i += n;
  }

  if (i == start)
    return kdl_fail(p, "expected identifier", start);

  u64 token_len = i - start;
  u32 first = 0;
  u64 first_n = 0;
  if (!kdl_decode_literal(p, start, &first, &first_n))
    return false;

  if (kdl_is_digit((u8)(first < 0x80u ? first : 0x80u)))
    return kdl_fail(p, "invalid identifier", start);

  if (first == '+' || first == '-') {
    u64 second_pos = start + first_n;
    if (second_pos < i) {
      u32 second = 0;
      u64 second_n = 0;
      if (!kdl_decode_literal(p, second_pos, &second, &second_n))
        return false;

      if (kdl_is_digit((u8)(second < 0x80u ? second : 0x80u)))
        return kdl_fail(p, "invalid identifier", start);

      if (second == '.') {
        u64 third_pos = second_pos + second_n;
        if (third_pos < i) {
          u32 third = 0;
          u64 third_n = 0;
          if (!kdl_decode_literal(p, third_pos, &third, &third_n))
            return false;

          if (kdl_is_digit((u8)(third < 0x80u ? third : 0x80u)))
            return kdl_fail(p, "invalid identifier", start);
        }
      }
    }
  } else if (first == '.') {
    u64 second_pos = start + first_n;
    if (second_pos < i) {
      u32 second = 0;
      u64 second_n = 0;
      if (!kdl_decode_literal(p, second_pos, &second, &second_n))
        return false;

      if (kdl_is_digit((u8)(second < 0x80u ? second : 0x80u)))
        return kdl_fail(p, "invalid identifier", start);
    }
  }

  const u8 *tok = p->base + start;
  if ((token_len == 4u && memcmp(tok, "true", 4u) == 0) ||
      (token_len == 5u && memcmp(tok, "false", 5u) == 0) ||
      (token_len == 4u && memcmp(tok, "null", 4u) == 0) ||
      (token_len == 3u && memcmp(tok, "inf", 3u) == 0) ||
      (token_len == 4u && memcmp(tok, "-inf", 4u) == 0) ||
      (token_len == 3u && memcmp(tok, "nan", 3u) == 0))
    return kdl_fail(p, "invalid keyword identifier", start);

  if (out != null) {
    out->base = (u8 *)(p->base + start);
    out->len = token_len;
  }

  p->pos = i;
  return true;
}

//
//
//

/**
 * @brief Parses any KDL string token at the current offset.
 *
 * @details Dispatches to bare identifiers, single-line or multiline quoted
 * strings, and single-line or multiline raw strings.
 *
 * @pre @c p must be valid and cannot be `null`.
 *
 * @param p The parser state.
 * @param out Optional decoded string, or `null` to validate only.
 *
 * @return `true` on success, or `false` with the parser error set.
 */
static b32 kdl_parse_string(kdl_parser_t *p, string *out) {
  if (p->pos >= p->len)
    return kdl_fail(p, "expected string", p->pos);

  u8 c = p->base[p->pos];
  if (c == '"') {
    if (p->len - p->pos >= 3u && p->base[p->pos + 1u] == '"' &&
        p->base[p->pos + 2u] == '"')
      return kdl_parse_multiline_quoted(p, out);

    return kdl_parse_single_quoted(p, out);
  }

  if (c == '#') {
    u64 hashes = kdl_hash_count(p->base, p->len, p->pos);
    if (hashes == 0 || p->pos + hashes >= p->len ||
        p->base[p->pos + hashes] != '"')
      return kdl_fail(p, "invalid raw string", p->pos);

    u64 q = p->pos + hashes;
    if (p->len - q >= 3u && p->base[q + 1u] == '"' && p->base[q + 2u] == '"')
      return kdl_parse_multiline_raw(p, hashes, out);

    return kdl_parse_single_raw(p, hashes, out);
  }

  return kdl_parse_identifier(p, out);
}

//
//
//

/**
 * @brief Parses a parenthesized type annotation string.
 *
 * @pre @c p must be valid, cannot be `null`, and @c p->pos must point at
 * `(`.
 *
 * @param p The parser state.
 * @param out Optional decoded annotation without parentheses, or `null` to
 * validate only.
 *
 * @return `true` on success, or `false` with the parser error set.
 */
static b32 kdl_parse_type(kdl_parser_t *p, string *out) {
  u64 open = p->pos;
  p->pos++;
  if (!kdl_skip_node_space(p, null))
    return false;

  if (!kdl_parse_string(p, out))
    return false;

  if (!kdl_skip_node_space(p, null))
    return false;

  if (p->pos >= p->len || p->base[p->pos] != ')')
    return kdl_fail(p, "expected closing parenthesis", open);

  p->pos++;
  return true;
}

//
//
//

/**
 * @brief Parses a node's optional annotation and name.
 *
 * @pre @c p must be valid and cannot be `null`.
 *
 * @param p The parser state.
 * @param name Optional decoded node name, or `null` to validate only.
 * @param annotation Optional decoded annotation, or `null` to validate only.
 *
 * @return `true` on success, or `false` with the parser error set.
 */
static b32 kdl_parse_node_head(kdl_parser_t *p, string *name,
                               string *annotation) {
  if (annotation != null)
    *annotation = (string){0};

  if (p->pos < p->len && p->base[p->pos] == '(') {
    string ann = {0};
    if (!kdl_parse_type(p, annotation != null ? &ann : null))
      return false;

    if (annotation != null)
      *annotation = ann;
  }

  if (!kdl_skip_node_space(p, null))
    return false;

  return kdl_parse_string(p, name);
}

//
//
//

/**
 * @brief Checks whether a number token starts at an offset.
 *
 * @details Digits start numbers, as do optional signs followed by a digit or
 * by a dot and a digit. A leading dot followed by a digit is passed to the
 * number parser so it reports an invalid number.
 *
 * @pre @c p must be valid and cannot be `null`.
 *
 * @param p The parser state.
 * @param pos The offset to inspect.
 *
 * @return `true` when a numeric token starts at @c pos.
 */
static b32 kdl_number_start(const kdl_parser_t *p, u64 pos) {
  if (pos >= p->len)
    return false;

  u8 c = p->base[pos];
  if (kdl_is_digit(c))
    return true;

  if (c == '.')
    return pos + 1u < p->len && kdl_is_digit(p->base[pos + 1u]);

  if (c == '+' || c == '-') {
    if (pos + 1u >= p->len)
      return false;

    if (kdl_is_digit(p->base[pos + 1u]))
      return true;

    if (p->base[pos + 1u] == '.' && pos + 2u < p->len &&
        kdl_is_digit(p->base[pos + 2u]))
      return true;
  }

  return false;
}

//
//
//

/**
 * @brief Parses one KDL value with an optional type annotation.
 *
 * @details Handles strings, booleans, null, keyword numbers, and all numeric
 * forms. When @c value is `null` only validation is performed.
 *
 * @pre @c p must be valid and cannot be `null`.
 *
 * @param p The parser state.
 * @param value Optional decoded value, or `null` to validate only.
 *
 * @return `true` on success, or `false` with the parser error set.
 */
static b32 kdl_parse_value(kdl_parser_t *p, kdl_value_t *value) {
  if (value != null)
    *value = (kdl_value_t){0};

  if (p->pos < p->len && p->base[p->pos] == '(') {
    string ann = {0};
    if (!kdl_parse_type(p, value != null ? &ann : null))
      return false;

    if (!kdl_skip_node_space(p, null))
      return false;

    if (value != null)
      value->annotation = ann;
  } else if (!kdl_skip_node_space(p, null))
    return false;

  if (p->pos >= p->len)
    return kdl_fail(p, "expected value", p->pos);

  u8 c = p->base[p->pos];
  if (c == '"' || c == '#') {
    if (c == '"') {
      string text = {0};
      if (!kdl_parse_string(p, value != null ? &text : null))
        return false;

      if (value != null) {
        value->type = KDL_VALUE_STRING;
        value->as.text = text;
      }

      return true;
    }

    u64 hashes = kdl_hash_count(p->base, p->len, p->pos);
    if (hashes > 0 && p->pos + hashes < p->len &&
        p->base[p->pos + hashes] == '"') {
      string text = {0};
      if (!kdl_parse_string(p, value != null ? &text : null))
        return false;

      if (value != null) {
        value->type = KDL_VALUE_STRING;
        value->as.text = text;
      }

      return true;
    }

    if (p->len - p->pos >= 5u && memcmp(p->base + p->pos, "#true", 5u) == 0) {
      p->pos += 5u;
      if (value != null) {
        value->type = KDL_VALUE_BOOL;
        value->as.boolean = true;
      }

      return true;
    }

    if (p->len - p->pos >= 6u && memcmp(p->base + p->pos, "#false", 6u) == 0) {
      p->pos += 6u;
      if (value != null) {
        value->type = KDL_VALUE_BOOL;
        value->as.boolean = false;
      }

      return true;
    }

    if (p->len - p->pos >= 5u && memcmp(p->base + p->pos, "#null", 5u) == 0) {
      p->pos += 5u;
      if (value != null)
        value->type = KDL_VALUE_NULL;

      return true;
    }

    kdl_value_t num = {0};
    u64 end = 0;
    const cstr *msg = null;
    u64 err_at = 0;
    if (!kdl_number_parse(p->base, p->len, p->pos, &num, &end, &msg, &err_at))
      return kdl_fail(p, msg, err_at);

    p->pos = end;
    if (value != null) {
      value->type = num.type;
      value->as = num.as;
    }

    return true;
  }

  if (kdl_number_start(p, p->pos)) {
    kdl_value_t num = {0};
    u64 end = 0;
    const cstr *msg = null;
    u64 err_at = 0;
    if (!kdl_number_parse(p->base, p->len, p->pos, &num, &end, &msg, &err_at))
      return kdl_fail(p, msg, err_at);

    p->pos = end;
    if (value != null) {
      value->type = num.type;
      value->as = num.as;
    }

    return true;
  }

  string text = {0};
  if (!kdl_parse_identifier(p, value != null ? &text : null))
    return false;

  if (value != null) {
    value->type = KDL_VALUE_STRING;
    value->as.text = text;
  }

  return true;
}

//
//
//

/**
 * @brief Parses one argument or property in a node header.
 *
 * @details A string token followed by `=` becomes a property; otherwise the
 * string token is an argument. The lookahead whitespace after a string
 * argument is reported so the header loop does not demand a second separator.
 *
 * @pre @c p must be valid and cannot be `null`.
 *
 * @param p The parser state.
 * @param event Optional destination for the event, or `null` to discard.
 * @param consumed_sep Receives whether inline space after a string argument
 * was consumed during property lookahead. Cannot be `null`.
 *
 * @return `true` on success, or `false` with the parser error set.
 */
static b32 kdl_parse_entry(kdl_parser_t *p, kdl_event_t *event,
                           b32 *consumed_sep) {
  *consumed_sep = false;
  if (p->pos >= p->len)
    return kdl_fail(p, "expected value", p->pos);

  u8 c = p->base[p->pos];
  b32 string_start = false;
  if (c == '"')
    string_start = true;
  else if (c == '#') {
    u64 hashes = kdl_hash_count(p->base, p->len, p->pos);
    if (hashes > 0 && p->pos + hashes < p->len &&
        p->base[p->pos + hashes] == '"')
      string_start = true;
  } else if (c == '(' || kdl_is_digit(c))
    string_start = false;
  else if (c == '+' || c == '-') {
    string_start = true;
    if (p->pos + 1u < p->len) {
      u8 next = p->base[p->pos + 1u];
      if (kdl_is_digit(next))
        string_start = false;
      else if (next == '.' && p->pos + 2u < p->len &&
               kdl_is_digit(p->base[p->pos + 2u]))
        string_start = false;
    }
  } else if (c == '.')
    string_start =
        !(p->pos + 1u < p->len && kdl_is_digit(p->base[p->pos + 1u]));
  else
    string_start = true;

  if (!string_start) {
    if (event != null) {
      event->type = KDL_EVENT_ARGUMENT;
      if (!kdl_parse_value(p, &event->as.argument))
        return false;
    } else if (!kdl_parse_value(p, null))
      return false;

    return true;
  }

  string name = {0};
  if (!kdl_parse_string(p, event != null ? &name : null))
    return false;

  b32 sep_after = false;
  if (!kdl_skip_node_space(p, &sep_after))
    return false;

  if (p->pos < p->len && p->base[p->pos] == '=') {
    p->pos++;
    if (!kdl_skip_node_space(p, null))
      return false;

    if (event != null) {
      event->type = KDL_EVENT_PROPERTY;
      event->as.property.name = name;
      if (!kdl_parse_value(p, &event->as.property.value))
        return false;
    } else if (!kdl_parse_value(p, null))
      return false;

    return true;
  }

  if (event != null) {
    event->type = KDL_EVENT_ARGUMENT;
    event->as.argument = (kdl_value_t){0};
    event->as.argument.type = KDL_VALUE_STRING;
    event->as.argument.as.text = name;
  }

  *consumed_sep = sep_after;
  return true;
}

//
//
//

/**
 * @brief Ensures the frame stack has room for one more node frame.
 *
 * @pre @c p must be valid and cannot be `null`.
 *
 * @param p The parser state.
 *
 * @return `true` on success, or `false` with the parser error set.
 */
static b32 kdl_frame_reserve(kdl_parser_t *p) {
  u64 need = p->frame_len + 1u;
  if (need <= p->frame_cap)
    return true;

  u64 cap = p->frame_cap > 0 ? p->frame_cap * 2u : 64u;
  while (cap < need)
    cap *= 2u;

  if (cap > (UINT64_MAX / sizeof(kdl_frame_t)))
    return kdl_fail(p, "document too large", p->pos);

  kdl_frame_t *next = arena_alloc(p->arena, kdl_frame_t, cap);
  if (p->frame_len > 0)
    memcpy(next, p->frames, p->frame_len * sizeof(kdl_frame_t));

  p->frames = next;
  p->frame_cap = cap;
  return true;
}

//
//
//

/**
 * @brief Starts a node, consumes an optional slashdash, and pushes its frame.
 *
 * @pre @c p must be valid and cannot be `null`.
 *
 * @param p The parser state.
 * @param inherited_mute Whether ancestor or sibling skipping suppresses events.
 * @param event Receives START_NODE when @c emitted is set, otherwise unchanged.
 * @param emitted Receives whether START_NODE was emitted.
 *
 * @return `true` on success, or `false` with the parser error set.
 */
static b32 kdl_begin_node(kdl_parser_t *p, b32 inherited_mute,
                          kdl_event_t *event, b32 *emitted) {
  b32 slash_mute = false;
  if (p->pos + 1u < p->len && p->base[p->pos] == '/' &&
      p->base[p->pos + 1u] == '-') {
    slash_mute = true;
    p->pos += 2u;
    if (!kdl_skip_line_space(p))
      return false;

    if (p->pos >= p->len)
      return kdl_fail(p, "expected node after slashdash", p->pos);
  }

  b32 mute = inherited_mute || slash_mute;
  b32 store = !p->validate_only && !mute;
  string name = {0};
  string ann = {0};
  if (!kdl_parse_node_head(p, store ? &name : null, store ? &ann : null))
    return false;

  if (!kdl_frame_reserve(p))
    return false;

  kdl_frame_t *frame = &p->frames[p->frame_len++];
  *frame = (kdl_frame_t){.state = KDL_FRAME_HEADER,
                         .prev = KDL_FRAME_HEADER,
                         .mute = mute,
                         .have_sep = false};
  if (!store) {
    *emitted = false;
    return true;
  }

  *emitted = true;
  *event = (kdl_event_t){0};
  event->type = KDL_EVENT_START_NODE;
  event->as.node.name = name;
  event->as.node.annotation = ann;
  return true;
}

//
//
//

/**
 * @brief Pops a finished node and emits END_NODE unless suppressed.
 *
 * @pre @c p must be valid and cannot be `null` and @c p->frame_len must be
 * greater than `0`.
 *
 * @param p The parser state.
 * @param event Optional event destination.
 * @param emitted Receives whether END_NODE was emitted.
 */
static void kdl_end_node(kdl_parser_t *p, kdl_event_t *event, b32 *emitted) {
  kdl_frame_t frame = p->frames[--p->frame_len];
  if (!p->validate_only && !frame.mute && event != null) {
    *event = (kdl_event_t){0};
    event->type = KDL_EVENT_END_NODE;
    *emitted = true;
  } else
    *emitted = false;
}

//
//
//

/**
 * @brief Consumes an optional KDL version marker after a BOM.
 *
 * @details Skips a leading UTF-8 BOM, recognizes a strict KDL v2 version line,
 * and rejects a v1 version line. Unrecognized or partial lines fall through to
 * normal node parsing.
 *
 * @pre @c p must be valid and cannot be `null`.
 *
 * @param p The parser state.
 *
 * @return `true` on success, or `false` with the parser error set.
 */
static b32 kdl_parse_prologue(kdl_parser_t *p) {
  p->pos = 0;
  if (p->len >= 3u && p->base[0] == 0xEFu && p->base[1] == 0xBBu &&
      p->base[2] == 0xBFu)
    p->pos = 3u;

  u64 i = p->pos;
  b32 version_ok = false;
  u8 ver = 0;
  if (p->len - i >= 2u && p->base[i] == '/' && p->base[i + 1u] == '-') {
    i += 2u;
    for (;;) {
      if (i >= p->len)
        break;

      u8 c = p->base[i];
      if (c == 0x09u || c == 0x20u) {
        i++;
        continue;
      }

      if (c < 0x80u)
        break;

      u32 cp = 0;
      u64 n = kdl_utf8_decode(p->base + i, p->len - i, &cp);
      if (n == 0 || !kdl_is_unicode_space(cp))
        break;

      i += n;
    }

    if (p->len - i >= 11u && memcmp(p->base + i, "kdl-version", 11u) == 0) {
      i += 11u;
      u64 ws_start = i;
      for (;;) {
        if (i >= p->len)
          break;

        u8 c = p->base[i];
        if (c == 0x09u || c == 0x20u) {
          i++;
          continue;
        }

        if (c < 0x80u)
          break;

        u32 cp = 0;
        u64 n = kdl_utf8_decode(p->base + i, p->len - i, &cp);
        if (n == 0 || !kdl_is_unicode_space(cp))
          break;

        i += n;
      }

      if (i > ws_start && i < p->len &&
          (p->base[i] == '1' || p->base[i] == '2')) {
        ver = p->base[i];
        i++;
        for (;;) {
          if (i >= p->len)
            break;

          u8 c = p->base[i];
          if (c == 0x09u || c == 0x20u) {
            i++;
            continue;
          }

          if (c < 0x80u)
            break;

          u32 cp = 0;
          u64 n = kdl_utf8_decode(p->base + i, p->len - i, &cp);
          if (n == 0 || !kdl_is_unicode_space(cp))
            break;

          i += n;
        }

        u64 nl = kdl_newline_len(p, i);
        if (nl > 0) {
          version_ok = true;
          if (ver == '1')
            return kdl_fail(p, "KDL v1 is not supported", p->pos);

          p->pos = i + nl;
        }
      }
    }
  }

  (void)version_ok;
  p->started = true;
  return true;
}

//
//
//

/**
 * @brief Performs one parser event step on the iterative state machine.
 *
 * @details In validation mode events are suppressed and the function runs
 * until EOF. In parser mode it returns one event per call.
 *
 * @pre @c p must be valid and cannot be `null`.
 *
 * @param p The parser state.
 * @param event Optional event destination for parser mode.
 *
 * @return `true` with an event or at completed EOF, or `false` on error.
 */
static b32 kdl_parser_step(kdl_parser_t *p, kdl_event_t *event) {
  for (;;) {
    if (p->frame_len == 0) {
      if (!kdl_skip_line_space(p))
        return false;

      if (p->pos >= p->len) {
        p->eof_reached = true;
        p->finished = true;
        if (!p->validate_only && event != null) {
          *event = (kdl_event_t){0};
          event->type = KDL_EVENT_EOF;
        }

        return true;
      }

      if (p->base[p->pos] == '}')
        return kdl_fail(p, "unexpected closing brace", p->pos);

      if (p->base[p->pos] == ';')
        return kdl_fail(p, "unexpected semicolon", p->pos);

      b32 emitted = false;
      if (!kdl_begin_node(p, false, event, &emitted))
        return false;

      if (emitted)
        return true;

      continue;
    }

    kdl_frame_t *fr = &p->frames[p->frame_len - 1u];
    switch (fr->state) {
    case KDL_FRAME_CHILDREN:
    case KDL_FRAME_SKIP_CHILDREN: {
      if (!kdl_skip_line_space(p))
        return false;

      if (p->pos >= p->len)
        return kdl_fail(p, "unterminated children block", p->pos);

      u8 c = p->base[p->pos];
      if (c == '}') {
        p->pos++;
        if (p->depth > 0)
          p->depth--;

        if (fr->state == KDL_FRAME_CHILDREN)
          fr->state = KDL_FRAME_AFTER_CHILDREN;
        else
          fr->state = fr->prev;

        continue;
      }

      if (c == ';')
        return kdl_fail(p, "unexpected semicolon", p->pos);

      b32 inherited_mute = fr->mute || fr->state == KDL_FRAME_SKIP_CHILDREN;
      b32 emitted = false;
      if (!kdl_begin_node(p, inherited_mute, event, &emitted))
        return false;

      if (emitted)
        return true;

      continue;
    }

    case KDL_FRAME_HEADER: {
      b32 sep = fr->have_sep;
      fr->have_sep = false;
      if (!sep) {
        b32 any = false;
        if (!kdl_skip_node_space(p, &any))
          return false;

        sep = any;
      }

      if (p->pos >= p->len) {
        if (p->depth > 0)
          return kdl_fail(p, "unterminated children block", p->pos);

        b32 emitted = false;
        kdl_end_node(p, event, &emitted);
        if (emitted)
          return true;

        continue;
      }

      u8 c = p->base[p->pos];
      if (c == ';') {
        p->pos++;
        b32 emitted = false;
        kdl_end_node(p, event, &emitted);
        if (emitted)
          return true;

        continue;
      }

      u64 nl = kdl_newline_len(p, p->pos);
      if (nl > 0) {
        p->pos += nl;
        b32 emitted = false;
        kdl_end_node(p, event, &emitted);
        if (emitted)
          return true;

        continue;
      }

      if (c == '/' && p->pos + 1u < p->len && p->base[p->pos + 1u] == '/') {
        if (!kdl_skip_line_comment(p))
          return false;

        b32 emitted = false;
        kdl_end_node(p, event, &emitted);
        if (emitted)
          return true;

        continue;
      }

      if (c == '}') {
        if (p->depth == 0)
          return kdl_fail(p, "unexpected closing brace", p->pos);

        b32 emitted = false;
        kdl_end_node(p, event, &emitted);
        if (emitted)
          return true;

        continue;
      }

      if (c == '{') {
        if (p->depth >= p->max_depth)
          return kdl_fail(p, "maximum nesting depth exceeded", p->pos);

        p->pos++;
        p->depth++;
        fr->state = KDL_FRAME_CHILDREN;
        fr->have_sep = false;
        continue;
      }

      if (c == '/' && p->pos + 1u < p->len && p->base[p->pos + 1u] == '-') {
        p->pos += 2u;
        if (!kdl_skip_line_space(p))
          return false;

        if (p->pos >= p->len)
          return kdl_fail(p, "expected item after slashdash", p->pos);

        if (p->base[p->pos] == '{') {
          if (p->depth >= p->max_depth)
            return kdl_fail(p, "maximum nesting depth exceeded", p->pos);

          p->pos++;
          p->depth++;
          fr->state = KDL_FRAME_SKIP_CHILDREN;
          fr->prev = KDL_FRAME_PRE_CHILDREN;
          fr->have_sep = false;
          continue;
        }

        if (p->base[p->pos] == '}' || p->base[p->pos] == ';' ||
            p->base[p->pos] == ')' || p->base[p->pos] == ']' ||
            p->base[p->pos] == '=')
          return kdl_fail(p, "expected item after slashdash", p->pos);

        b32 carry = false;
        if (!kdl_parse_entry(p, null, &carry))
          return false;

        fr->have_sep = carry;
        continue;
      }

      if (!sep)
        return kdl_fail(p, "expected whitespace before argument or property",
                        p->pos);

      b32 store = !p->validate_only && !fr->mute;
      kdl_event_t ev;
      b32 carry = false;
      if (!kdl_parse_entry(p, store ? &ev : null, &carry))
        return false;

      fr->have_sep = carry;
      if (store) {
        *event = ev;
        return true;
      }

      continue;
    }

    case KDL_FRAME_PRE_CHILDREN:
    case KDL_FRAME_AFTER_CHILDREN: {

      if (!kdl_skip_node_space(p, null))
        return false;

      if (p->pos >= p->len) {
        if (p->depth > 0)
          return kdl_fail(p, "unterminated children block", p->pos);

        b32 emitted = false;
        kdl_end_node(p, event, &emitted);
        if (emitted)
          return true;

        continue;
      }

      u8 c = p->base[p->pos];
      if (c == '/' && p->pos + 1u < p->len && p->base[p->pos + 1u] == '-') {
        p->pos += 2u;
        if (!kdl_skip_line_space(p))
          return false;

        if (p->pos >= p->len || p->base[p->pos] != '{')
          return kdl_fail(p, "expected child block after slashdash", p->pos);

        if (p->depth >= p->max_depth)
          return kdl_fail(p, "maximum nesting depth exceeded", p->pos);

        kdl_frame_state_t resume = fr->state;
        p->pos++;
        p->depth++;
        fr->state = KDL_FRAME_SKIP_CHILDREN;
        fr->prev = resume;
        continue;
      }

      if (c == '{' && fr->state == KDL_FRAME_PRE_CHILDREN) {
        if (p->depth >= p->max_depth)
          return kdl_fail(p, "maximum nesting depth exceeded", p->pos);

        p->pos++;
        p->depth++;
        fr->state = KDL_FRAME_CHILDREN;
        continue;
      }

      if (c == ';') {
        p->pos++;
        b32 emitted = false;
        kdl_end_node(p, event, &emitted);
        if (emitted)
          return true;

        continue;
      }

      u64 nl = kdl_newline_len(p, p->pos);
      if (nl > 0) {
        p->pos += nl;
        b32 emitted = false;
        kdl_end_node(p, event, &emitted);
        if (emitted)
          return true;

        continue;
      }

      if (c == '/' && p->pos + 1u < p->len && p->base[p->pos + 1u] == '/') {
        if (!kdl_skip_line_comment(p))
          return false;

        b32 emitted = false;
        kdl_end_node(p, event, &emitted);
        if (emitted)
          return true;

        continue;
      }

      if (c == '}') {
        if (p->depth == 0)
          return kdl_fail(p, "unexpected closing brace", p->pos);

        b32 emitted = false;
        kdl_end_node(p, event, &emitted);
        if (emitted)
          return true;

        continue;
      }

      return kdl_fail(p, "expected node terminator", p->pos);
    }

    default:
      return kdl_fail(p, "invalid parser state", p->pos);
    }
  }
}

//
//
//

kdl_parser_t *kdl_parser_init(arena_t *arena, arena_t *scratch,
                              const string *src,
                              const kdl_parse_options_t *options,
                              kdl_error_t *err) {
  htils_assert(arena != null && "Arena cannot be null.");
  htils_assert(scratch != null && "Scratch arena cannot be null.");
  htils_assert(src != null && "Source string cannot be null.");
  kdl_clear_error(err);

  kdl_parse_options_t defaults = {0};
  if (options == null)
    options = &defaults;

  u32 max_depth = options->max_depth ? options->max_depth : KDL_MAX_DEPTH;
  const u8 *base = src->base;
  u64 len = src->len;

  if (options->rewrite != null) {
    string out = {0};
    if (!options->rewrite(options->rewrite_user, arena, src, &out, err)) {
      if (err != null && err->message == null) {
        err->message = "rewrite failed";
        err->offset = 0;
        err->line = 1;
        err->column = 1;
      }

      return null;
    }

    if (out.len > 0 && out.base == null) {
      if (err != null) {
        err->message = "rewrite returned invalid source";
        err->offset = 0;
        err->line = 1;
        err->column = 1;
      }

      return null;
    }

    if (!(out.base == src->base && out.len == src->len)) {
      base = out.base;
      len = out.len;
    }

    kdl_clear_error(err);
  }

  kdl_parser_t *p = arena_alloc_zeroed(arena, kdl_parser_t, 1);
  p->arena = arena;
  p->scratch = scratch;
  p->scratch_pos = temp_arena_new(scratch).start_pos;
  p->base = base;
  p->len = len;
  p->max_depth = max_depth;
  return p;
}

//
//
//

b32 kdl_parser_next(kdl_parser_t *parser, kdl_event_t *event,
                    kdl_error_t *err) {
  htils_assert(parser != null && "Parser cannot be null.");
  htils_assert(event != null && "Event cannot be null.");
  if (parser->failed) {
    kdl_set_error(parser, err);
    return false;
  }

  arena_dealloc_to(parser->scratch, parser->scratch_pos);
  if (!parser->started && !kdl_parse_prologue(parser)) {
    kdl_set_error(parser, err);
    return false;
  }

  if (parser->eof_reached) {
    *event = (kdl_event_t){0};
    event->type = KDL_EVENT_EOF;
    kdl_clear_error(err);
    return true;
  }

  if (!kdl_parser_step(parser, event)) {
    kdl_set_error(parser, err);
    return false;
  }

  kdl_clear_error(err);
  return true;
}

//
//
//

b32 kdl_validate(arena_t *arena, const string *src,
                 const kdl_parse_options_t *options, kdl_error_t *err) {
  htils_assert(arena != null && "Arena cannot be null.");
  htils_assert(src != null && "Source string cannot be null.");
  kdl_clear_error(err);

  temp_arena_t temp = temp_arena_new(arena);
  kdl_parse_options_t defaults = {0};
  if (options == null)
    options = &defaults;

  u32 max_depth = options->max_depth ? options->max_depth : KDL_MAX_DEPTH;
  const u8 *base = src->base;
  u64 len = src->len;
  if (options->rewrite != null) {
    string out = {0};
    if (!options->rewrite(options->rewrite_user, arena, src, &out, err)) {
      if (err != null && err->message == null) {
        err->message = "rewrite failed";
        err->offset = 0;
        err->line = 1;
        err->column = 1;
      }

      temp_arena_free(temp);
      return false;
    }

    if (out.len > 0 && out.base == null) {
      if (err != null) {
        err->message = "rewrite returned invalid source";
        err->offset = 0;
        err->line = 1;
        err->column = 1;
      }

      temp_arena_free(temp);
      return false;
    }

    if (!(out.base == src->base && out.len == src->len)) {
      base = out.base;
      len = out.len;
    }

    kdl_clear_error(err);
  }

  kdl_frame_t local_frames[KDL_LOCAL_FRAMES];
  kdl_parser_t p = {0};
  p.arena = arena;
  p.base = base;
  p.len = len;
  p.max_depth = max_depth;
  p.validate_only = true;
  p.frames = local_frames;
  p.frame_cap = KDL_LOCAL_FRAMES;

  b32 ok = kdl_parse_prologue(&p);
  if (ok) {
    while (!p.finished && !p.failed)
      kdl_parser_step(&p, null);

    ok = !p.failed;
  }

  if (!ok) {
    kdl_set_error(&p, err);
    temp_arena_free(temp);
    return false;
  }

  kdl_clear_error(err);
  temp_arena_free(temp);
  return true;
}

/**
 * @brief Marks a writer failed and restores the builder snapshot.
 *
 * @pre @c w must be valid and cannot be `null`.
 *
 * @param w The writer state.
 *
 * @return Always `false`.
 */
static b32 kdl_w_fail(kdl_writer_t *w) {
  if (!w->failed) {
    w->failed = true;
    w->builder->str->base = w->start_base;
    w->builder->str->len = w->start_len;
    w->builder->cap = w->start_cap;
  }

  return false;
}

//
//
//

/**
 * @brief Appends bytes to a writer's builder.
 *
 * @pre
 * - @c w must be valid and cannot be `null`.
 * - @c bytes cannot be `null` when @c len is greater than `0`.
 *
 * @param w The writer state.
 * @param bytes The bytes to append.
 * @param len The number of bytes.
 *
 * @return `true` on success.
 */
static b32 kdl_w_append(kdl_writer_t *w, const u8 *bytes, u64 len) {
  if (len == 0)
    return true;

  string s = {.base = (u8 *)bytes, .len = len};
  (void)sb_append(w->builder, &s);
  w->after_newline = bytes[len - 1u] == '\n';
  return true;
}

//
//
//

/**
 * @brief Appends a NUL-terminated literal to a writer's builder.
 *
 * @pre @c w and @c cstr must be valid and cannot be `null` and @c cstr must
 * not be empty.
 *
 * @param w The writer state.
 * @param cstr The literal bytes to append.
 *
 * @return `true` on success.
 */
static b32 kdl_w_cstr(kdl_writer_t *w, const cstr *cstr) {
  u64 len = (u64)strlen(cstr);
  return kdl_w_append(w, (const u8 *)cstr, len);
}

//
//
//

/**
 * @brief Appends one newline byte.
 *
 * @pre @c w must be valid and cannot be `null`.
 *
 * @param w The writer state.
 *
 * @return `true` on success.
 */
static b32 kdl_w_newline(kdl_writer_t *w) {
  return kdl_w_append(w, (const u8 *)"\n", 1u);
}

//
//
//

/**
 * @brief Appends indentation for the current writer depth.
 *
 * @pre @c w must be valid and cannot be `null`.
 *
 * @param w The writer state.
 *
 * @return `true` on success, or `false` on size overflow.
 */
static b32 kdl_w_indent(kdl_writer_t *w) {
  static const cstr *spaces =
      "                                                                ";
  if (w->depth == 0 || w->indent == 0)
    return true;

  if (w->depth > UINT64_MAX / (u64)w->indent)
    return kdl_w_fail(w);

  u64 total = w->depth * (u64)w->indent;
  while (total > 0) {
    u64 chunk = total > 64u ? 64u : total;
    if (!kdl_w_append(w, (const u8 *)spaces, chunk))
      return false;

    total -= chunk;
  }

  return true;
}

//
//
//

/**
 * @brief Checks whether bytes contain a non-ASCII byte.
 *
 * @pre @c bytes cannot be `null` when @c len is greater than `0`.
 *
 * @param bytes The bytes to inspect.
 * @param len The number of bytes.
 *
 * @return `true` when any byte has its high bit set.
 */
static b32 kdl_bytes_non_ascii(const u8 *bytes, u64 len) {
  for (u64 i = 0; i < len; i++)
    if (bytes[i] >= 0x80u)
      return true;

  return false;
}

//
//
//

/**
 * @brief Checks whether bytes are a legal bare KDL identifier.
 *
 * @details Validates UTF-8, identifier characters, start restrictions, and the
 * reserved keyword identifiers.
 *
 * @pre @c bytes cannot be `null` when @c len is greater than `0`.
 *
 * @param bytes The bytes to test.
 * @param len The number of bytes.
 *
 * @return `true` when the bytes can be written as a bare identifier.
 */
static b32 kdl_bare_valid(const u8 *bytes, u64 len) {
  if (len == 0)
    return false;

  u64 i = 0;
  u64 first_n = 0;
  u32 first = 0;
  while (i < len) {
    u32 cp = 0;
    u64 n = kdl_utf8_decode(bytes + i, len - i, &cp);
    if (n == 0 || !kdl_is_ident_char(cp))
      return false;

    if (i == 0) {
      first = cp;
      first_n = n;
    }

    i += n;
  }

  if (first >= '0' && first <= '9')
    return false;

  if (first == '+' || first == '-') {
    if (first_n < len) {
      u32 second = 0;
      u64 second_n = kdl_utf8_decode(bytes + first_n, len - first_n, &second);
      if (second_n == 0)
        return false;

      if (second >= '0' && second <= '9')
        return false;

      if (second == '.') {
        u64 third_pos = first_n + second_n;
        if (third_pos < len) {
          u32 third = 0;
          u64 third_n =
              kdl_utf8_decode(bytes + third_pos, len - third_pos, &third);
          if (third_n == 0)
            return false;

          if (third >= '0' && third <= '9')
            return false;
        }
      }
    }
  } else if (first == '.') {
    if (first_n < len) {
      u32 second = 0;
      u64 second_n = kdl_utf8_decode(bytes + first_n, len - first_n, &second);
      if (second_n == 0)
        return false;

      if (second >= '0' && second <= '9')
        return false;
    }
  }

  if ((len == 4u && memcmp(bytes, "true", 4u) == 0) ||
      (len == 5u && memcmp(bytes, "false", 5u) == 0) ||
      (len == 4u && memcmp(bytes, "null", 4u) == 0) ||
      (len == 3u && memcmp(bytes, "inf", 3u) == 0) ||
      (len == 4u && memcmp(bytes, "-inf", 4u) == 0) ||
      (len == 3u && memcmp(bytes, "nan", 3u) == 0))
    return false;

  return true;
}

//
//
//

/**
 * @brief Appends a chunk to a small local output buffer.
 *
 * @pre @c out, @c len, and @c cap cannot be `null` and @c chunk cannot be
 * `null` when @c chunk_len is greater than `0`.
 *
 * @param w The writer state.
 * @param out The local byte buffer.
 * @param len Receives the current buffer length.
 * @param cap The buffer capacity.
 * @param chunk The bytes to append.
 * @param chunk_len The number of bytes to append.
 *
 * @return `true` on success, or `false` on writer failure.
 */
static b32 kdl_w_chunk(kdl_writer_t *w, u8 *out, u64 *len, u64 cap,
                       const u8 *chunk, u64 chunk_len) {
  if (chunk_len > cap - *len) {
    if (!kdl_w_append(w, out, *len))
      return false;

    *len = 0;
  }

  if (chunk_len > cap) {
    if (!kdl_w_append(w, chunk, chunk_len))
      return false;

    return true;
  }

  memcpy(out + *len, chunk, chunk_len);
  *len += chunk_len;
  return true;
}

//
//
//

/**
 * @brief Appends one byte through a local output buffer.
 *
 * @pre @c w, @c out, and @c len cannot be `null`.
 *
 * @param w The writer state.
 * @param out The local buffer.
 * @param len Receives the current buffer length.
 * @param cap The buffer capacity.
 * @param byte The byte to append.
 *
 * @return `true` on success, or `false` on writer failure.
 */
static b32 kdl_w_chunk_byte(kdl_writer_t *w, u8 *out, u64 *len, u64 cap,
                            u8 byte) {
  return kdl_w_chunk(w, out, len, cap, &byte, 1u);
}

//
//
//

/**
 * @brief Appends a `\u{...}` escape to a local output buffer.
 *
 * @pre @c w, @c out, and @c len cannot be `null`.
 *
 * @param w The writer state.
 * @param out The local buffer.
 * @param len Receives the current buffer length.
 * @param cap The buffer capacity.
 * @param cp The code point to escape.
 *
 * @return `true` on success, or `false` on writer failure.
 */
static b32 kdl_w_unicode_escape(kdl_writer_t *w, u8 *out, u64 *len, u64 cap,
                                u32 cp) {
  static const cstr *hex = "0123456789abcdef";
  u8 digits[8];
  u64 n = 0;
  do {
    digits[n++] = (u8)hex[cp & 0xFu];
    cp >>= 4u;
  } while (cp != 0);

  if (!kdl_w_chunk(w, out, len, cap, (const u8 *)"\\u{", 3u))
    return false;

  while (n > 0)
    if (!kdl_w_chunk_byte(w, out, len, cap, digits[--n]))
      return false;

  return kdl_w_chunk_byte(w, out, len, cap, '}');
}

//
//
//

/**
 * @brief Emits a quoted KDL string from a decoded string value.
 *
 * @details Validates UTF-8, uses minimal standard escapes for controls and
 * delimiters, escapes other disallowed or newline code points as `\u{...}`,
 * and escapes all non-ASCII code points when `ascii_only` is set.
 *
 * @pre
 * - @c w must be valid and cannot be `null`.
 * - @c s must be valid and cannot be `null`.
 *
 * @param w The writer state.
 * @param s The string to emit.
 *
 * @return `true` on success, or `false` on invalid UTF-8 or writer failure.
 */
static b32 kdl_w_emit_quoted(kdl_writer_t *w, const string *s) {
  if (s->len > 0 && s->base == null)
    return kdl_w_fail(w);

  u8 chunk[256];
  u64 clen = 0;
  if (!kdl_w_chunk_byte(w, chunk, &clen, sizeof chunk, '"'))
    return false;

  u64 i = 0;
  while (i < s->len) {
    u32 cp = 0;
    u64 n = kdl_utf8_decode(s->base + i, s->len - i, &cp);
    if (n == 0)
      return kdl_w_fail(w);

    const cstr *simple = null;
    switch (cp) {
    case '"':
      simple = "\\\"";
      break;

    case '\\':
      simple = "\\\\";
      break;

    case 0x08u:
      simple = "\\b";
      break;

    case 0x0Cu:
      simple = "\\f";
      break;

    case '\n':
      simple = "\\n";
      break;

    case '\r':
      simple = "\\r";
      break;

    case '\t':
      simple = "\\t";
      break;

    default:
      break;
    }

    if (simple != null) {
      if (!kdl_w_chunk(w, chunk, &clen, sizeof chunk, (const u8 *)simple, 2u))
        return false;
    } else if (kdl_is_disallowed(cp) || kdl_is_newline_cp(cp) || cp < 0x20u ||
               cp == 0x7Fu || (w->ascii_only && cp >= 0x80u)) {
      if (!kdl_w_unicode_escape(w, chunk, &clen, sizeof chunk, cp))
        return false;
    } else {
      if (!kdl_w_chunk(w, chunk, &clen, sizeof chunk, s->base + i, n))
        return false;
    }

    i += n;
  }

  if (!kdl_w_chunk_byte(w, chunk, &clen, sizeof chunk, '"'))
    return false;

  return kdl_w_append(w, chunk, clen);
}

//
//
//

/**
 * @brief Emits a name or annotation as a bare identifier or quoted string.
 *
 * @pre
 * - @c w must be valid and cannot be `null`.
 * - @c s must be valid and cannot be `null`.
 *
 * @param w The writer state.
 * @param s The string to emit.
 * @param force_quote Whether to force quoted form.
 *
 * @return `true` on success, or `false` on failure.
 */
static b32 kdl_w_emit_name(kdl_writer_t *w, const string *s, b32 force_quote) {
  if (s->len > 0 && s->base == null)
    return kdl_w_fail(w);

  b32 use_bare = !force_quote && kdl_bare_valid(s->base, s->len);
  if (use_bare && w->ascii_only && kdl_bytes_non_ascii(s->base, s->len))
    use_bare = false;

  if (use_bare)
    return kdl_w_append(w, s->base, s->len);

  return kdl_w_emit_quoted(w, s);
}

//
//
//

/**
 * @brief Emits an annotation in parentheses when non-empty.
 *
 * @pre @c w must be valid and cannot be `null` and @c annotation may be
 * `null`.
 *
 * @param w The writer state.
 * @param annotation The annotation without parentheses, or `null`.
 *
 * @return `true` on success, or `false` on failure.
 */
static b32 kdl_w_emit_annotation(kdl_writer_t *w, const string *annotation) {
  if (annotation == null || annotation->len == 0)
    return true;

  if (!kdl_w_append(w, (const u8 *)"(", 1u))
    return false;

  if (!kdl_w_emit_name(w, annotation, false))
    return false;

  return kdl_w_append(w, (const u8 *)")", 1u);
}

//
//
//

/**
 * @brief Appends an unsigned decimal integer to a writer.
 *
 * @pre @c w must be valid and cannot be `null`.
 *
 * @param w The writer state.
 * @param magnitude The unsigned value.
 * @param negative Whether to prefix a minus sign.
 *
 * @return `true` on success.
 */
static b32 kdl_w_emit_integer(kdl_writer_t *w, u64 magnitude, b32 negative) {
  u8 digits[24];
  u64 n = 0;
  do {
    digits[n++] = (u8)('0' + (magnitude % 10u));
    magnitude /= 10u;
  } while (magnitude != 0);

  u8 out[24];
  u64 o = 0;
  if (negative)
    out[o++] = '-';

  while (n > 0)
    out[o++] = digits[--n];

  return kdl_w_append(w, out, o);
}

//
//
//

/**
 * @brief Emits one parsed or constructed KDL value.
 *
 * @details Emits an optional annotation followed by the value. Rejects
 * non-finite reals, malformed or non-BIG big tokens, unknown tags, and invalid
 * UTF-8 strings.
 *
 * @pre
 * - @c w must be valid and cannot be `null`.
 * - @c value must be valid and cannot be `null`.
 *
 * @param w The writer state.
 * @param value The value to emit.
 *
 * @return `true` on success, or `false` on failure.
 */
static b32 kdl_w_emit_value(kdl_writer_t *w, const kdl_value_t *value) {
  if (!kdl_w_emit_annotation(w, &value->annotation))
    return false;

  switch (value->type) {
  case KDL_VALUE_NULL:
    return kdl_w_cstr(w, "#null");

  case KDL_VALUE_BOOL:
    return value->as.boolean ? kdl_w_cstr(w, "#true") : kdl_w_cstr(w, "#false");

  case KDL_VALUE_INT:
    if (value->as.integer < 0)
      return kdl_w_emit_integer(w, (u64)(-(value->as.integer + 1)) + 1u, true);

    return kdl_w_emit_integer(w, (u64)value->as.integer, false);

  case KDL_VALUE_UINT:
    return kdl_w_emit_integer(w, value->as.unsigned_integer, false);

  case KDL_VALUE_REAL: {
    f64 real = value->as.real;
    if (!(real == real && real <= DBL_MAX && real >= -DBL_MAX))
      return kdl_w_fail(w);

    if (real == 0.0) {
      union {
        f64 d;
        u64 u;
      } bits = {.d = real};
      if (bits.u >> 63u)
        return kdl_w_cstr(w, "-0.0");

      return kdl_w_cstr(w, "0.0");
    }

    cstr buf[64];
    u64 n = kdl_format_real(real, buf);
    return kdl_w_append(w, (const u8 *)buf, n);
  }

  case KDL_VALUE_BIG: {
    const string *token = &value->as.text;
    if (token->len == 0 || token->len >= KDL_MAX_NUMBER || token->base == null)
      return kdl_w_fail(w);

    kdl_value_t num = {0};
    u64 end = 0;
    const cstr *msg = null;
    u64 err_at = 0;
    if (!kdl_number_parse(token->base, token->len, 0, &num, &end, &msg,
                          &err_at) ||
        end != token->len || num.type != KDL_VALUE_BIG)
      return kdl_w_fail(w);

    return kdl_w_append(w, token->base, token->len);
  }

  case KDL_VALUE_STRING:
    return kdl_w_emit_quoted(w, &value->as.text);

  default:
    return kdl_w_fail(w);
  }
}

//
//
//

kdl_writer_t *kdl_writer_init(arena_t *arena, string_builder_t *builder,
                              const kdl_write_options_t *options) {
  htils_assert(arena != null && "Arena cannot be null.");
  htils_assert(builder != null && "Builder cannot be null.");

  kdl_write_options_t defaults = {0};
  if (options == null)
    options = &defaults;

  kdl_writer_t *w = arena_alloc_zeroed(arena, kdl_writer_t, 1);
  w->arena = arena;
  w->builder = builder;
  w->start_len = builder->str->len;
  w->start_cap = builder->cap;
  w->start_base = builder->str->base;
  w->indent = options->indent ? options->indent : 4u;
  w->quote_all_names = options->quote_all_names;
  w->ascii_only = options->ascii_only;
  w->trailing_newline = options->trailing_newline;
  w->state = KDL_WRITER_EMPTY;
  w->after_newline = builder->str->len == 0
                         ? false
                         : builder->str->base[builder->str->len - 1u] == '\n';
  return w;
}

b32 kdl_writer_emit_node(kdl_writer_t *w, const string *name,
                         const string *annotation) {
  htils_assert(w != null && "Writer cannot be null.");
  htils_assert(name != null && "Name cannot be null.");
  if (w->failed)
    return false;

  if (w->state == KDL_WRITER_FINISHED)
    return kdl_w_fail(w);

  if (w->state != KDL_WRITER_EMPTY && w->state != KDL_WRITER_CHILDREN)
    if (!kdl_w_newline(w))
      return kdl_w_fail(w);

  if (w->state != KDL_WRITER_EMPTY && !w->after_newline)
    if (!kdl_w_newline(w))
      return kdl_w_fail(w);

  if (!kdl_w_indent(w))
    return kdl_w_fail(w);

  if (annotation != null && annotation->len > 0)
    if (!kdl_w_append(w, (const u8 *)"(", 1u) ||
        !kdl_w_emit_name(w, annotation, false) ||
        !kdl_w_append(w, (const u8 *)")", 1u))
      return kdl_w_fail(w);

  if (!kdl_w_emit_name(w, name, w->quote_all_names))
    return kdl_w_fail(w);

  w->state = KDL_WRITER_HEADER;
  return true;
}

b32 kdl_writer_emit_arg(kdl_writer_t *w, const kdl_value_t *value) {
  htils_assert(w != null && "Writer cannot be null.");
  htils_assert(value != null && "Value cannot be null.");
  if (w->failed)
    return false;

  if (w->state != KDL_WRITER_HEADER)
    return kdl_w_fail(w);

  if (!kdl_w_append(w, (const u8 *)" ", 1u))
    return kdl_w_fail(w);

  if (!kdl_w_emit_value(w, value))
    return kdl_w_fail(w);

  return true;
}

b32 kdl_writer_emit_property(kdl_writer_t *w, const string *name,
                             const kdl_value_t *value) {
  htils_assert(w != null && "Writer cannot be null.");
  htils_assert(name != null && "Name cannot be null.");
  htils_assert(value != null && "Value cannot be null.");
  if (w->failed)
    return false;

  if (w->state != KDL_WRITER_HEADER)
    return kdl_w_fail(w);

  if (!kdl_w_append(w, (const u8 *)" ", 1u))
    return kdl_w_fail(w);

  if (!kdl_w_emit_name(w, name, w->quote_all_names))
    return kdl_w_fail(w);

  if (!kdl_w_append(w, (const u8 *)"=", 1u))
    return kdl_w_fail(w);

  if (!kdl_w_emit_value(w, value))
    return kdl_w_fail(w);

  return true;
}

b32 kdl_writer_begin_children(kdl_writer_t *w) {
  htils_assert(w != null && "Writer cannot be null.");
  if (w->failed)
    return false;

  if (w->state != KDL_WRITER_HEADER)
    return kdl_w_fail(w);

  if (!kdl_w_append(w, (const u8 *)" {\n", 3u))
    return kdl_w_fail(w);

  w->depth++;
  w->state = KDL_WRITER_CHILDREN;
  w->after_newline = true;
  return true;
}

b32 kdl_writer_end_children(kdl_writer_t *w) {
  htils_assert(w != null && "Writer cannot be null.");
  if (w->failed)
    return false;

  if (w->depth == 0 || w->state == KDL_WRITER_EMPTY ||
      w->state == KDL_WRITER_FINISHED)
    return kdl_w_fail(w);

  if (!w->after_newline) {
    if (!kdl_w_newline(w))
      return kdl_w_fail(w);
  }

  w->depth--;
  if (!kdl_w_indent(w) || !kdl_w_append(w, (const u8 *)"}", 1u))
    return kdl_w_fail(w);

  w->state = KDL_WRITER_COMPLETE;
  w->after_newline = false;
  return true;
}

b32 kdl_writer_finish(kdl_writer_t *w) {
  htils_assert(w != null && "Writer cannot be null.");
  if (w->failed)
    return false;

  if (w->state == KDL_WRITER_FINISHED)
    return true;

  if (w->depth != 0)
    return kdl_w_fail(w);

  if (w->trailing_newline && w->state != KDL_WRITER_EMPTY) {
    if (!kdl_w_newline(w))
      return kdl_w_fail(w);
  }

  w->state = KDL_WRITER_FINISHED;
  return true;
}
