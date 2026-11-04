#! /usr/bin/env bash



create()
{
   local loops="$1" 
   local line="$2"

   local x

   x=0
   while [ $x -lt $loops ]
   do
       echo "$line"
       x=$(( $x + 1))
   done
}

create 100000 "// 012345678901234567890123456789 */"

