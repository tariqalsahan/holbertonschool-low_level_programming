# Valgrind analysis

> **Source.** Valgrind was run on all four programs (Ubuntu 22.04 course sandbox, Valgrind 3.18.1).
> The findings below interpret that run. Block names are those of
> `memory_maps.md`.

Command, from `programs/` after `make`:

```
valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes ./NAME
```

| Program | Errors reported | Leak reported |
|---|---|---|
| `stack_example` | none | none |
| `aliasing_example` | 3 invalid accesses | none |
| `heap_example` | none | 6 bytes in 1 block, definitely lost |
| `crash_example` | 1 invalid write, then SIGSEGV | see `crash_report.md` |

## `aliasing_example`

H is 20 bytes, allocated at line 12 (called from line 30), freed at line 38.

| Report | Line | Position in H | Misuse |
|---|---|---|---|
| Invalid read of size 4 | 42 | 8 bytes inside a freed block | use-after-free: reads `b[2]` |
| Invalid write of size 4 | 44 | 12 bytes inside a freed block | use-after-free: writes `b[3]` |
| Invalid read of size 4 | 45 | 12 bytes inside a freed block | use-after-free: reads `b[3]` |

All three have one cause: `b` is an alias of `a`, and `free(a)` ended the
lifetime of the single object both point to. The indices are in bounds, so
this is a **lifetime** violation, not a buffer overflow. The write is the most
dangerous: the allocator may already have reused that memory.

There is no leak: 2 allocations (H and the `stdout` buffer) and 2 frees. Line
40 uses the dangling pointer's value without dereferencing it, and Memcheck
did not report it.

In the log the three errors appear **before** the program's own messages. That
is not the execution order: output was redirected, so `printf` text stayed in
its buffer while Valgrind wrote its messages immediately.

## `heap_example`

- **Report:** `6 bytes in 1 blocks are definitely lost`, allocated by `malloc`
  at line 21, in `person_new`, called from line 51.
- **Object:** An, the copy of `"Alice"`.
- **Misuse:** leak due to lost ownership. `person_free_partial` (line 41)
  frees the struct without first freeing `p->name`.
- **Why Bob does not leak:** lines 66 and 67 free the name, then the struct.
- **Heap summary:** 5 allocations (4 by the program, 1 `stdout` buffer), 4
  frees, 6 bytes in use at exit.
- **Also in the code, not triggered:** the error path (lines 56 to 59) uses
  the same partial free, so it would leak a name too.
- **Fix (not applied):** `free(p->name);` before `free(p);`.

## `stack_example`

All accesses are to live, initialized stack objects, and the program makes no
heap allocation of its own. Valgrind reported 0 errors; the single 4,096 byte
allocation is the `stdout` buffer. A clean result says
nothing about stack lifetimes in general: Memcheck does not check stack array
bounds.

## AI explanations that are partly or fully wrong

| Claim | Verdict |
|---|---|
| (AI-written, commit `3b7710e`) A program with `printf` shows only its own allocations | Wrong: `heap_example` showed 5 allocations, not 4 |
| Candidate: `heap_example` leaks the whole `alice` object | Wrong: A is freed at line 41; only An is lost |
| Candidate: `b = a` creates a second array that also needs `free` | Wrong: one block; a second `free` would be a double free |
| Candidate: `b[2]` is safe if it still prints 22 | Wrong: the normal run printed `121275051`, Valgrind's run printed 22 |

The candidates were proposed by an AI tool (Claude) and checked against the
source lines and the run above.
