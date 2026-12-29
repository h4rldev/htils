#ifndef HTILS_XML_H
#define HTILS_XML_H

/**
 * @file xml.h
 * @brief Strict XML 1.0 parsing into arena-owned nodes.
 */

/***********************************/

#include <htils/arena.h>
#include <htils/basictypes.h>
#include <htils/string.h>

/***********************************/

typedef struct xml_node xml_node_t;

//
//
//

/**
 * @brief The kind of a \ref xml_node_t.
 */
typedef enum xml_node_type {
  XML_NODE_ELEMENT, /**< Element with a name, attributes, and children. */
  XML_NODE_TEXT,    /**< Coalesced character data. */
} xml_node_type_t;

//
//
//

/**
 * @brief One attribute of an XML element.
 *
 * @details Names are kept as raw qualified names, so `xmlns:p` and `p:id`
 * retain their prefixes. Values are decoded and whitespace-normalized.
 */
typedef struct xml_attr {
  string name;  /**< Attribute name as written, without namespace resolution. */
  string value; /**< Decoded attribute value. */
} xml_attr_t;

//
//
//

/**
 * @brief An XML node with a tagged union payload.
 *
 * @details Read @c type first, then the matching member of @c as. Nodes,
 * attribute arrays, child arrays, and string bytes are allocated in the arena
 * passed to \ref xml_parse(), so the tree is valid until the arena is reset or
 * freed.
 *
 * @note Children mix element and text nodes in document order. Text nodes are
 * coalesced, so two text nodes are never adjacent and an empty document
 * fragment produces no text node. Text nodes always have a positive length.
 */
struct xml_node {
  xml_node_type_t type; /**< The active member of @c as. */
  union {
    struct {
      string name;            /**< Raw element name. */
      xml_attr_t *attrs;      /**< Attributes in input order, or `null`. */
      u64 attr_len;           /**< Number of attributes. */
      xml_node_t **children;  /**< Child nodes in order, or `null`. */
      u64 child_len;          /**< Number of child nodes. */
    } element;                /**< Payload for \ref XML_NODE_ELEMENT. */
    string text;              /**< Payload for \ref XML_NODE_TEXT. */
  } as;                       /**< Payload selected by @c type. */
};

//
//
//

/**
 * @brief Details for a failed \ref xml_parse().
 *
 * @details On success these fields are cleared to `null` and `0`. On failure
 * @c message is a static ASCII string, linear in @c offset and @c line and
 * column computation is done only after the parse fails.
 *
 * @note @c offset is a byte offset in the original input, including any byte
 * order mark. @c line and @c column are 1-based positions in the decoded text,
 * with CRLF and lone CR treated as single line breaks; column counts bytes.
 */
typedef struct xml_error {
  const cstr *message; /**< Static ASCII error message, or `null` on success. */
  u64 offset;          /**< Byte offset in the original input of the failure. */
  u32 line;            /**< 1-based line in the decoded text. */
  u32 column;          /**< 1-based byte column in the decoded text. */
} xml_error_t;

//
//
//

/**
 * @brief Parses an XML document into an arena-owned node tree.
 *
 * @details Parses strict well-formed XML 1.0 (5th edition); XML 1.1 is
 * rejected. Input must be UTF-8 or UTF-16, detected from a byte order mark or
 * from an XML declaration's encoding name; UTF-16 is decoded internally to
 * UTF-8 and other encodings are rejected. The XML declaration, if present,
 * must be at the very start and its version, encoding, and standalone values
 * are validated. Comments and processing instructions are validated and
 * discarded. A `<!DOCTYPE ...>` declaration in the prolog, including its
 * internal subset, is validated and skipped without fetching external
 * resources or building a DTD entity table; unknown entity references are
 * rejected. Only the predefined entities (`amp`, `lt`, `gt`, `quot`, `apos`)
 * and decimal or hexadecimal character references are expanded, and every
 * referenced character must be a legal XML character.
 *
 * Namespaces are not resolved: element and attribute names keep their raw
 * qualified names. Element attributes keep input order and must be unique.
 * Element children keep document order and contain element nodes interleaved
 * with text nodes for mixed content. Line endings are normalized to LF,
 * literal attribute whitespace is normalized to spaces, and adjacent text,
 * CDATA sections, and expanded references are coalesced into one text node.
 * An empty element `<a/>` has no children, matching `<a></a>`.
 *
 * All nodes, arrays, and string bytes are allocated from @c arena. No
 * individual frees are needed and no other allocator is touched. If parsing
 * fails, the arena position is restored to where it was before the call, so a
 * rejected input leaves no allocations behind.
 *
 * @note When @c err is non-`null`, it is cleared on success and filled on
 * failure. Passing `null` ignores error details. Nesting deeper than 512
 * elements is rejected.
 *
 * @pre
 * - @c arena must be valid and cannot be `null`.
 * - @c src must be valid and cannot be `null`.
 * - @c err may be `null`.
 *
 * @param arena The arena to allocate the result from.
 * @param src The input XML document.
 * @param err Optional destination for failure details, or `null`.
 *
 * @return The root element node, or `null` when parsing fails.
 *
 * @see \ref xml_attr(), \ref xml_child(), \ref xml_text().
 */
xml_node_t *xml_parse(arena_t *arena, const string *src, xml_error_t *err);

//
//
//

/**
 * @brief Looks up an attribute on an element by raw name.
 *
 * @details The lookup is a linear scan over the attributes in input order.
 * Names are compared by exact bytes without namespace prefix resolution.
 *
 * @pre
 * - @c element must be valid and cannot be `null`.
 * - @c name must be valid and cannot be `null`.
 *
 * @param element The node to look at.
 * @param name The raw attribute name to find.
 *
 * @return The attribute value, or `null` when @c element is not an element
 * or the attribute is absent.
 *
 * @see \ref xml_parse(), \ref xml_child(), \ref xml_text().
 */
const string *xml_attr(const xml_node_t *element, const string *name);

//
//
//

/**
 * @brief Finds the first child element with a raw name.
 *
 * @details The lookup is a linear scan over the child nodes in document
 * order. Text nodes are skipped, sibling element names may repeat, and the
 * first matching element is returned. Names are compared by exact bytes
 * without namespace prefix resolution.
 *
 * @pre
 * - @c element must be valid and cannot be `null`.
 * - @c name must be valid and cannot be `null`.
 *
 * @param element The node whose children are searched.
 * @param name The raw child element name to find.
 *
 * @return The first matching child element, or `null` when @c element is not
 * an element or no child matches.
 *
 * @see \ref xml_parse(), \ref xml_attr(), \ref xml_text().
 */
const xml_node_t *xml_child(const xml_node_t *element, const string *name);

//
//
//

/**
 * @brief Returns the character data of a text node.
 *
 * @pre @c node must be valid and cannot be `null`.
 *
 * @param node The node to read.
 *
 * @return The text payload, or `null` when @c node is not a text node.
 *
 * @see \ref xml_parse(), \ref xml_attr(), \ref xml_child().
 */
const string *xml_text(const xml_node_t *node);

#endif // !HTILS_XML_H
