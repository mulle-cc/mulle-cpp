# GLSL ES 1.00 preprocessor corpus

Small, hand-written inputs for the GLSL dialect of `mulle-cpp`.

- `should-parse/` must exit `0`.
- `must-not-parse/` must exit non-zero and write a useful diagnostic to stderr.
- Diagnostics should point at the directive line (usually line 1).

Run the whole corpus with:

```sh
./run.sh                  # uses `mulle-sde product`
./run.sh /path/to/mulle-cpp
```

Run a single file with:

```sh
mulle-cpp --glsl-strict should-parse/minimal-vertex.glsl
mulle-cpp --glsl-strict must-not-parse/include.glsl
```

These are preprocessor tests, not full shader compiler tests. They do not need
to contain a valid `main()`; the focus is directive and macro behavior.

## GLSL ES 1.00 rules covered here

- `#version`, when present, must be the first non-comment content and must be
  exactly `100`.
- `#include` is not supported.
- Variadic macros are not supported.
- The `#` and `##` macro operators are not supported.
- Macro redefinition is an error.
- `#elif`, `#else`, and `#endif` without a matching `#if` are errors.
- Unterminated `#if` groups and unterminated comments are errors.
- `#if` expressions must be integer constant expressions.
- Unknown directives are errors.
- Inactive `#if 0` branches may contain otherwise-invalid directives and
  macros; skipped content must not trigger diagnostics.
- `#extension` and `#pragma` are accepted and ignored.
- `#line` changes the reported line number.
- `GL_ES` is predefined as `1` and `__VERSION__` as `100`.

## Expected diagnostics

The exact wording is not important yet, but the diagnostic should contain one
of the listed keywords.

| File | Should mention |
|---|---|
| `variadic-macro.glsl` | `variadic` |
| `stringize.glsl` | `#` / `not supported` |
| `token-paste.glsl` | `##` / `not supported` |
| `include.glsl` | `include` / `not supported` |
| `version-300.glsl` | `version` |
| `version-not-first.glsl` | `version` / `before` / `first` |
| `version-after-define.glsl` | `version` / `before` / `first` |
| `empty-version.glsl` | `version` |
| `unknown-directive.glsl` | `directive` / `syntax` |
| `elif-without-if.glsl` | `elif` / `without` / `syntax` |
| `else-without-if.glsl` | `else` / `without` / `syntax` |
| `endif-without-if.glsl` | `endif` / `without` / `syntax` |
| `unterminated-if.glsl` | `unterminated` / `if` |
| `unterminated-comment.glsl` | `unterminated` / `comment` |
| `macro-redefinition.glsl` | `redefinition` / `already` |
| `if-float.glsl` | `syntax` / `constant` / `integer` |
| `malformed-define.glsl` | `syntax` / `macro` / `paren` |
