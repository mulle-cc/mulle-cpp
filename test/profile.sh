#!/usr/bin/env bash
#
# Profile the mulle-core.h "real module header" bench row, the one where
# mulle-cpp is closest to gcc. Answers "why is this row slow" with numbers:
#
#   * which header trees 'mulle-sde searchpath header' offers, how many
#     includes each resolves, how many are distinct, and how long it takes
#   * wall/user/sys split
#   * syscall counts and the header lookup misses (access()) that a row full
#     of guarded re-includes pays for
#   * how much header text the row eats, for a MB/s figure
#   * where the instructions go, by function, and what the functions callgrind
#     can not name actually are (through the debug info, if the build has it)
#
# Every path comes from mulle-sde (project-dir, product --release, searchpath
# header) or from the host compiler itself. Nothing is hardcoded and nothing
# is searched for on disk.
#
# Build a Release product with debug info for the last part:
#
#   mulle-sde -DOTHER_CFLAGS=-g clean all
#   mulle-sde -DOTHER_CFLAGS=-g craft --release
#
# Usage: profile.sh [<runs>] [--dir <n>] [--callgrind] [--save <dir>]
#
#   <runs>        timed runs per header tree, default 5
#   --dir <n>     which header tree to profile in detail (strace/callgrind),
#                 default 0 (the one a compiler would use first)
#   --callgrind   add the instruction profile (about 40x slower)
#   --save <dir>  keep the raw strace/callgrind output in <dir>
#
set -uo pipefail

export LC_ALL=C

here="$( cd "$( dirname "$0" )" && pwd )"
root="$( mulle-sde project-dir )" || { echo "profile: not in a mulle-sde project" >&2; exit 1; }
cd "${root}" || exit 1

runs=5
which=0
use_callgrind=NO
save="$( mktemp -d )"
keep=NO
while [ $# -gt 0 ]
do
   case "$1" in
      --callgrind) use_callgrind=YES ;;
      --dir)       which="$2"; shift ;;
      --save)      save="$2"; keep=YES; shift ;;
      -*)          echo "profile: unknown option $1" >&2; exit 1 ;;
      *)           runs="$1" ;;
   esac
   shift
done
[ "${keep}" = "NO" ] && trap 'rm -rf "${save}"' EXIT
mkdir -p "${save}"

bin="$( mulle-sde product --release 2>/dev/null | head -n 1 )"
if [ -z "${bin}" ] || [ ! -x "${bin}" ]
then
   echo "profile: 'mulle-sde product --release' found no mulle-cpp, craft a Release build first" >&2
   exit 1
fi

# the predefined macros and <> search list bench.sh hands to mulle-cpp
cpp_defines=()
while IFS= read -r def
do
   name="${def%% *}"
   if [ "${name}" = "${def}" ]
   then
      cpp_defines+=( "-D${name}" )
   else
      cpp_defines+=( "-D${name}=${def#* }" )
   fi
done < <( gcc -dM -E -x c /dev/null 2>/dev/null | sed 's/^#define //')

cpp_includes=()
while IFS= read -r dir
do
   [ -n "${dir}" ] && [ -d "${dir}" ] && cpp_includes+=( -isystem "${dir}" )
done < <( gcc -E -v -x c /dev/null 2>&1 |
          sed -n '/^#include <\.\.\.> search starts here:/,/^End of search list\./p' |
          sed '1d;$d;s/^ //')

# every header tree 'mulle-sde searchpath header' offers that carries a
# mulle-core.h. Relative entries are relative to the project root.
core_dirs=()
while IFS= read -r dir
do
   [ -n "${dir}" ] || continue
   case "${dir}" in
      /*) ;;
      *)  dir="${root}/${dir}" ;;
   esac
   [ -r "${dir}/mulle-core/mulle-core.h" ] && core_dirs+=( "${dir}" )
done < <( mulle-sde searchpath header 2>/dev/null | tr ':' '\n')
if [ "${#core_dirs[@]}" -eq 0 ]
then
   echo "profile: no mulle-core/mulle-core.h in 'mulle-sde searchpath header'" >&2
   exit 1
fi

row_of()
{
   local dir="$1"
   ROW=( "${bin}" "${cpp_defines[@]}" "${cpp_includes[@]}" -I "${dir}"
         "${dir}/mulle-core/mulle-core.h" )
   # -H is an option and has to precede the source file
   HROW=( "${bin}" -H "${ROW[@]:1}" )
}

# milliseconds from EPOCHREALTIME, like bench.sh: no fork per sample
now()
{
   local t="${EPOCHREALTIME}"
   echo $(( ${t/./} / 1000 ))
}

echo "product : ${bin}"
echo "trees   : ${#core_dirs[@]}"
echo

echo "== header trees from 'mulle-sde searchpath header' =="
printf '   %-4s %9s %9s %9s %8s  %s\n' tree tokens includes distinct "min/med" path
idx=0
for dir in "${core_dirs[@]}"
do
   row_of "${dir}"
   tokens=$( "${ROW[@]}" 2>/dev/null | wc -c )
   "${HROW[@]}" 2>"${save}/trace-${idx}.txt" >/dev/null
   includes=$( grep -c '' "${save}/trace-${idx}.txt" )
   distinct=$( sed 's/^[. ]*//' "${save}/trace-${idx}.txt" | sort -u | wc -l )
   times=()
   for (( i = 0; i < runs; i++ ))
   do
      start=$( now)
      "${ROW[@]}" >/dev/null 2>&1
      times+=( $(( $( now) - start )) )
   done
   mapfile -t sorted < <( printf '%s\n' "${times[@]}" | sort -n )
   printf '   %-4s %9s %9s %9s %4s/%-3s  %s\n' "${idx}" "${tokens}" "${includes}" \
          "${distinct}" "${sorted[0]}" "${sorted[ $(( ${#sorted[@]} / 2 )) ]}" "${dir}"
   idx=$(( idx + 1 ))
done
echo

if [ "${which}" -ge "${#core_dirs[@]}" ]
then
   echo "profile: --dir ${which} out of range" >&2
   exit 1
fi
dir="${core_dirs[ which ]}"
row_of "${dir}"
echo "== tree ${which}: ${dir} =="
echo "   includes   $( grep -c '' "${save}/trace-${which}.txt" ) resolved," \
     "$( sed 's/^[. ]*//' "${save}/trace-${which}.txt" | sort -u | wc -l ) distinct"
echo "   re-included most:"
sed 's/^[. ]*//' "${save}/trace-${which}.txt" | sort | uniq -c | sort -rn |
   awk '$1 > 1' | head -5 | sed 's/^/      /'
echo

echo "== /usr/bin/time =="
/usr/bin/time -f '   wall %e  user %U  sys %S  maxrss %M KB' "${ROW[@]}" >/dev/null
echo

echo "== strace =="
strace -c -f -o "${save}/strace-all.txt" "${ROW[@]}" >/dev/null 2>&1
head -9 "${save}/strace-all.txt" | sed 's/^/   /'
echo
strace -f -e trace=openat,access -o "${save}/strace-lookup.txt" "${ROW[@]}" >/dev/null 2>&1
printf '   access attempts %s (%s failed)\n' \
       "$( grep -c 'access(' "${save}/strace-lookup.txt" )" \
       "$( grep -c 'access(.*ENOENT' "${save}/strace-lookup.txt" )"
printf '   openat attempts %s (%s failed)\n' \
       "$( grep -c 'openat(' "${save}/strace-lookup.txt" )" \
       "$( grep -c 'openat(.*ENOENT' "${save}/strace-lookup.txt" )"
echo "   probed most:"
grep 'access(' "${save}/strace-lookup.txt" | grep -oE '"[^"]+"' | tr -d '"' |
   sort | uniq -c | sort -rn | head -5 | sed 's/^/      /'

# How much header text the row actually eats, for a MB/s figure. Use the -H
# list: it is exactly the headers entered, while strace also sees ld.so,
# ld.so.cache and libc.so.6, which would double the total.
read -r bytes files <<<"$(
   sed 's/^[. ]*//' "${save}/trace-${which}.txt" | sort -u |
      while IFS= read -r f
      do
         [ -f "${f}" ] && stat -c '%s' "${f}"
      done | awk '{ b += $1; n++ } END { print b+0, n+0 }' )"
printf '   header text %s bytes in %s files (%s KB/header)\n' \
       "${bytes}" "${files}" "$(( files ? bytes / files / 1024 : 0 ))"
echo

if [ "${use_callgrind}" = "YES" ]
then
   echo "== callgrind =="
   # the code symbols, to work out where the binary was loaded
   nm -n --defined-only "${bin}" 2>/dev/null |
      awk '$2 ~ /^[tT]$/ && $3 !~ /\./ { print $1, $3 }' > "${save}/syms.txt"
   valgrind --tool=callgrind --dump-instr=yes \
            --callgrind-out-file="${save}/callgrind.out" \
            "${ROW[@]}" >/dev/null 2>"${save}/callgrind.log"
   grep 'Collected' "${save}/callgrind.log" | tail -1 | sed 's/^/   /'
   # Sum the self cost per function straight from the callgrind file;
   # callgrind_annotate is not installed here. callgrind names functions by
   # id and leaves plenty of them anonymous in an optimised build, so for the
   # anonymous ones take their instruction addresses, map them back through
   # the debug info and scatter their cost over the functions they are in.
   python3 - "${save}/callgrind.out" "${bin}" "${save}/syms.txt" <<'CALLGRIND' | sed 's/^/   /'
import sys, re, subprocess, collections

cost, addrs, names = collections.Counter(), collections.defaultdict(list), {}
cur, callcost, total, addr = None, False, 0, None
ident = re.compile(r'^fn=\((\d+)\)(?:\s+(.*))?$')

for line in open(sys.argv[1], errors='replace'):
    if line.startswith('fn='):
        callcost = False
        addr = None
        m = ident.match(line.rstrip('\n'))
        if m:
            cur = m.group(1)
            if m.group(2) is not None:
                names[cur] = m.group(2)
        continue
    if line.startswith('calls='):
        callcost = True
        continue
    if cur is None or line[:6] in ('cfn=(', 'cfl=(', 'cfi=(', 'fl=('):
        continue
    parts = line.split()
    # 'positions: instr line' makes a cost line "<instr> <line> <Ir>"; header
    # lines like 'summary:' or 'totals:' start with a word and are skipped
    if len(parts) < 3 or parts[0][0] not in '+-*0123456789':
        continue
    if callcost:            # the single line after calls= is the callee's
        callcost = False
        continue
    try:
        c = int(parts[-1])
    except ValueError:
        continue
    cost[cur] += c
    total += c
    pos = parts[0]
    if pos.startswith('0x'):
        addr = int(pos, 16)     # first line of a block can be absolute
    elif addr is not None and pos[0] in '+-':
        addr += int(pos)        # the rest are offsets from it
    if addr is not None:
        addrs[cur].append((addr, c))

print('total Ir %d' % total)
for i, c in cost.most_common(12):
    print('%12d %5.1f%%  %s' % (c, 100.0 * c / total, names.get(i, '(unnamed id %s)' % i)))

syms = {}
for line in open(sys.argv[3]):
    f = line.split()
    if len(f) == 2:
        syms.setdefault(f[1], int(f[0], 16))

# callgrind reports the load address, the symbol table the link time address;
# any function that appears in both gives the offset between them
base = None
for i, name in names.items():
    if name in syms and addrs.get(i):
        base = min(a for a, _ in addrs[i]) - syms[name]
        break

unnamed = [ i for i in addrs if i not in names]
if unnamed and base is not None:
    per_addr = collections.Counter()
    for i in unnamed:
        for a, c in addrs[i]:
            per_addr[a] += c
    keys = list(per_addr)
    out = subprocess.run(['addr2line', '-a', '-f', '-C', '-i', '-e', sys.argv[2]],
                         input='\n'.join('0x%x' % (a - base) for a in keys),
                         capture_output=True, text=True).stdout.splitlines()
    # with -a every address starts a group and the first name after it is the
    # innermost frame, which is the function the code was inlined from
    frame, at, got = None, None, {}
    for line in out:
        if line.startswith('0x'):
            at = int(line, 16)
            got[at] = None
        elif at is not None and got.get(at) is None:
            got[at] = line
    resolved = collections.Counter()
    for a in keys:
        resolved[got.get(a - base) or '(no line info)'] += per_addr[a]
    print()
    print('what the unnamed %d Ir are:' % sum(per_addr.values()))
    for n, c in resolved.most_common(12):
        print('%12d %5.1f%%  %s' % (c, 100.0 * c / total, n))
CALLGRIND
   echo
fi

if [ "${keep}" = "YES" ]
then
   echo "kept: ${save}"
fi
