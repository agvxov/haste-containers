# Haste containers
> Family of generic and type-safe C23 containers.

> [!NOTE]
> Out of convenience, all headers compile cleanly under C++23 as well.

## Syntax

Every container share a very similar tho not perfectly identical interface,
as some containers support functions that others do not.

TL;DR:
```c
example_t(int) e = {};          // zero initialization is initialization

ex_size(e);                     // live element count
ex_cap(e);                      // allocated / static capacity
ex_add(e, 2);                   // insert / append element
ex_pop(e);                      // remove and return element
ex_a(e, 1) = 1;                 // safe lvalue access (resizes or wraps as applicable)
ex_A(e, 0) = 1;                 // unsafe lvalue access (guarded by HASTE_ASSERT)
ex_foreach(auto it, e) { ; }    // iterate via container iterator...
ex_foreach(it2, e)     { ; }    // ...or reusing your existing iterator
ex_clear(e);                    // reset live count without freeing capacity

// heap-backed containers only
ex_resize(e, 16);               // reserve / resize capacity
ex_destroy(e);                  // release heap memory
```

Concrete example:
```c
hmap_t(const char *, int) my_hashmap = {};

hm_a(my_hashmap, "HW") = 1;     // OK
hm_add(my_hashmap, "OS", 2);    // OK

hm_a(my_hashmap, "HW") = "one"; // NOT OK: compile-time type error

hm_destroy(my_hashmap);
```

> [!TIP]
> Consult the headers and `test/` suite for full examples.

---

## Usecase

Our data structures are optimized for:
* programmer convenience
* speed on a single thread (x86\_64 little-endian)

They are **not** optimized for:
* space
* multithreading
* lifetime ownership

---

## Contents

| Header                         | Type                  | Description |
| :----------------------------- | :-------------------- | :---------- |
| [hvec.h](hvec.h)               | `hvec_t(T)`           | Dynamic vector |
| [hlist.h](hlist.h)             | `hlist_t(T)`          | Doubly-linked list over `hvec_t` |
| [hmap.h](hmap.h)               | `hmap_t(K, V)`        | Open-addressing hash map supporting primitive integer, floating-point, pointer, and C-string keys |
| [hset.h](hset.h)               | `hset_t(K)`           | Type-distinct open-addressing hash set sharing the `hmap.h` core |
| [hstack.h](hstack.h)           | `hstack_t(T, N)`      | Fixed-capacity LIFO stack |
| [hringbuffer.h](hringbuffer.h) | `hringbuffer_t(T, N)` | Fixed-capacity overwriting circular history buffer |
| [haste.h](haste.h)             |  N/A                  | Umbrella header including the entire family |

---

## Macro hygiene

The library uses macros extensively, however we try to be strict about them:
* every function like macro is an expression and not a statement
  (everything except foreach and \_t macros)
* no GNU statement expressions; they are very cool, but not standard and therefor avoided
* there is no double evaluation anywhere

---

## Testing

I actually do testing because I like testing.

Dynamic tests use Criterion and can be executed with `make test`.

We have multiple types of tests:

| Annotation  | Description |
| :---------- | :---------- |
| Atomic-test | Small, replicated between containers when possible to also help with consistency |
| Stress-test | Complex case of throwing shit at the wall |
| Smoke-test  | Basic C++ compatibility assurence |
| Fail-test   | Make sure that malformed type usage does not compiler |

Every header must pass Asan and `-Wall -Wextra -Wpedantic`.

---

## Error Handling

Contract violations (out-of-bounds `*_A`, popping an empty container, `hstack_t` overflow, invalid iterators)
trigger `HASTE_ASSERT(cond, msg)` in [hcommon.h](hcommon.h), which prints file, line, function, message,
and failing expression to `stderr` before aborting (disabled under `NDEBUG`, or overridable before including headers).

Allocation failures (`malloc`/`calloc`/`realloc`) are treated as fatal via `HASTE_ASSERT`.

---

## Notes

This project was inspired by [klib](https://github.com/attractivechaos/klib)
and the [writings of Daniel Hooper](https://danielchasehooper.com/posts/typechecked-generic-c-data-structures/).
