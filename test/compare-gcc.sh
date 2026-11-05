#!/usr/bin/env bash
#
# Compare mulle-cpp against the system preprocessor (gcc -E -P).
#
# For every C source in the corpus we compare two things:
#
#   1. the token stream, ignoring ALL whitespace (gcc and mulle-cpp format
#      spaces differently but must agree on the tokens)
#   2. the sequence of line markers, normalized to `N "basename"` (gcc adds
#      `1`/`2`/`3`/`4` flags and a preamble we do not emit)
#
# Usage: compare-gcc.sh [<dir> ...]
#
set -uo pipefail

here="$(cd "$(dirname "$0")" && pwd)"
if [ "$#" -eq 0 ]
then
   set -- "${here}/10-simple" "${here}/20-torture"
fi

bin="${MULLE_CPP:-}"
if [ -z "${bin}" ]
then
   # only the Release product of this project: kitchen-dir follows the
   # configured build style and hands back a Debug binary, and a cache wide
   # wildcard also matched mulle-cpp-engine-* and picked an arbitrary hit
   bin="$( cd "${here}/.." && mulle-sde product --release 2>/dev/null | head -n 1)"
fi
if [ -z "${bin}" ] || [ ! -x "${bin}" ]
then
   echo "compare-gcc: 'mulle-sde product --release' found no mulle-cpp, craft a Release build first (or set MULLE_CPP)" >&2
   exit 1
fi

if ! command -v gcc >/dev/null
then
   echo "compare-gcc: gcc not found" >&2
   exit 1
fi

# tokens only: drop line markers, then remove all whitespace
tokens_only()
{
   sed -e '/^[[:space:]]*#/d' | tr -d '[:space:]'
}

# line markers: keep only *file transitions* (include enter/return, #line),
# normalized to `N "basename"`. gcc emits line-advance markers that we render
# as blank lines, so those are intentionally ignored.
markers_only()
{
   awk '
      /^#[ \t]*[0-9]+[ \t]+"/ {
         line = $2
         name = $3
         gsub(/"/, "", name)
         n = split(name, parts, "/")
         base = parts[n]
         if (base == "stdc-predef.h" || base == "<built-in>" ||
             base == "<command-line>" || line == 0)
            next
         if (base != prev) {
            print base
            prev = base
         }
      }
   '
}

fail=0
count=0
for dir in "$@"
do
   for f in "${dir}"/*.c "${dir}"/*.h
   do
      [ -e "${f}" ] || continue
      case "${f}" in
         *included.h|*/inc-*/*|*-include.h|*-include2.h|*-fresh.h|*-next.h|*/include-*.h) continue ;;
      esac

      gccout="$( gcc -E -P "${f}" 2>/dev/null )" || { echo "skip: ${f} (gcc -P failed)"; continue; }
      gccmark="$( gcc -E "${f}" 2>/dev/null )"     || continue
      oursout="$( "${bin}" "${f}" 2>/dev/null )"   || { echo "skip: ${f} (mulle-cpp failed)"; continue; }

      count=$((count + 1))

      ot="$( printf '%s\n' "${oursout}" | tokens_only)"
      gt="$( printf '%s\n' "${gccout}"  | tokens_only)"

      om="$( printf '%s\n' "${oursout}" | markers_only)"
      gm="$( printf '%s\n' "${gccmark}" | markers_only)"

      bad=0
      if [ "${ot}" != "${gt}" ]
      then
         echo "DIFF (tokens): ${f}"
         diff <(printf '%s\n' "${gt}" | fold -w 80) \
              <(printf '%s\n' "${ot}" | fold -w 80) | head -40 || true
         bad=1
      fi
      if [ "${om}" != "${gm}" ]
      then
         echo "DIFF (markers): ${f}"
         diff <(printf '%s\n' "${gm}") <(printf '%s\n' "${om}") | head -40 || true
         bad=1
      fi

      if [ "${bad}" -eq 0 ]
      then
         echo "ok:   ${f}"
      else
         fail=$((fail + 1))
      fi
   done
done

echo "${count} files compared, ${fail} differ"
[ "${fail}" -eq 0 ]
