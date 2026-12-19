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
    -e 's|<para><literallayout><computeroutput>|<para><programlisting language="c">|g' \
    -e 's|</computeroutput></literallayout></para>|</programlisting></para>|g' "$1" \
  | pandoc -f docbook -t gfm --wrap=none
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
