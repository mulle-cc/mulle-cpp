#!/usr/bin/env bash
#
# Run the GLSL ES 1.00 preprocessor corpus.
#
#   should-parse/*.glsl     must exit 0
#   must-not-parse/*.glsl   must exit non-zero, and the diagnostic on stderr
#                           must contain the keyword listed in README.md
#
# Usage: run.sh [<mulle-cpp>]
#
set -uo pipefail

here="$(cd "$(dirname "$0")" && pwd)"

bin="${1:-${MULLE_CPP:-}}"
if [ -z "${bin}" ]
then
   bin="$( cd "${here}/../.." && mulle-sde product 2>/dev/null | head -n 1)"
fi
if [ -z "${bin}" ] || [ ! -x "${bin}" ]
then
   echo "glsl: found no mulle-cpp executable, craft one or pass its path" >&2
   exit 1
fi

expected_keyword()
{
   case "$1" in
      variadic-macro.glsl)       echo "variadic" ;;
      stringize.glsl)            echo "#" ;;
      token-paste.glsl)          echo "##" ;;
      include.glsl)              echo "include" ;;
      version-300.glsl)          echo "version" ;;
      version-not-first.glsl)    echo "version" ;;
      version-after-define.glsl) echo "version" ;;
      empty-version.glsl)        echo "version" ;;
      unknown-directive.glsl)    echo "directive" ;;
      elif-without-if.glsl)      echo "elif" ;;
      else-without-if.glsl)      echo "else" ;;
      endif-without-if.glsl)     echo "endif" ;;
      unterminated-if.glsl)      echo "unterminated" ;;
      unterminated-comment.glsl) echo "unterminated" ;;
      macro-redefinition.glsl)   echo "redefinition" ;;
      if-float.glsl)             echo "integer" ;;
      malformed-define.glsl)     echo "syntax" ;;
      *)                         echo "" ;;
   esac
}

stderr_file="${TMPDIR:-/tmp}/mulle-cpp-glsl.$$"

fail=0
count=0

for f in "${here}"/should-parse/*.glsl
do
   [ -e "${f}" ] || continue
   count=$((count + 1))
   if ! "${bin}" --glsl-strict "${f}" >/dev/null 2>"${stderr_file}"
   then
      echo "FAIL ${f#"${here}/"}: must parse, but failed: $(head -n 1 "${stderr_file}")"
      fail=$((fail + 1))
   fi
done

for f in "${here}"/must-not-parse/*.glsl
do
   [ -e "${f}" ] || continue
   count=$((count + 1))
   if "${bin}" --glsl-strict "${f}" >/dev/null 2>"${stderr_file}"
   then
      echo "FAIL ${f#"${here}/"}: must not parse, but exited 0"
      fail=$((fail + 1))
      continue
   fi
   keyword="$(expected_keyword "$(basename "${f}")")"
   if [ -n "${keyword}" ] && ! grep -qF -- "${keyword}" "${stderr_file}"
   then
      echo "FAIL ${f#"${here}/"}: diagnostic lacks '${keyword}': $(head -n 1 "${stderr_file}")"
      fail=$((fail + 1))
   fi
done

rm -f "${stderr_file}"

echo "${count} files, ${fail} failed"
[ "${fail}" -eq 0 ]
