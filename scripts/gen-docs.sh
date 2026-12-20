#!/usr/bin/env bash
set -euo pipefail

root=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
cd "$root"

rm -rf doc/docbook
doxygen Doxyfile

norm() {
  local s=${1##*/}
  s=${s%.xml}
  s=${s#struct}
  s=${s%_8h}
  printf '%s' "${s//__/_}"
}

convert() {
  sed -E \
    -e 's|<\?linebreak\?>|\n|g' \
    -e 's|<link[^>]*>||g' \
    -e 's|</link>||g' \
    -e 's|<indexterm>.*</indexterm>||g' \
    -e 's|<anchor[^>]*/>||g' \
    -e 's|\\\\endiskip|\\|g' \
    -e 's|<literallayout><computeroutput>|<programlisting language="c">|g' \
    -e 's|</computeroutput></literallayout>|</programlisting>|g' \
    -e 's|<informaltable frame="all">|<para><emphasis role="strong">Enumerator</emphasis></para><informaltable frame="all">|g' \
    -e '/<title>Enumerator<\/title>/d' "$1" \
  | pandoc -f docbook -t gfm --wrap=none \
  | awk '
    BEGIN { in_title = 0; section = ""; blank = 0; skip_sep = 0 }
    /^<div class="formalpara">$/ { next }
    /^<div data-wrapper="[^"]*" role="strong">$/ { in_title = 1; next }
    /^<div class="title">$/ { in_title = 1; next }
    /^<\/div>$/ { next }
    in_title && /^[[:space:]]*$/ { next }
    in_title {
      print "**" $0 "**"
      section = $0
      in_title = 0
      blank = 0
      next
    }
    /^\*\*(.*)\*\*$/ {
      section = $0
      gsub(/^\*\*|\*\*$/, "", section)
      blank = 0
      print
      next
    }
    skip_sep && /^\|[-:| ]+\|$/ { skip_sep = 0; next }
    /^\|[[:space:]]+\|[[:space:]]+\|$/ && section == "Parameters" {
      print "| Parameter | Description |"
      print "|-----------|-------------|"
      skip_sep = 1
      blank = 0
      next
    }
    /^\|[[:space:]]+\|[[:space:]]+\|$/ && section == "Enumerator" {
      print "| Enumerator | Description |"
      print "|------------|-------------|"
      skip_sep = 1
      blank = 0
      next
    }
    /^[[:space:]]*$/ {
      if (blank) next
      blank = 1
      print
      next
    }
    {
      blank = 0
      print
    }
  '
}

rm -rf docs/api
mkdir -p docs/api/htils docs/api/structs

for f in doc/docbook/*_8h.xml; do
  convert "$f" > "docs/api/htils/$(norm "$f").md"
done

for f in doc/docbook/struct*.xml; do
  convert "$f" > "docs/api/structs/$(norm "$f").md"
done

convert doc/docbook/mainpage.xml > docs/api/mainpage.md
