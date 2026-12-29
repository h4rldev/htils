# xml_attr Struct Reference

One attribute of an XML element.

`#include <xml.h>`

## Data Fields

- string name

- string value

## Detailed Description

One attribute of an XML element.

Names are kept as raw qualified names, so `xmlns:p` and `p:id` retain their prefixes. Values are decoded and whitespace-normalized.

## Field Documentation

### name

`string xml_attr::name`

Attribute name as written, without namespace resolution.

### value

`string xml_attr::value`

Decoded attribute value.

The documentation for this struct was generated from the following file:

include/htils/xml.h
