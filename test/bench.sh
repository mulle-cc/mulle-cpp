#!/usr/bin/env bash
#
# Benchmark mulle-cpp against gcc/clang on generated and real inputs.
#
# Expects a Release build of mulle-cpp. Set MULLE_CPP to its path, otherwise
# the Release product reported by `mulle-sde product --release` is used.
# System gcc and clang are used for comparison.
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
   # Only the Release product is timed. Asking for kitchen-dir instead would
   # follow the configured build style and hand back a Debug binary, and
   # scanning the shared cache by name also matches mulle-cpp-engine-* and
   # mulle-cpp-test-*. A Debug binary is several times slower than Release,
   # so timing it would say nothing about the program's real speed.
   bin="$( cd "${here}/.." && mulle-sde product --release 2>/dev/null | head -n 1)"
fi
if [ -z "${bin}" ] || [ ! -x "${bin}" ]
then
   echo "bench: 'mulle-sde product --release' found no mulle-cpp, craft a Release build first (or set MULLE_CPP)" >&2
   exit 1
fi

# mulle-cpp brings no predefined macro set of its own, so real headers like
# mulle-core.h stop at #error("Unrecognized compiler!"). Ask the host compiler
# for its predefined macros and hand them to mulle-cpp, so it sees the same
# world gcc does. Keep them out of the gcc/clang/tcc rows, which have their own.
cpp_defines=()
cpp_includes=()
if command -v gcc >/dev/null
then
   while IFS= read -r def
   do
      name="${def%% *}"
      if [ "${name}" = "${def}" ]
      then
         cpp_defines+=( "-D${name}" )
      else
         cpp_defines+=( "-D${name}=${def#* }" )
      fi
   done < <(gcc -dM -E -x c /dev/null 2>/dev/null | sed 's/^#define //')

   # gcc searches these dirs implicitly and system headers depend on that:
   # stdio.h includes <stddef.h>, which exists only in gcc's private dir
   # (/usr/lib/gcc/<triplet>/<version>/include), never in /usr/include.
   # gcc prints its real <> search list on request, so take that rather than
   # hardcoding a guess. (tcc has the same kind of list baked into its binary.)
   while IFS= read -r gcc_dir
   do
      if [ -n "${gcc_dir}" ] && [ -d "${gcc_dir}" ]
      then
         cpp_includes+=( "-isystem" "${gcc_dir}" )
      fi
   done < <(gcc -E -v -x c /dev/null 2>&1 |
               sed -n '/^#include <\.\.\.> search starts here:/,/^End of search list\./p' |
               sed '1d;$d;s/^ //')
fi

tmp="$(mktemp -d)"
# KEEP=1 leaves the generated tree and inputs behind, so a row can be measured
# again afterwards (rowcost.sh) instead of being rebuilt by hand.
if [ -n "${KEEP:-}" ]
then
   echo "tmp: ${tmp}"
else
   trap 'rm -rf "${tmp}"' EXIT
fi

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
   local i start end min median bytes
   local failed=0
   local times=()

   # Report the output volume with the time. A row that emits a hundred times
   # the text of another looks absurd next to it otherwise: stdio.h is 13 KB,
   # the fake libc driver is over a megabyte. Count tokens, not raw bytes: we
   # can not emit -P, so raw output would charge us for line markers and for
   # spaces gcc never prints. tokens/median is MB/s because one byte per
   # microsecond is one megabyte per second.
   bytes=$( "$@" 2>/dev/null | tokens_only | wc -c)

   for (( i = 0; i < runs; i++ ))
   do
      start="${EPOCHREALTIME/[.,]/}"
      "$@" >/dev/null 2>&1 || failed=1
      end="${EPOCHREALTIME/[.,]/}"
      times+=( $(( end - start)) )   # microseconds
   done
   mapfile -t times < <( printf '%s\n' "${times[@]}" | sort -n)
   min="${times[ 0]}"
   median="${times[ $(( runs / 2))]}"
   awk -v label="${label}" -v min="${min}" -v median="${median}" -v bytes="${bytes}" '
      BEGIN {
         rate = ( median > 0 ) ? bytes / median : 0
         printf "%-14s min %6.1f ms  median %6.1f ms  %8.1f KB  %6.1f MB/s\n",
                label, min / 1000, median / 1000, bytes / 1024, rate
      }
   '
   # a row that errors out is fast and meaningless: say so instead of
   # printing a number that looks like a win
   if [ "${failed}" = 1 ]
   then
      printf '%-14s FAILED (non-zero exit)\n' "${label}" >&2
   fi
   return 0
}

# tokens only: drop line markers, then all whitespace. Two runs that agree
# here produced the same text, whatever they did to spacing.
tokens_only()
{
   sed -e '/^[[:space:]]*#/d' | tr -d '[:space:]'
}

echo "mulle-cpp: ${bin}"
echo "runs: ${runs}"
echo

for input in "${tmp}/big.c" "${tmp}/plain.c"
do
   name="$(basename "${input}")"
   lines=$(wc -l < "${input}")
   echo "== ${name} (${lines} lines) =="
   timeit "mulle-cpp"       "${bin}" "${cpp_defines[@]}" "${cpp_includes[@]}" "${input}"
   command -v gcc   >/dev/null && timeit "gcc -E -P"   gcc -E -P "${input}"
   command -v clang >/dev/null && timeit "clang -E -P" clang -E -P "${input}"
   command -v tcc   >/dev/null && timeit "tcc -E -P"   tcc -E -P "${input}"
   echo
done

# mulle-core.h is a real module header from the dependency tree: it pulls in
# mulle-allocator, mulle-container and friends, so its include path is much
# heavier than a single system header. mulle-sde knows where a compiler is
# told to look, so take the first entry of its header search path that
# carries the header instead of guessing directory names. Skip those rows
# when there is none.
project="$( cd "${here}/.." && pwd )"
dep_include=""
while IFS= read -r candidate
do
   [ -n "${candidate}" ] || continue
   case "${candidate}" in
      /*) ;;
      *)  candidate="${project}/${candidate}" ;;
   esac
   if [ -r "${candidate}/mulle-core/mulle-core.h" ]
   then
      dep_include="${candidate}"
      break
   fi
done < <( cd "${here}/.." && mulle-sde searchpath header 2>/dev/null | tr ':' '\n' )

# --- a fake <...> tree that every compiler reads ---------------------------
#
# The real-header rows are not a fair comparison: gcc, clang and tcc search
# different directories, and glibc's __GLIBC_USE/__GNUC_PREREQ branches emit
# different amounts of text per compiler, so those rows mix header
# differences into the timing. This tree is passed to all four with -isystem,
# which shadows every standard header for every one of them, and its bodies do
# not depend on any compiler's predefined macros. Same bytes in, same tokens
# out, so the row measures the preprocessor and nothing else.
fake_isystem="${tmp}/isystem"
mkdir -p "${fake_isystem}/sys" "${fake_isystem}/netinet"

cat > "${fake_isystem}/features.h" <<'FAKE_FEATURES'
#ifndef _FAKE_FEATURES_H
#define _FAKE_FEATURES_H 1

/* a compiler that found the real headers would not see this */
#define FAKE_LIBC_TREE 1

/* pinned answers: no branch in this tree may depend on the compiler */
#define __GLIBC_USE( feature) 0
#define __GLIBC_PREREQ( a, b) 1
#define __glibc_has_attribute( attr) 1
#define __glibc_has_builtin( name) 1
#define __glibc_has_extension( name) 1
#define __glibc_has_feature( name) 1

#if defined( __GNUC__)
# define __GNUC_PREREQ( major, minor) \
   ((__GNUC__ > (major)) || (__GNUC__ == (major) && __GNUC_MINOR__ >= (minor)))
#else
# define __GNUC_PREREQ( major, minor) 0
#endif

#endif
FAKE_FEATURES

cat > "${fake_isystem}/sys/cdefs.h" <<'FAKE_CDEFS'
#ifndef _FAKE_SYS_CDEFS_H
#define _FAKE_SYS_CDEFS_H 1

#include <features.h>

/* the attributes are spelled out unconditionally: whether a compiler would
 * accept them is irrelevant, only their expansion is being measured */
#define __THROW __attribute__((__nothrow__ , __leaf__))
#define __THROWNL __attribute__((__nothrow__))
#define __NTH( proto) proto __THROW
#define __nonnull( params) __attribute__((__nonnull__ params))
#define __wur __attribute__((__warn_unused_result__))
#define __attribute_malloc__ __attribute__((__malloc__))
#define __attribute_pure__ __attribute__((__pure__))
#define __attribute_const__ __attribute__((__const__))
#define __attribute_alloc_size__( params) __attribute__((__alloc_size__ params))
#define __attribute_alloc_align__( params) __attribute__((__alloc_align__ params))
#define __attribute_format_arg__( x) __attribute__((__format_arg__ (x)))
#define __attribute_deprecated_msg__( msg) __attribute__((__deprecated__ (msg)))
#define __always_inline inline __attribute__((__always_inline__))
#define __glibc_likely( cond) __builtin_expect( !!(cond), 1)
#define __glibc_unlikely( cond) __builtin_expect( !!(cond), 0)
#define __restrict restrict
#define __STRING( x) #x
#define __CONCAT( x, y) x ## y
#define __BEGIN_DECLS
#define __END_DECLS

#endif
FAKE_CDEFS

cat > "${fake_isystem}/stddef.h" <<'FAKE_STDDEF'
#ifndef _FAKE_STDDEF_H
#define _FAKE_STDDEF_H 1

typedef unsigned long size_t;
typedef long ptrdiff_t;
typedef unsigned int wchar_t;

#define NULL ((void *) 0)
#define offsetof( type, member) ((size_t) &((type *) 0)->member)

#endif
FAKE_STDDEF

cat > "${fake_isystem}/stdint.h" <<'FAKE_STDINT'
#ifndef _FAKE_STDINT_H
#define _FAKE_STDINT_H 1

typedef signed char int8_t;
typedef short int16_t;
typedef int int32_t;
typedef long int64_t;
typedef unsigned char uint8_t;
typedef unsigned short uint16_t;
typedef unsigned int uint32_t;
typedef unsigned long uint64_t;
typedef long intptr_t;
typedef unsigned long uintptr_t;

#define INT8_MAX 127
#define INT16_MAX 32767
#define INT32_MAX 2147483647
#define INT64_MAX 9223372036854775807L
#define UINT8_MAX 255
#define UINT16_MAX 65535
#define UINT32_MAX 4294967295U
#define UINT64_MAX 18446744073709551615UL
#define INT_MAX 2147483647
#define UINT_MAX 4294967295U
#define SIZE_MAX 18446744073709551615UL

#endif
FAKE_STDINT

cat > "${fake_isystem}/limits.h" <<'FAKE_LIMITS'
#ifndef _FAKE_LIMITS_H
#define _FAKE_LIMITS_H 1

#define CHAR_BIT 8
#define SCHAR_MAX 127
#define SHRT_MAX 32767
#define INT_MAX 2147483647
#define LONG_MAX 9223372036854775807L
#define UCHAR_MAX 255
#define USHRT_MAX 65535
#define UINT_MAX 4294967295U
#define ULONG_MAX 18446744073709551615UL
#define PATH_MAX 4096

#endif
FAKE_LIMITS

cat > "${fake_isystem}/errno.h" <<'FAKE_ERRNO'
#ifndef _FAKE_ERRNO_H
#define _FAKE_ERRNO_H 1

extern int fake_errno;
#define errno fake_errno
#define EAGAIN 11
#define EINVAL 22
#define ENOMEM 12
#define EEXIST 17
#define ENOENT 2

#endif
FAKE_ERRNO

cat > "${fake_isystem}/stdbool.h" <<'FAKE_STDBOOL'
#ifndef _FAKE_STDBOOL_H
#define _FAKE_STDBOOL_H 1

#define bool _Bool
#define true 1
#define false 0

#endif
FAKE_STDBOOL

cat > "${fake_isystem}/stdarg.h" <<'FAKE_STDARG'
#ifndef _FAKE_STDARG_H
#define _FAKE_STDARG_H 1

typedef __builtin_va_list va_list;
#define va_start( ap, last) __builtin_va_start( ap, last)
#define va_end( ap) __builtin_va_end( ap)
#define va_arg( ap, type) __builtin_va_arg( ap, type)
#define va_copy( dst, src) __builtin_va_copy( dst, src)

#endif
FAKE_STDARG

# every other header has the same shape: guards, both macro layers above and
# enough declarations that including it actually costs something
fake_headers=( assert.h ctype.h dirent.h fcntl.h float.h iconv.h inttypes.h
               locale.h math.h poll.h pthread.h sched.h signal.h stdalign.h
               stdio.h stdlib.h string.h termios.h time.h uchar.h unistd.h
               wchar.h wctype.h netinet/in.h sys/ioctl.h sys/mman.h
               sys/resource.h sys/select.h sys/socket.h sys/stat.h sys/time.h
               sys/types.h sys/uio.h sys/utsname.h sys/wait.h )

# whatever the mulle-core tree includes must exist here too, otherwise a
# compiler would fall through to its real headers and the row stops being
# hermetic. Headers that ship with the dependency itself are left alone:
# -I precedes -isystem, so they win anyway.
if [ -n "${dep_include}" ]
then
   while IFS= read -r header
   do
      [ -r "${dep_include}/${header}" ] && continue
      case " ${fake_headers[*]} " in
         *" ${header} "*) continue ;;
      esac
      fake_headers+=( "${header}" )
   done < <(grep -rhoE '#[[:space:]]*include[[:space:]]*<[^>]+>' "${dep_include}" 2>/dev/null |
            sed -E 's/.*<//;s/>$//' | sort -u)
fi

# the hand written headers are part of the tree too, and the driver includes
# them first
fake_all=( features.h sys/cdefs.h stddef.h stdint.h limits.h errno.h
           stdbool.h stdarg.h )

fake_decls=200
for header in "${fake_headers[@]}"
do
   name="$(printf '%s' "${header}" | tr 'a-z/.-' 'A-Z___')"
   mkdir -p "${fake_isystem}/$(dirname "${header}")"
   {
      printf '#ifndef FAKE_%s_H\n#define FAKE_%s_H 1\n\n' "${name}" "${name}"
      printf '#include <features.h>\n#include <sys/cdefs.h>\n#include <stddef.h>\n#include <stdint.h>\n\n'
      printf 'typedef unsigned long fake_%s_word;\n\n' "${name}"
      for (( d = 0; d < fake_decls; d++ ))
      do
         printf 'extern int fake_%s_%d( const char *a, size_t n, int64_t v) __THROW __nonnull( (1)) __wur;\n' "${name}" "${d}"
      done
      printf '\n#if __GLIBC_USE( FAKE_%s_WIDE)\nextern void fake_%s_wide( void);\n#endif\n' "${name}" "${name}"
      printf '\n#endif\n'
   } > "${fake_isystem}/${header}"
   fake_all+=( "${header}" )
done

# a driver that includes the whole tree, so include resolution is timed too
{
   for header in "${fake_all[@]}"
   do
      printf '#include <%s>\n' "${header}"
   done
   printf '\n#if FAKE_LIBC_TREE\nFAKE_TREE_USED\n#endif\n\nint main_( void)\n{\n   return( 0);\n}\n'
} > "${tmp}/fake-libc.c"

fake_lines=$(cat "${fake_isystem}"/*.h "${fake_isystem}"/*/*.h 2>/dev/null | wc -l)
echo "== fake libc (hermetic -isystem, ${fake_lines} lines) =="
timeit "mulle-cpp"       "${bin}" "${cpp_defines[@]}" -isystem "${fake_isystem}" "${tmp}/fake-libc.c"
command -v gcc   >/dev/null && timeit "gcc -E -P"   gcc -E -P -isystem "${fake_isystem}" "${tmp}/fake-libc.c"
command -v clang >/dev/null && timeit "clang -E -P" clang -E -P -isystem "${fake_isystem}" "${tmp}/fake-libc.c"
command -v tcc   >/dev/null && timeit "tcc -E -P"   tcc -E -P -x c -isystem "${fake_isystem}" "${tmp}/fake-libc.c"

# a row is only hermetic if every compiler actually read the fake tree, and
# it only counts if the token streams agree
if ! "${bin}" "${cpp_defines[@]}" -isystem "${fake_isystem}" "${tmp}/fake-libc.c" 2>/dev/null | grep -q FAKE_TREE_USED
then
   echo "fake libc: mulle-cpp did not read the fake tree" >&2
fi
if command -v gcc >/dev/null
then
   if cmp -s <( "${bin}" "${cpp_defines[@]}" -isystem "${fake_isystem}" "${tmp}/fake-libc.c" 2>/dev/null | tokens_only) \
             <( gcc -E -P -isystem "${fake_isystem}" "${tmp}/fake-libc.c" 2>/dev/null | tokens_only)
   then
      echo "fake libc: mulle-cpp token stream == gcc"
   else
      echo "fake libc: mulle-cpp token stream differs from gcc" >&2
   fi
fi
echo

if [ -r /usr/include/stdio.h ]
then
   echo "== stdio.h (real header) =="
   timeit "mulle-cpp"       "${bin}" "${cpp_defines[@]}" "${cpp_includes[@]}" /usr/include/stdio.h
   command -v gcc   >/dev/null && timeit "gcc -E -P"   gcc -E -P /usr/include/stdio.h
   command -v clang >/dev/null && timeit "clang -E -P" clang -E -P /usr/include/stdio.h
   # tcc derives the input language from the file name and refuses a bare
   # .h file ("unrecognized file type"), which silently turned this row into
   # a 1-byte error run that looked like the fastest result on the board
   command -v tcc   >/dev/null && timeit "tcc -E -P"   tcc -E -P -x c /usr/include/stdio.h
   echo
fi

if [ -n "${dep_include}" ]
then
   core_header="${dep_include}/mulle-core/mulle-core.h"

   # the same payload, but with the fake libc shadowing every standard header:
   # now the four compilers differ only in what they do with the mulle headers
   echo "== mulle-core.h (fake std headers) =="
   timeit "mulle-cpp"       "${bin}" "${cpp_defines[@]}" -isystem "${fake_isystem}" -I "${dep_include}" "${core_header}"
   command -v gcc   >/dev/null && timeit "gcc -E -P"   gcc -E -P -isystem "${fake_isystem}" -I "${dep_include}" "${core_header}"
   command -v clang >/dev/null && timeit "clang -E -P" clang -E -P -isystem "${fake_isystem}" -I "${dep_include}" "${core_header}"
   command -v tcc   >/dev/null && timeit "tcc -E -P"   tcc -E -P -x c -isystem "${fake_isystem}" -I "${dep_include}" "${core_header}"
   echo

   echo "== mulle-core.h (real module header) =="
   timeit "mulle-cpp"       "${bin}" "${cpp_defines[@]}" "${cpp_includes[@]}" -I "${dep_include}" "${core_header}"
   command -v gcc   >/dev/null && timeit "gcc -E -P"   gcc -E -P -I "${dep_include}" "${core_header}"
   command -v clang >/dev/null && timeit "clang -E -P" clang -E -P -I "${dep_include}" "${core_header}"
   command -v tcc   >/dev/null && timeit "tcc -E -P"   tcc -E -P -x c -I "${dep_include}" "${core_header}"
fi
