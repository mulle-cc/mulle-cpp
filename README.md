# mulle-cpp

A preprocessor for mulle-cc. This will output a token stream to `stdout`.

Options            | Description
-------------------|-------------------
`-iquote`          | Includes for "", prepended to I paths
`-I`               | Includes for "", prepended to system paths
`-isystem`         | Includes for <>, prepended to default system path
`-isysroot <dir>`  | Set SYSROOT
&nbsp;             | &nbsp;
`-H`               | print headers to stderr as they are read
`-D<name>[=value]` | define a macro
`-U<name>`         | undefine a macro



# Build

This is a [mulle-sde](https://mulle-sde.github.io/) project.

It has it's own virtual environment, that will be automatically setup for you
once you enter it with:

```
mulle-sde mulle-cpp
```

Now you can let **mulle-sde** fetch the required dependencies and build the
project for you:

```
mulle-sde craft
```

# Links

mulle-cpp tries to implement all the rules as outlined here:

[gnu cpp](https://gcc.gnu.org/onlinedocs/gcc-2.95.3/cpp_1.html]