#! /bin/sh

TMPFILE="/tmp/random-32K.bin"

PATH="${PWD}/kitchen/Debug:$PATH"


while :
do
   dd if=/dev/urandom of="${TMPFILE}" bs=32K count=1 > /dev/null 2>&1
   if ! mulle-cpp "${TMPFILE}"
   then
      echo "failed with \"${TMPFILE}\"" >&2
      exit 1
   fi
done


