#! /usr/bin/env bash

#
# BE SURE THAT THE TESTS WERE WORKING 100% BEFORE THIS
#
# Sometimes a change in the preprocessor affects all output.
# To redo all the test by hand would be crazy.
#

TEST_DIR="`mulle-sde project-dir`"

EXE="${TEST_DIR}/dependency/bin/mulle-cpp"

[ -x "${EXE}" ] || exit 1

start=${1:-[0-9]*_*} # unquoted for expansion
if [ -z "$start" ]
then
   start="."
fi

USER_PWD="${PWD}"

for i in `find ${start} -name "*.args" -print`
do
   stdout="`basename "$i" .args`.stdout"
   stdin="`basename "$i" .args`.stdin"
   args="`basename "$i"`"
   dir="`dirname "$i"`"
   (
      cd "${dir}" || exit 1

      if [ -f "${stdout}" ]
      then

         echo "----------------------------------------------------------" >&2
         echo "${args} (${dir#${USER_PWD}/})"                              >&2
         echo "----------------------------------------------------------" >&2

         if [ -f "${stdin}" ]
         then
            "${EXE}" `cat "${args}"` < "${stdin}" > "${stdout}"
         else
            "${EXE}" `cat "${args}"` > "${stdout}"
         fi
      else
         echo "${args} has not stdout" >&2
      fi
   )
done
