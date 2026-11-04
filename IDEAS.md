IDEAS:

Turning Objective-C into C

* flatten #imports into .c files
* keep #include directives as is (includes shouldn't call #import) then,
enforce this in the cpp elsewhere, though this doesn't 100% fix the problem
* keep all other directives as is


Within @interface @end (@protocol @end) and so forth convert all
`#if (FOO & BAR) == ZZZ` expressions to `#define __OBJC_DEFINE_WHATEVER_FOO (FOO & BAR) == ZZZ`. Attach this to @interface declaration somehow (possibly taggging each
element), to be used in generating the struct later. The interface at this
point could only emit a forward declaration of.

What about contained static inline functions ?? That use @defs() ?
Good question. Why not emit the struct just right now ?

```
struct __objc_class_whatever
{
#define __OBJC_DEFINE_WHATEVER_FOO  defined( FOO) && defined( BAR)
#if __OBJC_DEFINE_WHATEVER_FOO
   int   _ivar1;
#endif
}
```


Got to slurp all tokens in from the current "if" depth until "@end", check
that if depth is matching otherwise bail. Can't handle this:

```
@interface Foo

#if X
@end
#else
@end
#endif
```

Now with the whole text available, we can construct the struct from ivars and
properties. Internally construct an interface object and put the method
declarations there (along with ivars and properties and prototypes).

Emit anything else we have slurped up, but haven't used.


---
@interface Foo
@end
---


---
@implementation Bar
@end
---
