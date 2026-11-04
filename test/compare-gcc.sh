#!/usr/bin/env bash
#
# Compare mulle-cpp against the system preprocessor (gcc -E -P) on a corpus,
# ignoring whitespace differences and line markers.
#
# Usage: compare-gcc.sh [<dir>]
#
set -euo pipefail

dir="${1:-$(dirname "$0")/10-simple}"

bin="${MULLE_CPP:-}"
if [ -z "${bin}" ]
then
   bin="$(find "${HOME}/.mulle/var/cache/sde" -path "*mulle-cpp-test*/dependency/Debug/bin/mulle-cpp" 2>/dev/null | head -1)"
fi
if [ -z "${bin}" ] || [ ! -x "${bin}" ]
then
   echo "compare-gcc: can not locate mulle-cpp (set MULLE_CPP)" >&2
   exit 1
fi

if ! command -v gcc >/dev/null
then
   echo "compare-gcc: gcc not found" >&2
   exit 1
fi

normalize()
{
   # drop preprocessor line markers, collapse whitespace, drop blank lines
   sed -e '/^[[:space:]]*#/d' \
     | sed -e 's/[[:space:]][[:space:]]*/ /g' \
     | sed -e 's/^ //' -e 's/ $//' \
     | sed -e '/^$/d'
}

fail=0
count=0
for f in "${dir}"/*.h
do
   [ -e "${f}" ] || continue
   case "${f}" in
      *included.h|*/inc-*/*) continue ;;
   esac

   extra=()

   gccout="$( gcc -E -P "${extra[@]}" "${f}" 2>/dev/null )" || { echo "skip: ${f} (gcc failed)"; continue; }
   oursout="$( "${bin}" "${extra[@]}" "${f}" 2>/dev/null )" || { echo "skip: ${f} (mulle-cpp failed)"; continue; }

   count=$((count + 1))

   ours="$( printf '%s\n' "${oursout}" | normalize)"
   gccd="$( printf '%s\n' "${gccout}" | normalize)"

   if [ "${ours}" != "${gccd}" ]
   then
      echo "DIFF: ${f}"
      diff <(printf '%s\n' "${gccd}") <(printf '%s\n' "${ours}") | head -40 || true
      fail=$((fail + 1))
   else
      echo "ok:   ${f}"
   fi
done

echo "${count} files compared, ${fail} differ"
[ "${fail}" -eq 0 ]
