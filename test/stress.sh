#!/usr/bin/env bash
#
# Stress the include machinery: dedupe semantics, include cycles and the
# memory ceiling.
#
# Every fixture is generated in a temporary directory, so the script needs no
# checked-in inputs and never reads leftovers from an earlier run. Each case
# runs under an address space limit: a runaway allocation dies as a failed
# case instead of eating the machine's memory.
#
# Cases where gcc answers the same question are compared token for token,
# because include bugs show up as missing or repeated bodies, not as crashes.
#
# Usage: stress.sh [<budget-kb>]
#
set -uo pipefail

# the preprocessor must not depend on the caller's locale
export LC_ALL=C

here="$(cd "$(dirname "$0")" && pwd)"

bin="${MULLE_CPP:-}"
if [ -z "${bin}" ]
then
   # only the Release product of this project: kitchen-dir follows the
   # configured build style and hands back a Debug binary, and never guess
   # from the shared cache, where mulle-cpp-engine-* and mulle-cpp-test-*
   # also match
   bin="$( cd "${here}/.." && mulle-sde product --release 2>/dev/null | head -n 1)"
fi
if [ -z "${bin}" ] || [ ! -x "${bin}" ]
then
   echo "stress: 'mulle-sde product --release' found no mulle-cpp, craft a Release build first (or set MULLE_CPP)" >&2
   exit 1
fi

# 512 MB of address space is generous for a preprocessor run: the heaviest
# case below (a 1.4 MB header with 60000 macros) needs about 25 MB.
budget="${1:-524288}"

tmp="$(mktemp -d)"
trap 'rm -rf "${tmp}"' EXIT

fail=0
cases=0

# tokens only: drop line markers, then all whitespace. Two runs that agree
# here produced the same text, whatever they did with spacing.
tokens()
{
   sed -e '/^[[:space:]]*#/d' | tr -d '[:space:]'
}

# run one case under the address space cap; sets rval/rss and writes output
# to <label>.out and diagnostics to <label>.err
run()
{
   local label="$1"
   shift

   out="${tmp}/${label}.out"
   err="${tmp}/${label}.err"
   rss="n/a"

   ( ulimit -v "${budget}"
     if [ -x /usr/bin/time ]
     then
        # --quiet: otherwise time appends its own "Command exited with
        # non-zero status" line to the file the RSS value comes from
        /usr/bin/time -q -f '%M' -o "${tmp}/${label}.rss" "$@" >"${out}" 2>"${err}"
     else
        exec "$@" >"${out}" 2>"${err}"
     fi
   ) 2>/dev/null
   rval=$?

   if [ -s "${tmp}/${label}.rss" ]
   then
      rss="$(cat "${tmp}/${label}.rss")"
   fi
}

# record one case; $1 label, $2 expected exit code ("any" accepts non-zero)
result()
{
   local label="$1"
   local want="$2"
   local bad="$3"

   cases=$(( cases + 1))

   if [ "${rval}" = 124 ] || [ "${rval}" = 137 ]
   then
      bad="${bad:+${bad},}runaway (exit ${rval}, budget ${budget} KB)"
   elif [ "${want}" = "any" ]
   then
      [ "${rval}" = 0 ] && bad="${bad:+${bad},}exit 0, expected failure"
   elif [ "${rval}" != "${want}" ]
   then
      bad="${bad:+${bad},}exit ${rval}, expected ${want}"
   fi

   if [ -n "${bad}" ]
   then
      fail=$(( fail + 1))
      printf '%-22s FAIL  maxrss %8s KB  %s\n' "${label}" "${rss}" "${bad}"
   else
      printf '%-22s ok    maxrss %8s KB\n' "${label}" "${rss}"
   fi
}

echo "mulle-cpp: ${bin}"
echo "address space budget: ${budget} KB"
echo

# --- fixtures -------------------------------------------------------------

# a guarded header big enough that re-lexing it twice is visible as time and
# memory, plus the two drivers that include it once and twice
{
   echo '#ifndef BIGHEAD_H'
   echo '#define BIGHEAD_H'
   for i in $(seq 1 60000)
   do
      echo "#define BIG_${i} ${i}"
   done
   echo '#endif'
} > "${tmp}/bighead.h"

printf '#include "bighead.h"\nint marker;\n' > "${tmp}/once.h"
printf '#include "bighead.h"\n#include "bighead.h"\nint marker;\n' > "${tmp}/twice.h"

# the same header name in two directories with different bodies: #import must
# resolve by path, not by spelling
mkdir -p "${tmp}/import-a" "${tmp}/import-b"
printf 'X1\n' > "${tmp}/import-a/x.h"
printf 'A_BODY\n' > "${tmp}/import-a/a.h"
printf '#import "x.h"\n' >> "${tmp}/import-a/a.h"
printf 'X2\n' > "${tmp}/import-b/x.h"
printf 'B_BODY\n' > "${tmp}/import-b/b.h"
printf '#import "x.h"\n' >> "${tmp}/import-b/b.h"
printf '#import "import-a/a.h"\n#import "import-b/b.h"\nMAIN\n' > "${tmp}/import-path.h"

# include cycles have no guard to stop them
printf '#include "self.h"\n' > "${tmp}/self.h"
printf '#include "mutb.h"\nA\n' > "${tmp}/muta.h"
printf '#include "muta.h"\nB\n' > "${tmp}/mutb.h"

# bookkeeping for a large macro table
{
   for i in $(seq 1 100000)
   do
      echo "#define D${i} ${i}"
   done
} > "${tmp}/manydefs.h"

# --- 1. a guarded header included twice is expanded once -------------------

run once "${bin}" "${tmp}/once.h"
once_rss="${rss}"
once_rval="${rval}"
"${bin}" "${tmp}/once.h" 2>/dev/null | tokens > "${tmp}/once.tok"

run twice "${bin}" "${tmp}/twice.h"
twice_rss="${rss}"
"${bin}" "${tmp}/twice.h" 2>/dev/null | tokens > "${tmp}/twice.tok"

bad=""
if ! cmp -s "${tmp}/once.tok" "${tmp}/twice.tok"
then
   bad="twice differs from once"
fi
rss="${twice_rss}"
result guarded-twice 0 "${bad}"

bad=""
if [ "${once_rval}" != 0 ]
then
   bad="once failed"
fi
rss="${once_rss}"
result guarded-once 0 "${bad}"

# --- 2. #import resolves by path, not spelling ----------------------------

run import-path "${bin}" "${tmp}/import-path.h"
bad=""
if command -v gcc >/dev/null
then
   gcc -E -P "${tmp}/import-path.h" 2>/dev/null | tokens > "${tmp}/import.gcc.tok"
   tokens < "${tmp}/import-path.out" > "${tmp}/import.mulle.tok"
   cmp -s "${tmp}/import.gcc.tok" "${tmp}/import.mulle.tok" ||
      bad="token stream differs from gcc"
fi
# both bodies must appear exactly once, regardless of gcc
for body in X1 A_BODY X2 B_BODY MAIN
do
   count=$(grep -c "^${body}$" "${tmp}/import-path.out")
   [ "${count}" = 1 ] || bad="${bad:+${bad},}${body} appears ${count} times"
done
result import-path 0 "${bad}"

# --- 3. include cycles stop at the depth limit ----------------------------

for cycle in self muta
do
   run "${cycle}" "${bin}" "${tmp}/${cycle}.h"
   bad=""
   if ! grep -q "nested too deeply" "${tmp}/${cycle}.out" "${tmp}/${cycle}.err"
   then
      bad="no depth-limit diagnostic"
   fi
   result "cycle-${cycle}" any "${bad}"
done

# --- 4. a large macro table stays inside a sane footprint ----------------

run manydefs "${bin}" "${tmp}/manydefs.h"
bad=""
if [ "${rval}" = 0 ] && [ "${rss}" != "n/a" ] && [ "${rss}" -gt 262144 ]
then
   bad="maxrss over 256 MB"
fi
result manydefs 0 "${bad}"

echo
if [ "${fail}" -eq 0 ]
then
   echo "all ${cases} stress cases passed"
   exit 0
fi

echo "${fail} of ${cases} stress cases failed"
exit 1
