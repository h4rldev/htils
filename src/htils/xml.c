/***********************************/

#include <stdint.h>
#include <string.h>

#include <htils/arena.h>
#include <htils/assert.h>
#include <htils/basictypes.h>
#include <htils/string.h>
#include <htils/xml.h>

/***********************************/

/** The deepest element nesting accepted by the parser. */
#define XML_MAX_DEPTH 512u

/** The number of nodes allocated per arena block. */
#define XML_NODE_BLOCK 32u

/** The preferred size of a string slab in bytes. */
#define XML_STRING_SLAB 4096u

/** The first capacity of an element's attribute array. */
#define XML_ATTR_MIN_CAP 4u

/** The first capacity of an element's child array. */
#define XML_CHILD_MIN_CAP 4u

/** The first capacity of the pending text buffer. */
#define XML_TEXT_MIN_CAP 64u

/** Bit set when an ASCII byte is XML whitespace. */
#define XML_ASCII_WS 0x01u

/** Bit set when an ASCII byte can start an XML name. */
#define XML_ASCII_NAME_START 0x02u

/** Bit set when an ASCII byte can continue an XML name. */
#define XML_ASCII_NAME_CHAR 0x04u

/** Bit set when an ASCII byte is plain literal character data. */
#define XML_ASCII_TEXT_PLAIN 0x08u

/** Bit set when an ASCII byte is plain attribute value data. */
#define XML_ASCII_ATTR_PLAIN 0x10u

//
//
//

/**
 * @brief The input encoding detected for a document.
 */
typedef enum xml_encoding {
  XML_ENCODING_UTF8,    /**< UTF-8 input parsed directly. */
  XML_ENCODING_UTF16LE, /**< UTF-16 little endian input. */
  XML_ENCODING_UTF16BE, /**< UTF-16 big endian input. */
} xml_encoding_t;

//
//
//

/**
 * @brief Mutable state for one parse call.
 */
typedef struct xml_parser {
  arena_t *arena;          /**< Arena all result allocations come from. */
  const u8 *base;          /**< Decoded UTF-8 text being parsed. */
  u64 len;                 /**< Length of @c base in bytes. */
  u64 pos;                 /**< Current read offset in @c base. */
  const u8 *raw;           /**< Original input bytes. */
  u64 raw_len;             /**< Original input length in bytes. */
  u64 bom_len;             /**< Byte order mark length in @c raw. */
  xml_encoding_t encoding; /**< Detected input encoding. */
  b32 decoded;             /**< Whether @c base is a decoded copy. */
  b32 saw_encoding;       /**< Whether the XML declaration named an encoding. */
  const cstr *message;    /**< First error message, or `null`. */
  u64 offset;             /**< First error offset in @c base. */
  u64 raw_offset;         /**< Raw failure offset for decode errors. */
  b32 raw_offset_set;     /**< Whether @c raw_offset overrides mapping. */
  xml_node_t *node_block; /**< Current node block. */
  u64 node_used;          /**< Nodes used in the current block. */
  u8 *str_cursor;         /**< Current string slab cursor. */
  u64 str_left;           /**< Bytes left in the current string slab. */
  u8 *text_base;          /**< Pending coalesced text buffer. */
  u64 text_len;           /**< Bytes used in the pending text buffer. */
  u64 text_cap;           /**< Bytes allocated for the pending text buffer. */
} xml_parser_t;

//
//
//

/**
 * @brief The hidden capacity of an attribute or child array.
 *
 * @details Sits immediately before the public array in an arena allocation so
 * \ref xml_node_t stays small and friendly to inspect.
 */
typedef struct xml_array_header {
  u64 cap; /**< Allocated element slots. */
  u64 pad; /**< Keeps the payload aligned like an arena allocation. */
} xml_array_header_t;

//
//
//

/**
 * @brief ASCII classification flags used by the scanner fast paths.
 *
 * @details Indexed only for bytes below 0x80; the bits are @ref XML_ASCII_WS,
 * @ref XML_ASCII_NAME_START, @ref XML_ASCII_NAME_CHAR,
 * @ref XML_ASCII_TEXT_PLAIN, and @ref XML_ASCII_ATTR_PLAIN.
 */
static const u8 xml_ascii_flags[128] = {
    0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x09u, 0x09u,
    0x00u, 0x00u, 0x01u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u,
    0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x19u,
    0x18u, 0x08u, 0x18u, 0x18u, 0x18u, 0x00u, 0x08u, 0x18u, 0x18u, 0x18u, 0x18u,
    0x18u, 0x1Cu, 0x1Cu, 0x18u, 0x1Cu, 0x1Cu, 0x1Cu, 0x1Cu, 0x1Cu, 0x1Cu, 0x1Cu,
    0x1Cu, 0x1Cu, 0x1Cu, 0x1Eu, 0x18u, 0x00u, 0x18u, 0x18u, 0x18u, 0x18u, 0x1Eu,
    0x1Eu, 0x1Eu, 0x1Eu, 0x1Eu, 0x1Eu, 0x1Eu, 0x1Eu, 0x1Eu, 0x1Eu, 0x1Eu, 0x1Eu,
    0x1Eu, 0x1Eu, 0x1Eu, 0x1Eu, 0x1Eu, 0x1Eu, 0x1Eu, 0x1Eu, 0x1Eu, 0x1Eu, 0x1Eu,
    0x1Eu, 0x1Eu, 0x1Eu, 0x18u, 0x18u, 0x00u, 0x18u, 0x1Eu, 0x18u, 0x1Eu, 0x1Eu,
    0x1Eu, 0x1Eu, 0x1Eu, 0x1Eu, 0x1Eu, 0x1Eu, 0x1Eu, 0x1Eu, 0x1Eu, 0x1Eu, 0x1Eu,
    0x1Eu, 0x1Eu, 0x1Eu, 0x1Eu, 0x1Eu, 0x1Eu, 0x1Eu, 0x1Eu, 0x1Eu, 0x1Eu, 0x1Eu,
    0x1Eu, 0x1Eu, 0x18u, 0x18u, 0x18u, 0x18u, 0x18u,
};

//
//
//

/**
 * @brief Decodes and validates one UTF-8 encoded XML character.
 *
 * @pre
 * - @c bytes must be valid and cannot be `null`.
 * - @c avail must be greater than 0.
 * - @c out cannot be `null`.
 *
 * @param bytes The bytes to decode.
 * @param avail The number of bytes available at @c bytes.
 * @param out The decoded code point.
 *
 * @return The number of bytes consumed (1 to 4), or `0` when the bytes are not
 * a valid UTF-8 sequence.
 */
static u64 xml_utf8_decode(const u8 *bytes, u64 avail, u32 *out) {
  u8 c = bytes[0];
  if (c < 0x80u) {
    *out = c;
    return 1;
  }

  if (c >= 0xC2u && c <= 0xDFu) {
    if (avail >= 2 && (bytes[1] & 0xC0u) == 0x80u) {
      *out = ((u32)(c & 0x1Fu) << 6u) | (u32)(bytes[1] & 0x3Fu);
      return 2;
    }

    return 0;
  }

  if (c == 0xE0u) {
    if (avail >= 3 && bytes[1] >= 0xA0u && bytes[1] <= 0xBFu &&
        (bytes[2] & 0xC0u) == 0x80u) {
      *out = ((u32)(c & 0x0Fu) << 12u) | ((u32)(bytes[1] & 0x3Fu) << 6u) |
             (u32)(bytes[2] & 0x3Fu);
      return 3;
    }

    return 0;
  }

  if ((c >= 0xE1u && c <= 0xECu) || (c >= 0xEEu && c <= 0xEFu)) {
    if (avail >= 3 && (bytes[1] & 0xC0u) == 0x80u &&
        (bytes[2] & 0xC0u) == 0x80u) {
      *out = ((u32)(c & 0x0Fu) << 12u) | ((u32)(bytes[1] & 0x3Fu) << 6u) |
             (u32)(bytes[2] & 0x3Fu);
      return 3;
    }

    return 0;
  }

  if (c == 0xEDu) {
    if (avail >= 3 && bytes[1] >= 0x80u && bytes[1] <= 0x9Fu &&
        (bytes[2] & 0xC0u) == 0x80u) {
      *out = ((u32)(c & 0x0Fu) << 12u) | ((u32)(bytes[1] & 0x3Fu) << 6u) |
             (u32)(bytes[2] & 0x3Fu);
      return 3;
    }

    return 0;
  }

  if (c == 0xF0u) {
    if (avail >= 4 && bytes[1] >= 0x90u && bytes[1] <= 0xBFu &&
        (bytes[2] & 0xC0u) == 0x80u && (bytes[3] & 0xC0u) == 0x80u) {
      *out = ((u32)(c & 0x07u) << 18u) | ((u32)(bytes[1] & 0x3Fu) << 12u) |
             ((u32)(bytes[2] & 0x3Fu) << 6u) | (u32)(bytes[3] & 0x3Fu);
      return 4;
    }

    return 0;
  }

  if (c >= 0xF1u && c <= 0xF3u) {
    if (avail >= 4 && (bytes[1] & 0xC0u) == 0x80u &&
        (bytes[2] & 0xC0u) == 0x80u && (bytes[3] & 0xC0u) == 0x80u) {
      *out = ((u32)(c & 0x07u) << 18u) | ((u32)(bytes[1] & 0x3Fu) << 12u) |
             ((u32)(bytes[2] & 0x3Fu) << 6u) | (u32)(bytes[3] & 0x3Fu);
      return 4;
    }

    return 0;
  }

  if (c == 0xF4u) {
    if (avail >= 4 && bytes[1] >= 0x80u && bytes[1] <= 0x8Fu &&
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
 * @brief Checks whether a code point is a legal XML 1.0 character.
 *
 * @pre @c cp must be a decoded Unicode scalar value.
 *
 * @param cp The code point to check.
 *
 * @return `true` when @c cp matches the XML @c Char production.
 */
static b32 xml_is_char(u32 cp) {
  return cp == 0x09u || cp == 0x0Au || cp == 0x0Du ||
         (cp >= 0x20u && cp <= 0xD7FFu) || (cp >= 0xE000u && cp <= 0xFFFDu) ||
         (cp >= 0x10000u && cp <= 0x10FFFFu);
}

//
//
//

/**
 * @brief Checks whether a code point can start an XML name.
 *
 * @pre @c cp must be a decoded Unicode scalar value.
 *
 * @param cp The code point to check.
 *
 * @return `true` when @c cp matches the XML @c NameStartChar production.
 */
static b32 xml_is_name_start(u32 cp) {
  return cp == ':' || cp == '_' || (cp >= 'A' && cp <= 'Z') ||
         (cp >= 'a' && cp <= 'z') || (cp >= 0xC0u && cp <= 0xD6u) ||
         (cp >= 0xD8u && cp <= 0xF6u) || (cp >= 0xF8u && cp <= 0x2FFu) ||
         (cp >= 0x370u && cp <= 0x37Du) || (cp >= 0x37Fu && cp <= 0x1FFFu) ||
         (cp >= 0x200Cu && cp <= 0x200Du) || (cp >= 0x2070u && cp <= 0x218Fu) ||
         (cp >= 0x2C00u && cp <= 0x2FEFu) || (cp >= 0x3001u && cp <= 0xD7FFu) ||
         (cp >= 0xF900u && cp <= 0xFDCFu) || (cp >= 0xFDF0u && cp <= 0xFFFDu) ||
         (cp >= 0x10000u && cp <= 0xEFFFFu);
}

//
//
//

/**
 * @brief Checks whether a code point can continue an XML name.
 *
 * @pre @c cp must be a decoded Unicode scalar value.
 *
 * @param cp The code point to check.
 *
 * @return `true` when @c cp matches the XML @c NameChar production.
 */
static b32 xml_is_name_char(u32 cp) {
  return xml_is_name_start(cp) || cp == '-' || cp == '.' ||
         (cp >= '0' && cp <= '9') || cp == 0xB7u ||
         (cp >= 0x300u && cp <= 0x36Fu) || (cp >= 0x203Fu && cp <= 0x2040u);
}

//
//
//

/**
 * @brief Checks whether a byte is XML whitespace.
 *
 * @param c The byte to check.
 *
 * @return `true` for space, tab, line feed, or carriage return.
 */
static b32 xml_is_ws(u8 c) {
  return c == 0x20u || c == 0x09u || c == 0x0Au || c == 0x0Du;
}

//
//
//

/**
 * @brief Checks whether a byte is an ASCII letter.
 *
 * @param c The byte to check.
 *
 * @return `true` for `A` to `Z` or `a` to `z`.
 */
static b32 xml_is_alpha(u8 c) {
  return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
}

//
//
//

/**
 * @brief Checks whether a byte is an encoding-name character after the first.
 *
 * @param c The byte to check.
 *
 * @return `true` for a letter, digit, dot, underscore, or hyphen.
 */
static b32 xml_is_enc_char(u8 c) {
  return xml_is_alpha(c) || (c >= '0' && c <= '9') || c == '.' || c == '_' ||
         c == '-';
}

//
//
//

//
//
//

/**
 * @brief Skips XML whitespace at the current position.
 *
 * @pre @c p must be valid and cannot be `null`.
 *
 * @param p The parser state.
 */
static void xml_skip_ws(xml_parser_t *p) {
  while (p->pos < p->len && xml_is_ws(p->base[p->pos]))
    p->pos++;
}

/**
 * @brief Checks whether a byte is allowed in an XML public identifier.
 *
 * @param c The byte to check.
 *
 * @return `true` when @c c matches the XML @c PubidChar production.
 */
static b32 xml_is_pubid_char(u8 c) {
  return c == 0x20u || c == '\r' || c == '\n' || xml_is_alpha(c) ||
         (c >= '0' && c <= '9') || c == '-' || c == '\'' || c == '(' ||
         c == ')' || c == '+' || c == ',' || c == '.' || c == '/' || c == ':' ||
         c == '=' || c == '?' || c == ';' || c == '!' || c == '*' || c == '#' ||
         c == '@' || c == '$' || c == '_' || c == '%';
}

//
//
//

/**
 * @brief Decodes one legal XML character from the parse buffer.
 *
 * @pre
 * - @c p must be valid and cannot be `null`.
 * - @c pos must not exceed @c p->len.
 * - @c consumed cannot be `null` and @c cp cannot be `null`.
 *
 * @param p The parser state.
 * @param pos The byte offset to decode.
 * @param consumed Receives the number of bytes consumed.
 * @param cp Receives the decoded code point.
 *
 * @return `true` when a valid UTF-8 XML character was decoded, otherwise
 * `false`.
 */
static b32 xml_decode_at(const xml_parser_t *p, u64 pos, u64 *consumed,
                         u32 *cp) {
  if (pos >= p->len)
    return false;

  u64 n = xml_utf8_decode(p->base + pos, p->len - pos, cp);
  if (n == 0 || !xml_is_char(*cp))
    return false;

  *consumed = n;
  return true;
}

//
//
//

/**
 * @brief Returns the UTF-8 encoded length of a code point.
 *
 * @pre @c cp must be a decoded Unicode scalar value.
 *
 * @param cp The code point to measure.
 *
 * @return The number of bytes needed in UTF-8 (1 to 4).
 */
static u64 xml_utf8_len(u32 cp) {
  if (cp < 0x80u)
    return 1;

  if (cp < 0x800u)
    return 2;

  if (cp < 0x10000u)
    return 3;

  return 4;
}

//
//
//

/**
 * @brief Encodes a Unicode scalar value as UTF-8 bytes.
 *
 * @pre
 * - @c cp must be a decoded Unicode scalar value.
 * - @c out must have room for at least 4 bytes and cannot be `null`.
 *
 * @param cp The code point to encode.
 * @param out The destination buffer.
 *
 * @return The number of bytes written (1 to 4).
 */
static u64 xml_encode_utf8(u32 cp, u8 *out) {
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
 * @brief Records the first error of a parse.
 *
 * @pre @c p must be valid and cannot be `null`.
 *
 * @param p The parser state.
 * @param message The static ASCII error message.
 * @param offset The byte offset in @c p->base where the error was found.
 *
 * @return Always `false`, for direct use in return statements.
 */
static b32 xml_fail(xml_parser_t *p, const cstr *message, u64 offset) {
  if (p->message == null) {
    p->message = message;
    p->offset = offset <= p->len ? offset : p->len;
  }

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
static void xml_clear_error(xml_error_t *err) {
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
 * @brief Computes a 1-based line and byte column for a decoded offset.
 *
 * @details CRLF and lone CR are treated as single line breaks, matching XML
 * line-end normalization.
 *
 * @pre
 * - @c base may be `null` only when @c offset is `0`.
 * - @c line cannot be `null` and @c column cannot be `null`.
 *
 * @param base The decoded UTF-8 text.
 * @param len The length of @c base in bytes.
 * @param offset The byte offset to locate.
 * @param line Receives the 1-based line number.
 * @param column Receives the 1-based byte column.
 */
static void xml_location(const u8 *base, u64 len, u64 offset, u32 *line,
                         u32 *column) {
  if (offset > len)
    offset = len;

  u64 l = 1;
  u64 c = 1;
  u64 i = 0;
  while (i < offset) {
    u8 ch = base[i];
    if (ch == '\r') {
      l++;
      c = 1;
      i++;

      if (i < offset && base[i] == '\n')
        i++;
    } else if (ch == '\n') {
      l++;
      c = 1;
      i++;
    } else {
      c++;
      i++;
    }
  }

  *line = (u32)l;
  *column = (u32)c;
}

//
//
//

/**
 * @brief Maps a decoded offset back to a byte offset in the original input.
 *
 * @pre
 * - @c p must be valid and cannot be `null`.
 * - @c offset must not exceed @c p->len.
 *
 * @param p The parser state.
 * @param offset The byte offset in @c p->base.
 *
 * @return The byte offset in @c p->raw.
 */
static u64 xml_raw_offset(const xml_parser_t *p, u64 offset) {
  if (!p->decoded)
    return p->bom_len + offset;

  u64 raw_i = p->bom_len;
  u64 decoded = 0;
  while (raw_i + 2u <= p->raw_len && decoded < offset) {
    u32 unit = 0;
    if (p->encoding == XML_ENCODING_UTF16LE)
      unit = (u32)p->raw[raw_i] | ((u32)p->raw[raw_i + 1u] << 8u);
    else
      unit = ((u32)p->raw[raw_i] << 8u) | (u32)p->raw[raw_i + 1u];

    u64 adv = 2;
    u32 cp = unit;
    if (unit >= 0xD800u && unit <= 0xDBFFu && raw_i + 4u <= p->raw_len) {
      u32 low = 0;
      if (p->encoding == XML_ENCODING_UTF16LE)
        low = (u32)p->raw[raw_i + 2u] | ((u32)p->raw[raw_i + 3u] << 8u);
      else
        low = ((u32)p->raw[raw_i + 2u] << 8u) | (u32)p->raw[raw_i + 3u];

      if (low >= 0xDC00u && low <= 0xDFFFu) {
        cp = 0x10000u + ((unit - 0xD800u) << 10u) + (low - 0xDC00u);
        adv = 4;
      }
    }

    decoded += xml_utf8_len(cp);
    raw_i += adv;
  }

  return raw_i;
}

//
//
//

/**
 * @brief Grows an arena-backed attribute or child array if needed.
 *
 * @pre
 * - @c p must be valid and cannot be `null`.
 * - @c elem_size must be greater than 0.
 *
 * @param p The parser state.
 * @param old The old array, or `null`.
 * @param len The number of elements used in @c old.
 * @param need The number of elements the array must hold.
 * @param elem_size The size of one element in bytes.
 * @param min_cap The first capacity to allocate when @c old is `null`.
 *
 * @return The reserved array, or `null` with the parser error set.
 */
static void *xml_array_reserve(xml_parser_t *p, void *old, u64 len, u64 need,
                               u64 elem_size, u64 min_cap) {
  u64 cap = 0;
  if (old != null) {
    cap = ((xml_array_header_t *)((u8 *)old - sizeof(xml_array_header_t)))->cap;
    if (cap >= need)
      return old;
  }

  u64 new_cap = cap ? cap : min_cap;
  while (new_cap < need) {
    if (new_cap > UINT64_MAX / 2u) {
      new_cap = need;
      break;
    }

    new_cap *= 2u;
  }

  if (new_cap > (UINT64_MAX - sizeof(xml_array_header_t)) / elem_size) {
    xml_fail(p, "document too large", p->pos);
    return null;
  }

  u64 bytes = sizeof(xml_array_header_t) + new_cap * elem_size;
  u8 *raw = arena_alloc(p->arena, u8, bytes);
  xml_array_header_t *header = (xml_array_header_t *)raw;
  header->cap = new_cap;
  header->pad = 0;

  void *data = raw + sizeof(xml_array_header_t);
  if (old != null && len > 0)
    memcpy(data, old, len * elem_size);

  return data;
}

//
//
//

/**
 * @brief Allocates a string payload from the current string slab.
 *
 * @details Every returned buffer has a spare byte at @c base[len] and writes
 * `'\0'` there, matching the \ref string invariant.
 *
 * @pre
 * - @c p must be valid and cannot be `null`.
 * - @c len cannot overflow the allocation size.
 *
 * @param p The parser state.
 * @param len The content length in bytes.
 *
 * @return The allocated buffer, or `null` with the parser error set.
 */
static u8 *xml_alloc_string(xml_parser_t *p, u64 len) {
  if (len == UINT64_MAX) {
    xml_fail(p, "document too large", p->pos);
    return null;
  }

  u64 size = len + 1u;
  if (size > p->str_left) {
    u64 chunk = p->len < XML_STRING_SLAB ? p->len : XML_STRING_SLAB;
    if (chunk < size)
      chunk = size;

    p->str_cursor = arena_alloc(p->arena, u8, chunk);
    p->str_left = chunk;
  }

  u8 *base = p->str_cursor;
  p->str_cursor += size;
  p->str_left -= size;
  base[len] = '\0';
  return base;
}

//
//
//

/**
 * @brief Allocates and zeroes one result node.
 *
 * @pre @c p must be valid and cannot be `null`.
 *
 * @param p The parser state.
 *
 * @return A zeroed node owned by the parse arena.
 */
static xml_node_t *xml_new_node(xml_parser_t *p) {
  if (p->node_block == null || p->node_used >= XML_NODE_BLOCK) {
    p->node_block = arena_alloc(p->arena, xml_node_t, XML_NODE_BLOCK);
    p->node_used = 0;
  }

  xml_node_t *node = &p->node_block[p->node_used++];
  *node = (xml_node_t){0};
  return node;
}

//
//
//

/**
 * @brief Stores a validated byte span as a slab-allocated string.
 *
 * @pre
 * - @c p must be valid and cannot be `null`.
 * - @c start + @c len must not exceed @c p->len.
 * - @c out cannot be `null`.
 *
 * @param p The parser state.
 * @param start The source offset.
 * @param len The number of bytes to copy.
 * @param out Receives the copied string.
 *
 * @return `true` on success, or `false` with the parser error set.
 */
static b32 xml_store_string(xml_parser_t *p, u64 start, u64 len, string *out) {
  u8 *buf = xml_alloc_string(p, len);
  if (buf == null)
    return false;

  if (len > 0)
    memcpy(buf, p->base + start, len);

  out->base = buf;
  out->len = len;
  return true;
}

//
//
//

/**
 * @brief Compares two strings by exact bytes.
 *
 * @pre Both arguments must be valid and cannot be `null`.
 *
 * @param a The first string.
 * @param b The second string.
 *
 * @return `true` when the lengths and bytes are equal.
 */
static b32 xml_string_eq(const string *a, const string *b) {
  if (a->len != b->len)
    return false;

  if (a->len == 0)
    return true;

  return memcmp(a->base, b->base, a->len) == 0;
}

//
//
//

/**
 * @brief Compares a string with a byte span by exact bytes.
 *
 * @pre
 * - @c s must be valid and cannot be `null`.
 * - @c bytes may be `null` only when @c len is `0`.
 *
 * @param s The string to compare.
 * @param bytes The byte span to compare.
 * @param len The length of @c bytes.
 *
 * @return `true` when the lengths and bytes are equal.
 */
static b32 xml_string_eq_span(const string *s, const u8 *bytes, u64 len) {
  if (s->len != len)
    return false;

  if (len == 0)
    return true;

  return memcmp(s->base, bytes, len) == 0;
}

//
//
//

/**
 * @brief Ensures the pending text buffer can hold extra bytes plus a spare.
 *
 * @pre
 * - @c p must be valid and cannot be `null`.
 * - @c extra must not overflow the buffer size.
 *
 * @param p The parser state.
 * @param extra The number of additional content bytes needed.
 *
 * @return `true` when capacity is available, or `false` with the parser error
 * set.
 */
static b32 xml_text_reserve(xml_parser_t *p, u64 extra) {
  if (extra > UINT64_MAX - p->text_len - 1u) {
    xml_fail(p, "document too large", p->pos);
    return false;
  }

  u64 need = p->text_len + extra + 1u;
  if (need <= p->text_cap)
    return true;

  u64 cap = p->text_cap ? p->text_cap : XML_TEXT_MIN_CAP;
  while (cap < need) {
    if (cap > UINT64_MAX / 2u) {
      cap = need;
      break;
    }

    cap *= 2u;
  }

  u8 *buf = arena_alloc(p->arena, u8, cap);
  if (p->text_len > 0)
    memcpy(buf, p->text_base, p->text_len);

  p->text_base = buf;
  p->text_cap = cap;
  return true;
}

//
//
//

/**
 * @brief Appends already decoded bytes to the pending text buffer.
 *
 * @pre
 * - @c p must be valid and cannot be `null`.
 * - @c bytes may be `null` only when @c len is `0`.
 *
 * @param p The parser state.
 * @param bytes The bytes to append.
 * @param len The number of bytes to append.
 *
 * @return `true` on success, or `false` with the parser error set.
 */
static b32 xml_text_append(xml_parser_t *p, const u8 *bytes, u64 len) {
  if (len == 0)
    return true;

  if (!xml_text_reserve(p, len))
    return false;

  memcpy(p->text_base + p->text_len, bytes, len);
  p->text_len += len;
  return true;
}

//
//
//

/**
 * @brief Appends a validated source range to pending text with CR
 * normalization.
 *
 * @details A literal CRLF pair or lone CR becomes a single LF. Other bytes are
 * copied unchanged.
 *
 * @pre
 * - @c p must be valid and cannot be `null`.
 * - @c start + @c end must not exceed @c p->len and @c start must not exceed
 *   @c end.
 *
 * @param p The parser state.
 * @param start The range start offset in @c p->base.
 * @param end The range end offset in @c p->base.
 * @param has_cr Whether the range contains a CR byte.
 *
 * @return `true` on success, or `false` with the parser error set.
 */
static b32 xml_append_text_range(xml_parser_t *p, u64 start, u64 end,
                                 b32 has_cr) {
  if (end <= start)
    return true;

  u64 len = end - start;
  if (!xml_text_reserve(p, len))
    return false;

  u8 *dst = p->text_base + p->text_len;
  if (!has_cr) {
    memcpy(dst, p->base + start, len);
    p->text_len += len;
    return true;
  }

  u64 o = 0;
  for (u64 i = start; i < end; i++) {
    u8 ch = p->base[i];
    if (ch == '\r') {
      dst[o++] = '\n';
      if (i + 1u < end && p->base[i + 1u] == '\n')
        i++;
    } else
      dst[o++] = ch;
  }

  p->text_len += o;
  return true;
}

//
//
//

/**
 * @brief Appends a child node to an element.
 *
 * @pre
 * - @c p must be valid and cannot be `null`.
 * - @c parent must be an element node and cannot be `null`.
 * - @c child must be valid and cannot be `null`.
 *
 * @param p The parser state.
 * @param parent The element receiving the child.
 * @param child The child node to append.
 *
 * @return `true` on success, or `false` with the parser error set.
 */
static b32 xml_append_child(xml_parser_t *p, xml_node_t *parent,
                            xml_node_t *child) {
  u64 len = parent->as.element.child_len;
  xml_node_t **children =
      xml_array_reserve(p, parent->as.element.children, len, len + 1u,
                        sizeof *children, XML_CHILD_MIN_CAP);
  if (children == null)
    return false;

  parent->as.element.children = children;
  children[len] = child;
  parent->as.element.child_len = len + 1u;
  return true;
}

//
//
//

/**
 * @brief Appends an attribute to an element.
 *
 * @pre
 * - @c p must be valid and cannot be `null`.
 * - @c element must be an element node and cannot be `null`.
 *
 * @param p The parser state.
 * @param element The element receiving the attribute.
 * @param attr The attribute to append.
 *
 * @return `true` on success, or `false` with the parser error set.
 */
static b32 xml_append_attr(xml_parser_t *p, xml_node_t *element,
                           xml_attr_t attr) {
  u64 len = element->as.element.attr_len;
  xml_attr_t *attrs =
      xml_array_reserve(p, element->as.element.attrs, len, len + 1u,
                        sizeof *attrs, XML_ATTR_MIN_CAP);
  if (attrs == null)
    return false;

  element->as.element.attrs = attrs;
  attrs[len] = attr;
  element->as.element.attr_len = len + 1u;
  return true;
}

//
//
//

/**
 * @brief Flushes pending text as a child text node of an element.
 *
 * @details Does nothing when no text is pending. The text node takes ownership
 * of the pending buffer, which is then detached so the parser can reuse its
 * state for the next run.
 *
 * @pre
 * - @c p must be valid and cannot be `null`.
 * - @c parent must be an element node and cannot be `null`.
 *
 * @param p The parser state.
 * @param parent The element receiving the text node.
 *
 * @return `true` on success, or `false` with the parser error set.
 */
static b32 xml_text_flush(xml_parser_t *p, xml_node_t *parent) {
  if (p->text_len == 0)
    return true;

  xml_node_t *node = xml_new_node(p);
  node->type = XML_NODE_TEXT;
  node->as.text.base = p->text_base;
  node->as.text.len = p->text_len;
  p->text_base[p->text_len] = '\0';

  if (!xml_append_child(p, parent, node))
    return false;

  p->text_base = null;
  p->text_len = 0;
  p->text_cap = 0;
  return true;
}

//
//
//

/**
 * @brief Scans an XML Name starting at a fixed offset.
 *
 * @details Validates the UTF-8 encoding and XML character rules of every name
 * character. The scan stops before the first character that is not a legal
 * name character.
 *
 * @pre
 * - @c p must be valid and cannot be `null`.
 * - @c pos must not exceed @c p->len.
 * - @c end cannot be `null`.
 *
 * @param p The parser state.
 * @param pos The offset where the name must start.
 * @param end Receives the offset just past the name.
 *
 * @return `true` when a valid name was scanned, otherwise `false`.
 */
static b32 xml_scan_name_span(const xml_parser_t *p, u64 pos, u64 *end) {
  if (pos >= p->len)
    return false;

  u8 first = p->base[pos];
  if (first < 0x80u) {
    if (!(xml_ascii_flags[first] & XML_ASCII_NAME_START))
      return false;

    pos++;
  } else {
    u64 consumed = 0;
    u32 cp = 0;
    if (!xml_decode_at(p, pos, &consumed, &cp) || !xml_is_name_start(cp))
      return false;

    pos += consumed;
  }

  while (pos < p->len) {
    u8 ch = p->base[pos];
    if (ch < 0x80u) {
      if (xml_ascii_flags[ch] & XML_ASCII_NAME_CHAR) {
        pos++;
        continue;
      }

      if (ch < 0x20u && ch != '\t' && ch != '\n' && ch != '\r')
        return false;

      break;
    }

    u64 consumed = 0;
    u32 cp = 0;
    if (!xml_decode_at(p, pos, &consumed, &cp))
      return false;

    if (!xml_is_name_char(cp))
      break;

    pos += consumed;
  }

  *end = pos;
  return true;
}

//
//
//

/**
 * @brief Parses and stores an XML Name at the current position.
 *
 * @pre
 * - @c p must be valid and cannot be `null`.
 * - @c out cannot be `null`.
 *
 * @param p The parser state.
 * @param out Receives the copied name.
 *
 * @return `true` on success, or `false` with the parser error set.
 */
static b32 xml_parse_name(xml_parser_t *p, string *out) {
  u64 start = p->pos;
  u64 end = 0;
  if (!xml_scan_name_span(p, start, &end))
    return xml_fail(p, "invalid name", start);

  p->pos = end;
  return xml_store_string(p, start, end - start, out);
}

//
//
//

/**
 * @brief Returns the numeric value of a hexadecimal digit.
 *
 * @param c The byte to inspect.
 *
 * @return The value in the range 0 to 15, or `-1` when @c c is not a hex
 * digit.
 */
static i32 xml_hex_value(u8 c) {
  if (c >= '0' && c <= '9')
    return (i32)(c - '0');

  if (c >= 'a' && c <= 'f')
    return (i32)(c - 'a' + 10);

  if (c >= 'A' && c <= 'F')
    return (i32)(c - 'A' + 10);

  return -1;
}

//
//
//

/**
 * @brief Decodes a predefined or numeric character reference.
 *
 * @details The parser position must point at `&`. On success the position
 * advances past the terminating `;` and the decoded UTF-8 character is written
 * to @c out. Custom entities are always rejected.
 *
 * @pre
 * - @c p must be valid and cannot be `null`.
 * - @c out must have room for 4 bytes and cannot be `null`.
 * - @c out_len cannot be `null`.
 *
 * @param p The parser state.
 * @param out Receives the decoded UTF-8 character.
 * @param out_len Receives the number of bytes written.
 *
 * @return `true` on success, or `false` with the parser error set.
 */
static b32 xml_decode_reference(xml_parser_t *p, u8 out[4], u64 *out_len) {
  u64 start = p->pos;
  p->pos++;

  if (p->pos >= p->len)
    return xml_fail(p, "unterminated entity reference", start);

  u8 head = p->base[p->pos];
  u64 avail = p->len - p->pos;
  if (head == 'a') {
    if (avail >= 4u && memcmp(p->base + p->pos, "amp;", 4u) == 0) {
      p->pos += 4u;
      out[0] = '&';
      *out_len = 1;
      return true;
    }

    if (avail >= 5u && memcmp(p->base + p->pos, "apos;", 5u) == 0) {
      p->pos += 5u;
      out[0] = '\'';
      *out_len = 1;
      return true;
    }
  } else if (head == 'l') {
    if (avail >= 3u && memcmp(p->base + p->pos, "lt;", 3u) == 0) {
      p->pos += 3u;
      out[0] = '<';
      *out_len = 1;
      return true;
    }
  } else if (head == 'g') {
    if (avail >= 3u && memcmp(p->base + p->pos, "gt;", 3u) == 0) {
      p->pos += 3u;
      out[0] = '>';
      *out_len = 1;
      return true;
    }
  } else if (head == 'q')
    if (avail >= 5u && memcmp(p->base + p->pos, "quot;", 5u) == 0) {
      p->pos += 5u;
      out[0] = '"';
      *out_len = 1;
      return true;
    }

  if (p->base[p->pos] == '#') {
    p->pos++;
    u32 base = 10;
    if (p->pos < p->len && p->base[p->pos] == 'x') {
      base = 16;
      p->pos++;
    }

    u64 digits_at = p->pos;
    u64 value = 0;
    b32 saw_digit = false;
    while (p->pos < p->len) {
      u8 ch = p->base[p->pos];
      i32 digit;
      if (base == 16)
        digit = xml_hex_value(ch);
      else
        digit = (ch >= '0' && ch <= '9') ? (i32)(ch - '0') : -1;

      if (digit < 0)
        break;

      u64 d = (u64)digit;
      if (value > (UINT64_MAX - d) / base)
        return xml_fail(p, "invalid character reference", digits_at);

      value = value * base + d;
      saw_digit = true;
      p->pos++;
    }

    if (!saw_digit)
      return xml_fail(p, "invalid character reference", digits_at);

    if (p->pos >= p->len || p->base[p->pos] != ';')
      return xml_fail(p, "unterminated character reference", start);

    p->pos++;
    if (value > 0x10FFFFu || !xml_is_char((u32)value))
      return xml_fail(p, "invalid character reference", start);

    *out_len = xml_encode_utf8((u32)value, out);
    return true;
  }

  u64 name_start = p->pos;
  u64 name_end = 0;
  if (!xml_scan_name_span(p, name_start, &name_end))
    return xml_fail(p, "invalid entity reference", name_start);

  if (name_end >= p->len || p->base[name_end] != ';')
    return xml_fail(p, "unterminated entity reference", name_start);

  u64 name_len = name_end - name_start;
  u8 ch = 0;
  if (name_len == 3 && memcmp(p->base + name_start, "amp", 3) == 0)
    ch = '&';
  else if (name_len == 2 && memcmp(p->base + name_start, "lt", 2) == 0)
    ch = '<';
  else if (name_len == 2 && memcmp(p->base + name_start, "gt", 2) == 0)
    ch = '>';
  else if (name_len == 4 && memcmp(p->base + name_start, "quot", 4) == 0)
    ch = '"';
  else if (name_len == 4 && memcmp(p->base + name_start, "apos", 4) == 0)
    ch = '\'';
  else
    return xml_fail(p, "unknown entity reference", name_start);

  p->pos = name_end + 1u;
  out[0] = ch;
  *out_len = 1;
  return true;
}

//
//
//

/**
 * @brief Validates and skips a comment.
 *
 * @pre @c p must be valid and cannot be `null`, and @c p->pos must point at
 * `<!--`.
 *
 * @param p The parser state.
 *
 * @return `true` on success, or `false` with the parser error set.
 */
static b32 xml_skip_comment(xml_parser_t *p) {
  u64 start = p->pos;
  p->pos += 4u;
  while (p->pos < p->len) {
    if (p->base[p->pos] == '-') {
      if (p->len - p->pos >= 2u && p->base[p->pos + 1u] == '-') {
        if (p->len - p->pos >= 3u && p->base[p->pos + 2u] == '>') {
          p->pos += 3u;
          return true;
        }

        return xml_fail(p, "invalid comment", p->pos + 2u);
      }

      p->pos++;
      continue;
    }

    u64 consumed = 0;
    u32 cp = 0;
    if (!xml_decode_at(p, p->pos, &consumed, &cp))
      return xml_fail(p, "invalid character in comment", p->pos);

    p->pos += consumed;
  }

  return xml_fail(p, "unterminated comment", start);
}

//
//
//

/**
 * @brief Validates and skips a processing instruction.
 *
 * @details The target is validated as an XML Name and a target equal to `xml`
 * in any case is rejected as reserved.
 *
 * @pre @c p must be valid and cannot be `null`, and @c p->pos must point at
 * `<?`.
 *
 * @param p The parser state.
 *
 * @return `true` on success, or `false` with the parser error set.
 */
static b32 xml_skip_pi(xml_parser_t *p) {
  u64 start = p->pos;
  p->pos += 2u;

  u64 name_start = p->pos;
  u64 name_end = 0;
  if (!xml_scan_name_span(p, name_start, &name_end))
    return xml_fail(p, "invalid processing instruction target", name_start);

  u64 name_len = name_end - name_start;
  if (name_len == 3) {
    u8 a = p->base[name_start] | 0x20u;
    u8 b = p->base[name_start + 1u] | 0x20u;
    u8 c = p->base[name_start + 2u] | 0x20u;
    if (a == 'x' && b == 'm' && c == 'l')
      return xml_fail(p, "reserved processing instruction target", name_start);
  }

  p->pos = name_end;
  if (p->len - p->pos >= 2u && p->base[p->pos] == '?' &&
      p->base[p->pos + 1u] == '>') {
    p->pos += 2u;
    return true;
  }

  if (p->pos >= p->len)
    return xml_fail(p, "unterminated processing instruction", start);

  if (!xml_is_ws(p->base[p->pos]))
    return xml_fail(p, "invalid processing instruction", p->pos);

  while (p->pos < p->len) {
    if (p->len - p->pos >= 2u && p->base[p->pos] == '?' &&
        p->base[p->pos + 1u] == '>') {
      p->pos += 2u;
      return true;
    }

    u64 consumed = 0;
    u32 cp = 0;
    if (!xml_decode_at(p, p->pos, &consumed, &cp))
      return xml_fail(p, "invalid character in processing instruction", p->pos);

    p->pos += consumed;
  }

  return xml_fail(p, "unterminated processing instruction", start);
}

//
//
//

/**
 * @brief Parses a CDATA section and appends its content to pending text.
 *
 * @pre @c p must be valid and cannot be `null`, and @c p->pos must point at
 * `<![CDATA[`.
 *
 * @param p The parser state.
 *
 * @return `true` on success, or `false` with the parser error set.
 */
static b32 xml_parse_cdata(xml_parser_t *p) {
  u64 start = p->pos;
  p->pos += 9u;
  u64 content_start = p->pos;
  b32 has_cr = false;

  while (p->pos < p->len) {
    if (p->base[p->pos] == ']' && p->len - p->pos >= 3u &&
        p->base[p->pos + 1u] == ']' && p->base[p->pos + 2u] == '>') {
      u64 content_end = p->pos;
      p->pos += 3u;
      return xml_append_text_range(p, content_start, content_end, has_cr);
    }

    u8 ch = p->base[p->pos];
    if (ch == '\r') {
      has_cr = true;
      p->pos++;
      continue;
    }

    if (ch < 0x20u && ch != '\t' && ch != '\n')
      return xml_fail(p, "invalid character in CDATA section", p->pos);

    if (ch >= 0x80u) {
      u64 consumed = 0;
      u32 cp = 0;
      if (!xml_decode_at(p, p->pos, &consumed, &cp))
        return xml_fail(p, "invalid character in CDATA section", p->pos);

      p->pos += consumed;
      continue;
    }

    p->pos++;
  }

  return xml_fail(p, "unterminated CDATA section", start);
}

//
//
//

/**
 * @brief Parses a literal character data run into pending text.
 *
 * @details Scans up to the next `<` or `&`, validates UTF-8 and XML character
 * rules, rejects a literal `]]>`, and normalizes CRLF and CR to LF. The parser
 * position is left at the delimiter or at the end of input.
 *
 * @pre
 * - @c p must be valid and cannot be `null`.
 * - @c parent must be a valid element node and cannot be `null`.
 * - @c p->pos must not point at `<` or `&` unless it is at the end of input.
 *
 * @param p The parser state.
 * @param parent The element that owns a directly stored text node.
 *
 * @return `true` on success, or `false` with the parser error set.
 */
static b32 xml_parse_text(xml_parser_t *p, xml_node_t *parent) {
  u64 start = p->pos;
  u64 i = start;
  b32 has_cr = false;

  while (i < p->len) {
    u8 ch = p->base[i];
    if (ch < 0x80u && (xml_ascii_flags[ch] & XML_ASCII_TEXT_PLAIN)) {
      i++;
      continue;
    }

    if (ch == '<' || ch == '&')
      break;

    if (ch == ']') {
      if (i + 2u < p->len && p->base[i + 1u] == ']' && p->base[i + 2u] == '>')
        return xml_fail(p, "unexpected ']]>' in character data", i + 2u);

      i++;
      continue;
    }

    if (ch == '\r') {
      has_cr = true;
      i++;
      continue;
    }

    if (ch < 0x20u) {
      if (ch != '\t' && ch != '\n')
        return xml_fail(p, "invalid character in character data", i);

      i++;
      continue;
    }

    if (ch >= 0x80u) {
      u64 consumed = 0;
      u32 cp = 0;
      if (!xml_decode_at(p, i, &consumed, &cp))
        return xml_fail(p, "invalid UTF-8 or XML character", i);

      i += consumed;
      continue;
    }

    i++;
  }

  // Comments, PIs, and CDATA retain pending text so adjacent runs coalesce.
  if (p->text_len == 0 && !has_cr && i < p->len && p->base[i] == '<' &&
      i + 1u < p->len && p->base[i + 1u] != '!' && p->base[i + 1u] != '?') {
    xml_node_t *node = xml_new_node(p);
    node->type = XML_NODE_TEXT;
    if (!xml_store_string(p, start, i - start, &node->as.text))
      return false;

    if (!xml_append_child(p, parent, node))
      return false;

    p->pos = i;
    return true;
  }

  if (!xml_append_text_range(p, start, i, has_cr))
    return false;

  p->pos = i;
  return true;
}

//
//
//

/**
 * @brief Parses one quoted attribute value.
 *
 * @details Validates UTF-8 and XML character rules, rejects literal `<`,
 * decodes references, normalizes literal CRLF, CR, LF, and tab to a space, and
 * leaves character references untouched. The parser position advances past
 * the closing quote.
 *
 * @pre
 * - @c p must be valid and cannot be `null`.
 * - @c p->pos must point at `"` or `'`.
 * - @c out cannot be `null`.
 *
 * @param p The parser state.
 * @param out Receives the normalized attribute value.
 *
 * @return `true` on success, or `false` with the parser error set.
 */
static b32 xml_parse_attr_value(xml_parser_t *p, string *out) {
  u64 quote_at = p->pos;
  u8 quote = p->base[quote_at];
  p->pos++;
  u64 start = p->pos;
  u64 i = start;
  b32 special = false;

  while (i < p->len) {
    u8 ch = p->base[i];
    if (ch < 0x80u && (xml_ascii_flags[ch] & XML_ASCII_ATTR_PLAIN)) {
      i++;
      continue;
    }

    if (ch == quote)
      break;

    if (ch == '<')
      return xml_fail(p, "invalid character in attribute value", i);

    if (ch == '&' || ch == '\t' || ch == '\n' || ch == '\r')
      special = true;

    if (ch == '\r') {
      i++;
      continue;
    }

    if (ch < 0x20u) {
      if (ch != '\t' && ch != '\n')
        return xml_fail(p, "invalid character in attribute value", i);

      i++;
      continue;
    }

    if (ch >= 0x80u) {
      u64 consumed = 0;
      u32 cp = 0;
      if (!xml_decode_at(p, i, &consumed, &cp))
        return xml_fail(p, "invalid UTF-8 or XML character", i);

      i += consumed;
      continue;
    }

    i++;
  }

  if (i >= p->len)
    return xml_fail(p, "unterminated attribute value", quote_at);

  u64 end = i;
  if (!special) {
    if (!xml_store_string(p, start, end - start, out))
      return false;

    p->pos = end + 1u;
    return true;
  }

  u64 size = end - start;
  u8 *buf = xml_alloc_string(p, size);
  if (buf == null)
    return false;

  u64 o = 0;
  u64 j = start;
  while (j < end) {
    u8 ch = p->base[j];
    if (ch == '&') {
      p->pos = j;
      u8 ref[4];
      u64 ref_len = 0;
      if (!xml_decode_reference(p, ref, &ref_len))
        return false;

      for (u64 k = 0; k < ref_len; k++)
        buf[o++] = ref[k];

      j = p->pos;
      continue;
    }

    if (ch == '\r') {
      if (j + 1u < end && p->base[j + 1u] == '\n')
        j++;

      buf[o++] = ' ';
      j++;
      continue;
    }

    if (ch == '\n' || ch == '\t') {
      buf[o++] = ' ';
      j++;
      continue;
    }

    buf[o++] = ch;
    j++;
  }

  buf[o] = '\0';
  out->base = buf;
  out->len = o;
  p->pos = end + 1u;
  return true;
}

//
//
//

/**
 * @brief Returns whether the input at the current position starts with a
 * literal.
 *
 * @pre
 * - @c p must be valid and cannot be `null`.
 * - @c p->pos must not exceed @c p->len.
 *
 * @param p The parser state.
 * @param lit The NUL-terminated ASCII literal to match.
 *
 * @return `true` when the literal is present at @c p->pos.
 */
static b32 xml_match_literal(const xml_parser_t *p, const cstr *lit) {
  u64 n = (u64)strlen(lit);
  return p->len - p->pos >= n && memcmp(p->base + p->pos, lit, n) == 0;
}

//
//
//

/**
 * @brief Consumes a literal at the current position when it matches.
 *
 * @pre @c p must be valid and cannot be `null`.
 *
 * @param p The parser state.
 * @param lit The NUL-terminated ASCII literal to consume.
 *
 * @return `true` when consumed, otherwise `false` with the position unchanged.
 */
static b32 xml_consume_literal(xml_parser_t *p, const cstr *lit) {
  if (!xml_match_literal(p, lit))
    return false;

  p->pos += (u64)strlen(lit);
  return true;
}

//
//
//

/**
 * @brief Consumes a literal that must be followed by XML whitespace.
 *
 * @pre @c p must be valid and cannot be `null`.
 *
 * @param p The parser state.
 * @param lit The NUL-terminated ASCII literal to consume.
 *
 * @return `true` when consumed, otherwise `false` without changing the
 * position.
 */
static b32 xml_consume_spaced_literal(xml_parser_t *p, const cstr *lit) {
  u64 n = (u64)strlen(lit);
  if (p->len - p->pos <= n || memcmp(p->base + p->pos, lit, n) != 0)
    return false;

  if (!xml_is_ws(p->base[p->pos + n]))
    return false;

  p->pos += n;
  return true;
}

//
//
//

/**
 * @brief Compares bytes with an ASCII literal ignoring ASCII case.
 *
 * @pre
 * - @c bytes must be valid and cannot be `null`.
 * - @c lit must be valid and NUL-terminated.
 *
 * @param bytes The bytes to compare.
 * @param len The number of bytes in @c bytes.
 * @param lit The ASCII literal to compare against.
 *
 * @return `true` when the lengths and letters match ignoring case.
 */
static b32 xml_ascii_case_eq(const u8 *bytes, u64 len, const cstr *lit) {
  if ((u64)strlen(lit) != len)
    return false;

  for (u64 i = 0; i < len; i++) {
    u8 a = bytes[i];
    u8 b = (u8)lit[i];
    if (a >= 'A' && a <= 'Z')
      a = (u8)(a + ('a' - 'A'));

    if (b >= 'A' && b <= 'Z')
      b = (u8)(b + ('a' - 'A'));

    if (a != b)
      return false;
  }

  return true;
}

//
//
//

/**
 * @brief Parses the `=` between an XML declaration or attribute name and value.
 *
 * @details Skips optional XML whitespace before and after the `=`.
 *
 * @pre @c p must be valid and cannot be `null`.
 *
 * @param p The parser state.
 *
 * @return `true` on success, or `false` with the parser error set.
 */
static b32 xml_parse_eq(xml_parser_t *p) {
  xml_skip_ws(p);
  if (p->pos >= p->len || p->base[p->pos] != '=')
    return xml_fail(p, "expected '='", p->pos);

  p->pos++;
  xml_skip_ws(p);
  return true;
}

//
//
//

/**
 * @brief Validates and skips a quoted DTD literal.
 *
 * @details The literal may contain any XML character except its opening quote.
 * Character references are not decoded.
 *
 * @pre
 * - @c p must be valid and cannot be `null`.
 * - @c p->pos must point at `"` or `'`.
 *
 * @param p The parser state.
 *
 * @return `true` on success, or `false` with the parser error set.
 */
static b32 xml_skip_quoted_literal(xml_parser_t *p) {
  u64 start = p->pos;
  u8 quote = p->base[p->pos++];
  while (p->pos < p->len) {
    if (p->base[p->pos] == quote) {
      p->pos++;
      return true;
    }

    u64 consumed = 0;
    u32 cp = 0;
    if (!xml_decode_at(p, p->pos, &consumed, &cp))
      return xml_fail(p, "invalid character in literal", p->pos);

    p->pos += consumed;
  }

  return xml_fail(p, "unterminated literal", start);
}

//
//
//

/**
 * @brief Validates and skips a quoted XML public identifier literal.
 *
 * @pre
 * - @c p must be valid and cannot be `null`.
 * - @c p->pos must point at `"` or `'`.
 *
 * @param p The parser state.
 *
 * @return `true` on success, or `false` with the parser error set.
 */
static b32 xml_skip_pubid_literal(xml_parser_t *p) {
  u64 start = p->pos;
  u8 quote = p->base[p->pos++];
  while (p->pos < p->len) {
    u8 ch = p->base[p->pos];
    if (ch == quote) {
      p->pos++;
      return true;
    }

    if (!xml_is_pubid_char(ch))
      return xml_fail(p, "invalid public identifier", p->pos);

    p->pos++;
  }

  return xml_fail(p, "unterminated literal", start);
}

//
//
//

/**
 * @brief Validates and skips a DOCTYPE internal subset.
 *
 * @details Validates comments, processing instructions, parameter entity
 * references, and the outer shape of `ELEMENT`, `ATTLIST`, `ENTITY`, and
 * `NOTATION` declarations. Declarations are not interpreted and no entity
 * table is built.
 *
 * @pre @c p must be valid and cannot be `null`, and @c p->pos must point at
 * the opening `[`.
 *
 * @param p The parser state.
 *
 * @return `true` on success, or `false` with the parser error set.
 */
static b32 xml_skip_internal_subset(xml_parser_t *p) {
  u64 start = p->pos;
  p->pos++;

  for (;;) {
    if (p->pos >= p->len)
      return xml_fail(p, "unterminated DOCTYPE", start);

    u8 ch = p->base[p->pos];
    if (ch == ']') {
      p->pos++;
      return true;
    }

    if (xml_is_ws(ch)) {
      xml_skip_ws(p);
      continue;
    }

    if (ch == '%') {
      p->pos++;
      u64 name_start = p->pos;
      u64 name_end = 0;
      if (!xml_scan_name_span(p, p->pos, &name_end))
        return xml_fail(p, "invalid parameter entity reference", name_start);

      p->pos = name_end;
      if (p->pos >= p->len || p->base[p->pos] != ';')
        return xml_fail(p, "unterminated parameter entity reference",
                        name_start);

      p->pos++;
      continue;
    }

    if (p->len - p->pos >= 4u && memcmp(p->base + p->pos, "<!--", 4) == 0) {
      if (!xml_skip_comment(p))
        return false;

      continue;
    }

    if (p->len - p->pos >= 2u && p->base[p->pos] == '<' &&
        p->base[p->pos + 1u] == '?') {
      if (!xml_skip_pi(p))
        return false;

      continue;
    }

    if (p->len - p->pos >= 2u && p->base[p->pos] == '<' &&
        p->base[p->pos + 1u] == '!') {
      u64 decl_start = p->pos;
      p->pos += 2u;
      if (!xml_consume_spaced_literal(p, "ELEMENT") &&
          !xml_consume_spaced_literal(p, "ATTLIST") &&
          !xml_consume_spaced_literal(p, "ENTITY") &&
          !xml_consume_spaced_literal(p, "NOTATION"))
        return xml_fail(p, "invalid DTD declaration", decl_start);

      for (;;) {
        if (p->pos >= p->len)
          return xml_fail(p, "unterminated DTD declaration", decl_start);

        u8 dch = p->base[p->pos];
        if (dch == '>') {
          p->pos++;
          break;
        }

        if (dch == '<' || dch == ']')
          return xml_fail(p, "invalid DTD declaration", p->pos);

        if (dch == '"' || dch == '\'') {
          if (!xml_skip_quoted_literal(p))
            return false;

          continue;
        }

        u64 consumed = 0;
        u32 cp = 0;
        if (!xml_decode_at(p, p->pos, &consumed, &cp))
          return xml_fail(p, "invalid character in DTD declaration", p->pos);

        p->pos += consumed;
      }

      continue;
    }

    return xml_fail(p, "invalid DOCTYPE internal subset", p->pos);
  }
}

//
//
//

/**
 * @brief Validates and skips a complete DOCTYPE declaration.
 *
 * @details Handles the declaration name, optional `SYSTEM` or `PUBLIC`
 * external identifier, and optional internal subset. External resources are
 * never fetched.
 *
 * @pre @c p must be valid and cannot be `null`, and @c p->pos must point at
 * `<!DOCTYPE`.
 *
 * @param p The parser state.
 *
 * @return `true` on success, or `false` with the parser error set.
 */
static b32 xml_skip_doctype(xml_parser_t *p) {
  p->pos += 9u;

  if (p->pos >= p->len || !xml_is_ws(p->base[p->pos]))
    return xml_fail(p, "malformed DOCTYPE", p->pos);

  xml_skip_ws(p);
  u64 name_start = p->pos;
  u64 name_end = 0;
  if (!xml_scan_name_span(p, name_start, &name_end))
    return xml_fail(p, "malformed DOCTYPE", name_start);

  p->pos = name_end;
  xml_skip_ws(p);

  if (xml_consume_spaced_literal(p, "SYSTEM")) {
    xml_skip_ws(p);
    if (p->pos >= p->len || (p->base[p->pos] != '"' && p->base[p->pos] != '\''))
      return xml_fail(p, "malformed DOCTYPE", p->pos);

    if (!xml_skip_quoted_literal(p))
      return false;
  } else if (xml_consume_spaced_literal(p, "PUBLIC")) {
    xml_skip_ws(p);
    if (p->pos >= p->len || (p->base[p->pos] != '"' && p->base[p->pos] != '\''))
      return xml_fail(p, "malformed DOCTYPE", p->pos);

    if (!xml_skip_pubid_literal(p))
      return false;

    if (p->pos >= p->len || !xml_is_ws(p->base[p->pos]))
      return xml_fail(p, "malformed DOCTYPE", p->pos);

    xml_skip_ws(p);
    if (p->pos >= p->len || (p->base[p->pos] != '"' && p->base[p->pos] != '\''))
      return xml_fail(p, "malformed DOCTYPE", p->pos);

    if (!xml_skip_quoted_literal(p))
      return false;
  }

  xml_skip_ws(p);
  if (p->pos < p->len && p->base[p->pos] == '[') {
    if (!xml_skip_internal_subset(p))
      return false;

    xml_skip_ws(p);
  }

  if (p->pos >= p->len || p->base[p->pos] != '>')
    return xml_fail(p, "malformed DOCTYPE", p->pos);

  p->pos++;
  return true;
}

//
//
//

/**
 * @brief Checks a declared encoding name against the detected input encoding.
 *
 * @details Accepts `UTF-8`, `UTF-16`, `UTF-16LE`, and `UTF-16BE` ignoring ASCII
 * case, and rejects names that do not match the actual input encoding.
 *
 * @pre
 * - @c p must be valid and cannot be `null`.
 * - @c start + @c len must not exceed @c p->len.
 *
 * @param p The parser state.
 * @param start The offset of the declared encoding name.
 * @param len The length of the declared encoding name.
 *
 * @return `true` when supported and consistent, or `false` with the parser
 * error set.
 */
static b32 xml_check_encoding_name(xml_parser_t *p, u64 start, u64 len) {
  const u8 *bytes = p->base + start;
  if (xml_ascii_case_eq(bytes, len, "UTF-8")) {
    if (p->encoding != XML_ENCODING_UTF8)
      return xml_fail(p, "encoding mismatch", start);

    return true;
  }

  if (xml_ascii_case_eq(bytes, len, "UTF-16")) {
    if (p->encoding == XML_ENCODING_UTF8)
      return xml_fail(p, "encoding mismatch", start);

    return true;
  }

  if (xml_ascii_case_eq(bytes, len, "UTF-16LE")) {
    if (p->encoding != XML_ENCODING_UTF16LE)
      return xml_fail(p, "encoding mismatch", start);

    return true;
  }

  if (xml_ascii_case_eq(bytes, len, "UTF-16BE")) {
    if (p->encoding != XML_ENCODING_UTF16BE)
      return xml_fail(p, "encoding mismatch", start);

    return true;
  }

  return xml_fail(p, "unsupported encoding", start);
}

//
//
//

/**
 * @brief Parses the XML declaration at the start of a document.
 *
 * @details Enforces the XML 1.0 declaration grammar: `version="1.0"` first,
 * then optional `encoding` and `standalone` attributes in that order. XML 1.1
 * and unsupported or mismatched encoding names are rejected.
 *
 * @pre @c p must be valid and cannot be `null`, and @c p->pos must point at
 * `<?xml`.
 *
 * @param p The parser state.
 *
 * @return `true` on success, or `false` with the parser error set.
 */
static b32 xml_parse_xml_decl(xml_parser_t *p) {
  u64 start = p->pos;
  p->pos += 5u;

  if (p->pos >= p->len || !xml_is_ws(p->base[p->pos]))
    return xml_fail(p, "invalid XML declaration", p->pos);

  xml_skip_ws(p);
  if (!xml_consume_literal(p, "version"))
    return xml_fail(p, "invalid XML declaration", p->pos);

  if (!xml_parse_eq(p))
    return false;

  if (p->pos >= p->len || (p->base[p->pos] != '"' && p->base[p->pos] != '\''))
    return xml_fail(p, "invalid XML declaration", p->pos);

  u8 quote = p->base[p->pos++];
  u64 version_at = p->pos;
  while (p->pos < p->len && p->base[p->pos] != quote)
    p->pos++;

  if (p->pos >= p->len)
    return xml_fail(p, "unterminated XML declaration", start);

  u64 version_len = p->pos - version_at;
  p->pos++;
  if (version_len != 3u || memcmp(p->base + version_at, "1.0", 3) != 0)
    return xml_fail(p, "unsupported XML version", version_at);

  b32 saw_encoding = false;
  b32 saw_standalone = false;
  for (;;) {
    if (p->pos >= p->len)
      return xml_fail(p, "unterminated XML declaration", start);

    if (p->len - p->pos >= 2u && p->base[p->pos] == '?' &&
        p->base[p->pos + 1u] == '>') {
      p->pos += 2u;
      return true;
    }

    if (!xml_is_ws(p->base[p->pos]))
      return xml_fail(p, "invalid XML declaration", p->pos);

    xml_skip_ws(p);
    if (p->pos >= p->len)
      return xml_fail(p, "unterminated XML declaration", start);

    if (p->len - p->pos >= 2u && p->base[p->pos] == '?' &&
        p->base[p->pos + 1u] == '>') {
      p->pos += 2u;
      return true;
    }

    if (!saw_encoding && !saw_standalone &&
        xml_consume_literal(p, "encoding")) {
      saw_encoding = true;
      p->saw_encoding = true;
      if (!xml_parse_eq(p))
        return false;

      if (p->pos >= p->len ||
          (p->base[p->pos] != '"' && p->base[p->pos] != '\''))
        return xml_fail(p, "invalid XML declaration", p->pos);

      u8 enc_quote = p->base[p->pos++];
      u64 enc_at = p->pos;
      if (p->pos >= p->len || !xml_is_alpha(p->base[p->pos]))
        return xml_fail(p, "invalid encoding name", p->pos);

      p->pos++;
      while (p->pos < p->len && p->base[p->pos] != enc_quote) {
        if (!xml_is_enc_char(p->base[p->pos]))
          return xml_fail(p, "invalid encoding name", p->pos);

        p->pos++;
      }

      if (p->pos >= p->len)
        return xml_fail(p, "unterminated XML declaration", start);

      u64 enc_len = p->pos - enc_at;
      p->pos++;
      if (!xml_check_encoding_name(p, enc_at, enc_len))
        return false;

      continue;
    }

    if (!saw_standalone && xml_consume_literal(p, "standalone")) {
      saw_standalone = true;
      if (!xml_parse_eq(p))
        return false;

      if (p->pos >= p->len ||
          (p->base[p->pos] != '"' && p->base[p->pos] != '\''))
        return xml_fail(p, "invalid XML declaration", p->pos);

      u8 sd_quote = p->base[p->pos++];
      u64 sd_at = p->pos;
      while (p->pos < p->len && p->base[p->pos] != sd_quote)
        p->pos++;

      if (p->pos >= p->len)
        return xml_fail(p, "unterminated XML declaration", start);

      u64 sd_len = p->pos - sd_at;
      p->pos++;
      b32 yes = sd_len == 3u && memcmp(p->base + sd_at, "yes", 3) == 0;
      b32 no = sd_len == 2u && memcmp(p->base + sd_at, "no", 2) == 0;
      if (!yes && !no)
        return xml_fail(p, "invalid standalone value", sd_at);

      continue;
    }

    return xml_fail(p, "invalid XML declaration", p->pos);
  }
}

//
//
//

/**
 * @brief Parses an element and its descendants.
 *
 * @details Parses a start tag, attributes, and either a self-closing end or the
 * element content up to the matching end tag. Pending text is flushed before a
 * child element opens and before the end tag is accepted.
 *
 * @pre
 * - @c p must be valid and cannot be `null`.
 * - @c p->pos must point at `<`.
 * - @c depth must be less than \ref XML_MAX_DEPTH for a legal element.
 *
 * @param p The parser state.
 * @param depth The zero-based element depth.
 *
 * @return The parsed element, or `null` with the parser error set.
 */
static xml_node_t *xml_parse_element(xml_parser_t *p, u64 depth) {
  u64 tag_start = p->pos;
  if (depth >= XML_MAX_DEPTH) {
    xml_fail(p, "maximum nesting depth exceeded", tag_start);
    return null;
  }

  p->pos++;
  xml_node_t *node = xml_new_node(p);
  node->type = XML_NODE_ELEMENT;
  if (!xml_parse_name(p, &node->as.element.name))
    return null;

  for (;;) {
    if (p->pos >= p->len) {
      xml_fail(p, "unterminated start tag", tag_start);
      return null;
    }

    u8 ch = p->base[p->pos];
    if (ch == '>') {
      p->pos++;
      break;
    }

    if (ch == '/') {
      if (p->len - p->pos < 2u || p->base[p->pos + 1u] != '>') {
        xml_fail(p, "invalid start tag", p->pos);
        return null;
      }

      p->pos += 2u;
      return node;
    }

    if (!xml_is_ws(ch)) {
      xml_fail(p, "invalid start tag", p->pos);
      return null;
    }

    xml_skip_ws(p);
    if (p->pos >= p->len) {
      xml_fail(p, "unterminated start tag", tag_start);
      return null;
    }

    ch = p->base[p->pos];
    if (ch == '>') {
      p->pos++;
      break;
    }

    if (ch == '/') {
      if (p->len - p->pos < 2u || p->base[p->pos + 1u] != '>') {
        xml_fail(p, "invalid start tag", p->pos);
        return null;
      }

      p->pos += 2u;
      return node;
    }

    u64 name_start = p->pos;
    string attr_name;
    if (!xml_parse_name(p, &attr_name))
      return null;

    for (u64 i = 0; i < node->as.element.attr_len; i++)
      if (xml_string_eq(&node->as.element.attrs[i].name, &attr_name)) {
        xml_fail(p, "duplicate attribute", name_start);
        return null;
      }

    if (!xml_parse_eq(p))
      return null;

    if (p->pos >= p->len ||
        (p->base[p->pos] != '"' && p->base[p->pos] != '\'')) {
      xml_fail(p, "expected quoted attribute value", p->pos);
      return null;
    }

    string attr_value;
    if (!xml_parse_attr_value(p, &attr_value))
      return null;

    xml_attr_t attr = {.name = attr_name, .value = attr_value};
    if (!xml_append_attr(p, node, attr))
      return null;
  }

  for (;;) {
    if (p->pos >= p->len) {
      xml_fail(p, "unterminated element", tag_start);
      return null;
    }

    u8 ch = p->base[p->pos];
    if (ch == '<') {
      u8 next = 0;
      if (p->len - p->pos >= 2u)
        next = p->base[p->pos + 1u];

      if (next == '/') {
        if (!xml_text_flush(p, node))
          return null;

        p->pos += 2u;
        u64 name_start = p->pos;
        u64 name_end = 0;
        if (!xml_scan_name_span(p, name_start, &name_end)) {
          xml_fail(p, "invalid end tag", name_start);
          return null;
        }

        if (!xml_string_eq_span(&node->as.element.name, p->base + name_start,
                                name_end - name_start)) {
          xml_fail(p, "mismatched end tag", name_start);
          return null;
        }

        p->pos = name_end;
        xml_skip_ws(p);
        if (p->pos >= p->len || p->base[p->pos] != '>') {
          xml_fail(p, "invalid end tag", p->pos);
          return null;
        }

        p->pos++;
        return node;
      }

      if (next == '!') {
        if (p->len - p->pos >= 4u && memcmp(p->base + p->pos, "<!--", 4) == 0) {
          if (!xml_skip_comment(p))
            return null;

          continue;
        }

        if (p->len - p->pos >= 9u &&
            memcmp(p->base + p->pos, "<![CDATA[", 9) == 0) {
          if (!xml_parse_cdata(p))
            return null;

          continue;
        }

        xml_fail(p, "invalid markup in element content", p->pos);
        return null;
      }

      if (next == '?') {
        if (!xml_skip_pi(p))
          return null;

        continue;
      }

      if (!xml_text_flush(p, node))
        return null;

      xml_node_t *child = xml_parse_element(p, depth + 1u);
      if (child == null)
        return null;

      if (!xml_append_child(p, node, child))
        return null;

      continue;
    }

    if (ch == '&') {
      u8 bytes[4];
      u64 len = 0;
      if (!xml_decode_reference(p, bytes, &len))
        return null;

      if (!xml_text_append(p, bytes, len))
        return null;

      continue;
    }

    if (!xml_parse_text(p, node))
      return null;
  }
}

//
//
//

/**
 * @brief Parses prolog, root element, and epilog of a decoded document.
 *
 * @pre @c p must be valid and cannot be `null` and must already hold the
 * decoded input in @c p->base.
 *
 * @param p The parser state.
 *
 * @return The root element, or `null` with the parser error set.
 */
static xml_node_t *xml_parse_document(xml_parser_t *p) {
  if (p->len > 5u && memcmp(p->base, "<?xml", 5u) == 0 &&
      xml_is_ws(p->base[5u]))
    if (!xml_parse_xml_decl(p))
      return null;

  if (p->encoding != XML_ENCODING_UTF8 && p->bom_len == 0u &&
      !p->saw_encoding) {
    xml_fail(p, "encoding declaration required", 0);
    return null;
  }

  b32 saw_doctype = false;
  for (;;) {
    xml_skip_ws(p);
    if (p->pos >= p->len) {
      xml_fail(p, "missing root element", p->pos);
      return null;
    }

    if (p->len - p->pos >= 4u && memcmp(p->base + p->pos, "<!--", 4u) == 0) {
      if (!xml_skip_comment(p))
        return null;

      continue;
    }

    if (p->len - p->pos >= 2u && p->base[p->pos] == '<' &&
        p->base[p->pos + 1u] == '?') {
      if (!xml_skip_pi(p))
        return null;

      continue;
    }

    if (p->len - p->pos >= 9u &&
        memcmp(p->base + p->pos, "<!DOCTYPE", 9u) == 0) {
      if (saw_doctype) {
        xml_fail(p, "duplicate DOCTYPE", p->pos);
        return null;
      }

      saw_doctype = true;
      if (!xml_skip_doctype(p))
        return null;

      continue;
    }

    if (p->base[p->pos] != '<') {
      xml_fail(p, "invalid document structure", p->pos);
      return null;
    }

    if (p->len - p->pos >= 2u &&
        (p->base[p->pos + 1u] == '!' || p->base[p->pos + 1u] == '?' ||
         p->base[p->pos + 1u] == '/')) {
      xml_fail(p, "invalid document structure", p->pos);
      return null;
    }

    xml_node_t *root = xml_parse_element(p, 0);
    if (root == null)
      return null;

    for (;;) {
      xml_skip_ws(p);
      if (p->pos >= p->len)
        return root;

      if (p->len - p->pos >= 4u && memcmp(p->base + p->pos, "<!--", 4u) == 0) {
        if (!xml_skip_comment(p))
          return null;

        continue;
      }

      if (p->len - p->pos >= 2u && p->base[p->pos] == '<' &&
          p->base[p->pos + 1u] == '?') {
        if (!xml_skip_pi(p))
          return null;

        continue;
      }

      xml_fail(p, "unexpected trailing content", p->pos);
      return null;
    }
  }
}

//
//
//

/**
 * @brief Detects the input encoding from a BOM or UTF-16 declaration pattern.
 *
 * @pre @c start cannot be `null` and @c bom cannot be `null`.
 *
 * @param raw The input bytes, or `null` when @c len is `0`.
 * @param len The input length in bytes.
 * @param start Receives the offset where the decoded text begins.
 * @param bom Receives the byte order mark length in bytes.
 *
 * @return The detected encoding.
 */
static xml_encoding_t xml_detect_encoding(const u8 *raw, u64 len, u64 *start,
                                          u64 *bom) {
  if (len >= 3u && raw[0] == 0xEFu && raw[1] == 0xBBu && raw[2] == 0xBFu) {
    *start = 3u;
    *bom = 3u;
    return XML_ENCODING_UTF8;
  }

  if (len >= 2u && raw[0] == 0xFFu && raw[1] == 0xFEu) {
    *start = 2u;
    *bom = 2u;
    return XML_ENCODING_UTF16LE;
  }

  if (len >= 2u && raw[0] == 0xFEu && raw[1] == 0xFFu) {
    *start = 2u;
    *bom = 2u;
    return XML_ENCODING_UTF16BE;
  }

  if (len >= 4u && raw[0] == 0x00u && raw[1] == 0x3Cu && raw[2] == 0x00u &&
      raw[3] == 0x3Fu) {
    *start = 0;
    *bom = 0;
    return XML_ENCODING_UTF16BE;
  }

  if (len >= 4u && raw[0] == 0x3Cu && raw[1] == 0x00u && raw[2] == 0x3Fu &&
      raw[3] == 0x00u) {
    *start = 0;
    *bom = 0;
    return XML_ENCODING_UTF16LE;
  }

  *start = 0;
  *bom = 0;
  return XML_ENCODING_UTF8;
}

//
//
//

/**
 * @brief Reads one UTF-16 code unit from the raw input.
 *
 * @pre
 * - @c raw must be valid and cannot be `null`.
 * - @c pos + 2 must not exceed the input length.
 *
 * @param raw The raw input bytes.
 * @param pos The byte offset of the code unit.
 * @param encoding Either \ref XML_ENCODING_UTF16LE or
 * \ref XML_ENCODING_UTF16BE.
 *
 * @return The 16-bit code unit as a 32-bit value.
 */
static u32 xml_read_utf16_unit(const u8 *raw, u64 pos,
                               xml_encoding_t encoding) {
  if (encoding == XML_ENCODING_UTF16LE)
    return (u32)raw[pos] | ((u32)raw[pos + 1u] << 8u);

  return ((u32)raw[pos] << 8u) | (u32)raw[pos + 1u];
}

//
//
//

/**
 * @brief Records a UTF-16 decode failure with the decoded prefix length.
 *
 * @pre
 * - @c p must be valid and cannot be `null`.
 * - @c out may be `null` only when @c len is `0`.
 *
 * @param p The parser state.
 * @param out The decoded prefix buffer.
 * @param len The decoded prefix length in bytes.
 * @param raw_at The failing byte offset in the raw input.
 * @param message The static ASCII error message.
 *
 * @return Always `false`.
 */
static b32 xml_utf16_fail(xml_parser_t *p, u8 *out, u64 len, u64 raw_at,
                          const cstr *message) {
  p->base = out;
  p->len = len;
  p->offset = len;
  p->message = message;
  p->raw_offset = raw_at;
  p->raw_offset_set = true;
  return false;
}

//
//
//

/**
 * @brief Validates and decodes UTF-16 input to an arena-owned UTF-8 buffer.
 *
 * @pre
 * - @c p must be valid and cannot be `null`.
 * - @c p->raw must be valid and @c start must not exceed @c p->raw_len.
 * - @c p->encoding must be UTF-16 little or big endian.
 *
 * @param p The parser state.
 * @param start The offset just past any byte order mark.
 *
 * @return `true` on success, or `false` with the parser error set and a
 * decoded prefix left in @c p->base and @c p->len.
 */
static b32 xml_decode_utf16(xml_parser_t *p, u64 start) {
  u64 bytes = p->raw_len - start;
  u64 units = bytes / 2u;
  if (units > (UINT64_MAX - 1u) / 3u)
    return xml_utf16_fail(p, null, 0, start, "document too large");

  u64 cap = units * 3u + 1u;
  u8 *out = arena_alloc(p->arena, u8, cap);
  u64 i = start;
  u64 o = 0;
  while (p->raw_len - i >= 2u) {
    u64 raw_at = i;
    u32 unit = xml_read_utf16_unit(p->raw, i, p->encoding);
    i += 2u;
    u32 cp = unit;
    if (unit >= 0xD800u && unit <= 0xDBFFu) {
      if (p->raw_len - i < 2u)
        return xml_utf16_fail(p, out, o, raw_at, "invalid UTF-16 input");

      u32 low = xml_read_utf16_unit(p->raw, i, p->encoding);
      if (low < 0xDC00u || low > 0xDFFFu)
        return xml_utf16_fail(p, out, o, raw_at, "invalid UTF-16 input");

      i += 2u;
      cp = 0x10000u + ((unit - 0xD800u) << 10u) + (low - 0xDC00u);
    } else if (unit >= 0xDC00u && unit <= 0xDFFFu)
      return xml_utf16_fail(p, out, o, raw_at, "invalid UTF-16 input");

    o += xml_encode_utf8(cp, out + o);
  }

  if (i < p->raw_len)
    return xml_utf16_fail(p, out, o, i, "invalid UTF-16 input");

  p->base = out;
  p->len = o;
  p->decoded = true;
  return true;
}

//
//
//

xml_node_t *xml_parse(arena_t *arena, const string *src, xml_error_t *err) {
  htils_assert(arena != null && "Arena cannot be null.");
  htils_assert(src != null && "Source string cannot be null.");
  xml_clear_error(err);

  temp_arena_t temp = temp_arena_new(arena);
  u64 start = 0;
  u64 bom = 0;
  xml_encoding_t encoding =
      xml_detect_encoding(src->base, src->len, &start, &bom);

  xml_parser_t parser = {
      .arena = arena,
      .base = null,
      .len = 0,
      .pos = 0,
      .raw = src->base,
      .raw_len = src->len,
      .bom_len = bom,
      .encoding = encoding,
      .decoded = false,
      .saw_encoding = false,
      .message = null,
      .offset = 0,
      .raw_offset = 0,
      .raw_offset_set = false,
      .node_block = null,
      .node_used = 0,
      .str_cursor = null,
      .str_left = 0,
      .text_base = null,
      .text_len = 0,
      .text_cap = 0,
  };

  xml_node_t *root = null;
  if (encoding == XML_ENCODING_UTF8) {
    parser.base = src->base != null ? src->base + start : null;
    parser.len = src->len - start;
    root = xml_parse_document(&parser);
  } else if (xml_decode_utf16(&parser, start))
    root = xml_parse_document(&parser);

  if (root != null)
    return root;

  if (err != null) {
    const cstr *message = parser.message ? parser.message : "invalid XML";
    u64 offset = parser.offset <= parser.len ? parser.offset : parser.len;
    u32 line = 1;
    u32 column = 1;
    if (parser.base != null)
      xml_location(parser.base, parser.len, offset, &line, &column);

    err->message = message;
    err->offset = parser.raw_offset_set ? parser.raw_offset
                                        : xml_raw_offset(&parser, offset);
    err->line = line;
    err->column = column;
  }

  temp_arena_free(temp);
  return null;
}

const string *xml_attr(const xml_node_t *element, const string *name) {
  htils_assert(element != null && "Element cannot be null.");
  htils_assert(name != null && "Name cannot be null.");
  if (element->type != XML_NODE_ELEMENT)
    return null;

  for (u64 i = 0; i < element->as.element.attr_len; i++) {
    if (xml_string_eq(&element->as.element.attrs[i].name, name))
      return &element->as.element.attrs[i].value;
  }

  return null;
}

const xml_node_t *xml_child(const xml_node_t *element, const string *name) {
  htils_assert(element != null && "Element cannot be null.");
  htils_assert(name != null && "Name cannot be null.");
  if (element->type != XML_NODE_ELEMENT)
    return null;

  for (u64 i = 0; i < element->as.element.child_len; i++) {
    xml_node_t *child = element->as.element.children[i];
    if (child->type == XML_NODE_ELEMENT &&
        xml_string_eq(&child->as.element.name, name))
      return child;
  }

  return null;
}

const string *xml_text(const xml_node_t *node) {
  htils_assert(node != null && "Node cannot be null.");
  if (node->type != XML_NODE_TEXT)
    return null;

  return &node->as.text;
}
