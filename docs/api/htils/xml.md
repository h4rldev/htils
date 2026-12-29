# include/htils/xml.h File Reference

Strict XML 1.0 parsing into arena-owned nodes.

    #include <htils/arena.h>
    #include <htils/basictypes.h>
    #include <htils/string.h>

## Data Structures

- struct xml_attr

  One attribute of an XML element.

- struct xml_node

  An XML node with a tagged union payload.

- struct xml_error

  Details for a failed xml_parse().

## Typedefs

- typedef struct xml_node xml_node_t

- typedef enum xml_node_type xml_node_type_t

  The kind of a xml_node_t.

- typedef struct xml_attr xml_attr_t

  One attribute of an XML element.

- typedef struct xml_error xml_error_t

  Details for a failed xml_parse().

## Enumerations

- enum xml_node_type { XML_NODE_ELEMENT , XML_NODE_TEXT }

  The kind of a xml_node_t.

## Functions

- xml_node_t \* xml_parse (arena_t \*arena, const string \*src, xml_error_t \*err)

  Parses an XML document into an arena-owned node tree.

- const string \* xml_attr (const xml_node_t \*element, const string \*name)

  Looks up an attribute on an element by raw name.

- const xml_node_t \* xml_child (const xml_node_t \*element, const string \*name)

  Finds the first child element with a raw name.

- const string \* xml_text (const xml_node_t \*node)

  Returns the character data of a text node.

## Detailed Description

Strict XML 1.0 parsing into arena-owned nodes.

## Typedef Documentation

### xml_attr_t

`typedef struct xml_attr xml_attr_t`

One attribute of an XML element.

Names are kept as raw qualified names, so `xmlns:p` and `p:id` retain their prefixes. Values are decoded and whitespace-normalized.

### xml_error_t

`typedef struct xml_error xml_error_t`

Details for a failed xml_parse().

On success these fields are cleared to `null` and `0`. On failure `message` is a static ASCII string, linear in `offset` and `line` and column computation is done only after the parse fails.

> [!NOTE]
> `offset` is a byte offset in the original input, including any byte order mark. `line` and `column` are 1-based positions in the decoded text, with CRLF and lone CR treated as single line breaks; column counts bytes.

### xml_node_t

`typedef struct xml_node xml_node_t`

### xml_node_type_t

`typedef enum xml_node_type xml_node_type_t`

The kind of a xml_node_t.

## Enumeration Type Documentation

### xml_node_type

`enum xml_node_type`

The kind of a xml_node_t.

**Enumerator**

| Enumerator | Description |
|------------|-------------|
| XML_NODE_ELEMENT | Element with a name, attributes, and children. |
| XML_NODE_TEXT    | Coalesced character data.                      |

## Function Documentation

### xml_attr()

`const string * xml_attr (const xml_node_t * element, const string * name)`

Looks up an attribute on an element by raw name.

The lookup is a linear scan over the attributes in input order. Names are compared by exact bytes without namespace prefix resolution.

**Precondition**

- `element` must be valid and cannot be `null`.

- `name` must be valid and cannot be `null`.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| element | The node to look at.            |
| name    | The raw attribute name to find. |

**Returns**

The attribute value, or `null` when `element` is not an element or the attribute is absent.

**See also**

xml_parse(), xml_child(), xml_text().

### xml_child()

`const xml_node_t * xml_child (const xml_node_t * element, const string * name)`

Finds the first child element with a raw name.

The lookup is a linear scan over the child nodes in document order. Text nodes are skipped, sibling element names may repeat, and the first matching element is returned. Names are compared by exact bytes without namespace prefix resolution.

**Precondition**

- `element` must be valid and cannot be `null`.

- `name` must be valid and cannot be `null`.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| element | The node whose children are searched. |
| name    | The raw child element name to find.   |

**Returns**

The first matching child element, or `null` when `element` is not an element or no child matches.

**See also**

xml_parse(), xml_attr(), xml_text().

### xml_parse()

`xml_node_t * xml_parse (arena_t * arena, const string * src, xml_error_t * err)`

Parses an XML document into an arena-owned node tree.

Parses strict well-formed XML 1.0 (5th edition); XML 1.1 is rejected. Input must be UTF-8 or UTF-16, detected from a byte order mark or from an XML declaration's encoding name; UTF-16 is decoded internally to UTF-8 and other encodings are rejected. The XML declaration, if present, must be at the very start and its version, encoding, and standalone values are validated. Comments and processing instructions are validated and discarded. A `<!DOCTYPE ...>` declaration in the prolog, including its internal subset, is validated and skipped without fetching external resources or building a DTD entity table; unknown entity references are rejected. Only the predefined entities (`amp`, `lt`, `gt`, `quot`, `apos`) and decimal or hexadecimal character references are expanded, and every referenced character must be a legal XML character.

Namespaces are not resolved: element and attribute names keep their raw qualified names. Element attributes keep input order and must be unique. Element children keep document order and contain element nodes interleaved with text nodes for mixed content. Line endings are normalized to LF, literal attribute whitespace is normalized to spaces, and adjacent text, CDATA sections, and expanded references are coalesced into one text node. An empty element `<a/>` has no children, matching `<a></a>`.

All nodes, arrays, and string bytes are allocated from `arena`. No individual frees are needed and no other allocator is touched. If parsing fails, the arena position is restored to where it was before the call, so a rejected input leaves no allocations behind.

> [!NOTE]
> When `err` is non-`null`, it is cleared on success and filled on failure. Passing `null` ignores error details. Nesting deeper than 512 elements is rejected.

**Precondition**

- `arena` must be valid and cannot be `null`.

- `src` must be valid and cannot be `null`.

- `err` may be `null`.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| arena | The arena to allocate the result from.               |
| src   | The input XML document.                              |
| err   | Optional destination for failure details, or `null`. |

**Returns**

The root element node, or `null` when parsing fails.

**See also**

xml_attr(), xml_child(), xml_text().

### xml_text()

`const string * xml_text (const xml_node_t * node)`

Returns the character data of a text node.

**Precondition**

`node` must be valid and cannot be `null`.

**Parameters**

| Parameter | Description |
|-----------|-------------|
| node | The node to read. |

**Returns**

The text payload, or `null` when `node` is not a text node.

**See also**

xml_parse(), xml_attr(), xml_child().

