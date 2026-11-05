#!/usr/bin/env bash
#
# Benchmark mulle-cpp against gcc/clang on generated and real inputs.
#
# Expects a Release build of mulle-cpp. Set MULLE_CPP to its path, otherwise
# the script looks for a Release build in the mulle-sde cache. System gcc and
# clang are used for comparison.
#
# Usage: bench.sh [<runs>]
#
set -uo pipefail

# EPOCHREALTIME follows the locale for its decimal separator, and bash
# arithmetic rejects "1,5". Pin the locale so timings never depend on it.
export LC_ALL=C

here="$(cd "$(dirname "$0")" && pwd)"
runs="${1:-20}"

bin="${MULLE_CPP:-}"
if [ -z "${bin}" ]
then
   bin="$(find "${HOME}/.mulle/var/cache/sde" -path "*mulle-cpp-*/kitchen/mulle-cpp" 2>/dev/null | head -1)"
fi
if [ -z "${bin}" ] || [ ! -x "${bin}" ]
then
   echo "bench: can not locate mulle-cpp (set MULLE_CPP)" >&2
   exit 1
fi

tmp="$(mktemp -d)"
trap 'rm -rf "${tmp}"' EXIT

# macro/directive heavy
python3 -c '
import sys
L = []
for i in range(5000): L.append(f"#define M{i}(x) ((x) + {i})")
for i in range(5000): L.append(f"#define N{i} {i}")
for i in range(10000): L.append(f"int v{i} = M{i%5000}( N{i%5000});")
for i in range(5000):
    L.append(f"#if N{i} > {i}")
    L.append(f"int c{i} = M{i}( {i});")
    L.append("#else")
    L.append(f"int d{i} = {i};")
    L.append("#endif")
open(sys.argv[1], "w").write("\n".join(L) + "\n")
' "${tmp}/big.c"

# plain tokens, no directives
python3 -c '
import sys
open(sys.argv[1], "w").write("\n".join("int x%d = %d + %d;" % (i, i, i*2) for i in range(50000)) + "\n")
' "${tmp}/plain.c"

# Reading EPOCHREALTIME (bash 5) does not fork. Timestamping with date(1)
# spawns two processes per sample, which costs as much as a short preprocess
# run, and a mean let a single scheduler hiccup move a row by milliseconds.
# Report the best run and the median: best is the achievable cost, median the
# typical one.
if [ -z "${EPOCHREALTIME:-}" ]
then
   echo "bench: needs bash 5 or later for EPOCHREALTIME" >&2
   exit 1
fi

timeit()
{
   local label="$1"; shift
   local i start end min median
   local times=()
   for (( i = 0; i < runs; i++ ))
   do
      start="${EPOCHREALTIME/[.,]/}"
      "$@" >/dev/null 2>&1
      end="${EPOCHREALTIME/[.,]/}"
      times+=( $(( end - start)) )   # microseconds
   done
   mapfile -t times < <( printf '%s\n' "${times[@]}" | sort -n)
   min="${times[ 0]}"
   median="${times[ $(( runs / 2))]}"
   awk -v label="${label}" -v min="${min}" -v median="${median}" '
      BEGIN { printf "%-14s min %6.1f ms  median %6.1f ms\n", label, min / 1000, median / 1000 }
   '
}

echo "mulle-cpp: ${bin}"
echo "runs: ${runs}"
echo

for input in "${tmp}/big.c" "${tmp}/plain.c"
do
   name="$(basename "${input}")"
   lines=$(wc -l < "${input}")
   echo "== ${name} (${lines} lines) =="
   timeit "mulle-cpp"       "${bin}" "${input}"
   command -v gcc   >/dev/null && timeit "gcc -E -P"   gcc -E -P "${input}"
   command -v clang >/dev/null && timeit "clang -E -P" clang -E -P "${input}"
   command -v tcc   >/dev/null && timeit "tcc -E -P"   tcc -E -P "${input}"
   echo
done

if [ -r /usr/include/stdio.h ]
then
   echo "== stdio.h (real header) =="
   timeit "mulle-cpp"       "${bin}" -I /usr/include /usr/include/stdio.h
   command -v gcc   >/dev/null && timeit "gcc -E -P"   gcc -E -P /usr/include/stdio.h
   command -v clang >/dev/null && timeit "clang -E -P" clang -E -P /usr/include/stdio.h
   # tcc derives the input language from the file name and refuses a bare
   # .h file ("unrecognized file type"), which silently turned this row into
   # a 1-byte error run that looked like the fastest result on the board
   command -v tcc   >/dev/null && timeit "tcc -E -P"   tcc -E -P -x c /usr/include/stdio.h
fi
