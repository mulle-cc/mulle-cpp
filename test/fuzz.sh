#!/usr/bin/env bash
#
# Crash fuzzer for mulle-cpp.
#
# Feeds the preprocessor random and structured garbage and asserts it never
# crashes (signal) or hangs (timeout). It does NOT check output correctness,
# only that the program always terminates cleanly.
#
# Usage: fuzz.sh [<iterations>] [<seed>]
#
set -uo pipefail

here="$(cd "$(dirname "$0")" && pwd)"
iterations="${1:-500}"
seed="${2:-1}"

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
   echo "fuzz: 'mulle-sde product --release' found no mulle-cpp, craft a Release build first (or set MULLE_CPP)" >&2
   exit 1
fi

# extra arguments for the preprocessor (e.g. FUZZ_ARGS="--glsl")
read -r -a extra <<< "${FUZZ_ARGS:-}"

tmp="$(mktemp -d)"
trap 'rm -rf "${tmp}"' EXIT

crash=0
hang=0
ok=0

# structured fragments that are likely to confuse a preprocessor
fragments=(
   '#define'
   '#define FOO 1'
   '#define F(x) x'
   '#define F(...) __VA_ARGS__'
   '#define CAT(a,b) a ## b'
   '#define STR(x) #x'
   '#undef FOO'
   '#if 1'
   '#if 0'
   '#elif 1'
   '#else'
   '#endif'
   '#ifdef FOO'
   '#ifndef FOO'
   '#include "nope.h"'
   '#include <nope.h>'
   '#import "nope.h"'
   '#line 10'
   '#line 10 "x.c"'
   '#error'
   '#warning'
   '#pragma once'
   'FOO'
   'F(1)'
   'F()'
   'CAT(a,b)'
   'STR(hi)'
   '('
   ')'
   ','
   '##'
   '#'
   '...'
   '"unterminated'
   '/* unterminated comment'
   '\\'
   '1'
   '0x'
   'defined'
   'defined('
   '__VA_ARGS__'
   '__LINE__'
   '__FILE__'
)

rand_int()
{
   # $1 = max (exclusive)
   echo $(( (RANDOM * 32768 + RANDOM) % $1 ))
}

gen_structured()
{
   local n=$1 i
   for (( i = 0; i < n; i++))
   do
      echo "${fragments[$(rand_int ${#fragments[@]})]}"
   done
}

gen_random()
{
   head -c "$1" /dev/urandom
}

RANDOM=${seed}

for (( i = 0; i < iterations; i++))
do
   kind=$(( i % 3 ))
   case "${kind}" in
      0) gen_structured $(( $(rand_int 40) + 1)) > "${tmp}/in.c" ;;
      1) gen_random $(( $(rand_int 2000) + 1)) > "${tmp}/in.c" ;;
      2)
         # structured with random byte grafted in
         gen_structured $(( $(rand_int 20) + 1)) > "${tmp}/in.c"
         head -c $(( $(rand_int 50))) /dev/urandom >> "${tmp}/in.c"
         ;;
   esac

   timeout 5 "${bin}" "${extra[@]}" "${tmp}/in.c" >/dev/null 2>&1
   rc=$?
   if [ "${rc}" -eq 124 ]
   then
      cp "${tmp}/in.c" "${tmp}/hang-${i}.c"
      echo "HANG (iteration ${i}): ${tmp}/hang-${i}.c"
      hang=$((hang + 1))
   elif [ "${rc}" -gt 128 ]
   then
      cp "${tmp}/in.c" "${tmp}/crash-${i}.c"
      echo "CRASH signal $((rc - 128)) (iteration ${i}): ${tmp}/crash-${i}.c"
      crash=$((crash + 1))
   elif [ "${rc}" -ne 0 ] && [ "${rc}" -ne 1 ]
   then
      cp "${tmp}/in.c" "${tmp}/weird-${i}.c"
      echo "UNEXPECTED exit ${rc} (iteration ${i}): ${tmp}/weird-${i}.c"
      crash=$((crash + 1))
   else
      ok=$((ok + 1))
   fi

   # keep any failing input around
   if [ -e "${tmp}/hang-${i}.c" ] || [ -e "${tmp}/crash-${i}.c" ] || [ -e "${tmp}/weird-${i}.c" ]
   then
      mkdir -p "${here}/fuzz-failures"
      cp "${tmp}"/{hang,crash,weird}-${i}.c "${here}/fuzz-failures/" 2>/dev/null || true
   fi
done

echo "${iterations} iterations: ${ok} ok, ${crash} crash/weird, ${hang} hang"
[ "${crash}" -eq 0 ] && [ "${hang}" -eq 0 ]
