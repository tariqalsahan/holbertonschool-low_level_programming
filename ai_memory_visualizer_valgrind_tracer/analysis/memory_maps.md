# Memory maps: `stack_example`, `aliasing_example`, `heap_example`

> **Method.** Maps drawn from the course sources, then checked against a build
> with the provided `Makefile`, a normal run and a Valgrind run (Ubuntu 22.04 course sandbox, Valgrind 3.18.1).
> Block names are symbolic. Sizes are for 64-bit Linux.

Stack objects live until their function (or recursive call) returns. Heap
objects live from `malloc` until `free`, whatever function allocated them.

## 1. `stack_example.c` (stack only)

The program calls no `malloc`. (`printf` may allocate a `stdout` buffer,
which belongs to the C library.)

Deepest point of the recursion, inside `dump_frame("enter", 3)`:

```
STACK (older frames first)
main
walk_stack   depth=0  max_depth=3  marker=0
walk_stack   depth=1  max_depth=3  marker=10
walk_stack   depth=2  max_depth=3  marker=20
walk_stack   depth=3  max_depth=3  marker=30
dump_frame   label="enter" depth=3
             local_int=103   p_local ---> local_int (same frame)
             local_buf = {'D', '\0', 14 uninitialized bytes}
```

- Each recursive call has its **own** `marker`. All four are alive together,
  so they have four different addresses. Call 0 still sees `marker == 0` when
  the deeper calls return.
- `dump_frame` returns before `walk_stack` recurses. Its locals are dead from
  then on. There is never more than one `dump_frame` frame.
- `p_local` and `&local_int` are aliases. Both die together, and the pointer
  never leaves the function, so it cannot dangle.
- `dump_frame("exit", d)` creates **new** objects. They will probably have the
  same addresses as in `dump_frame("enter", d)` because the caller is at the
  same depth, but C does not guarantee it, and nothing is preserved.
- Observed: `&marker` was `...ec14`, `...ebe4`, `...ebb4`, `...eb84` for depths
  0 to 3, one frame every 0x30 bytes toward lower addresses. Each `exit` line
  showed the same addresses as its `enter` line. `&marker` of call 1 falls in
  the area `dump_frame("enter", 0)` had just released: dead stack is reused.
- Unwinding order: call 3 prints `exit` and returns, then 2, 1, 0.
- The label strings are literals with static lifetime: neither stack nor heap.
- The 14 uninitialized bytes are never read, so there is no error.

## 2. `aliasing_example.c`

**Inside `make_numbers(5)`** (lines 12 to 19)

```
STACK                              HEAP
main:         a=NULL b=NULL n=5
make_numbers: n=5 i, arr=H -------> H: 20 bytes {0, 11, 22, 33, 44}
```

**After return, then `b = a`** (lines 30 to 34). `arr`, `i` and the callee's
`n` are dead. H is alive and `main` now owns it.

```
main: a ---+
           +---> H {0, 11, 22, 33, 44}
      b ---+
```

`a` and `b` are two names for **one** object. `b = a` copies the address, not
the array. Either may be used to free H, exactly once.

**After `free(a)`** (line 38)

```
main: a ---+
           +---> H (freed: lifetime over)
      b ---+
```

`free` does not change `a` or `b`. **Both** are dangling, not only `b` as the
program's message suggests.

| Line | Operation | Status |
|---|---|---|
| 36 | read `a[2]`, `b[2]` | valid, both give 22 |
| 40 | print the value of `b` | the pointer value is indeterminate after `free` |
| 42 | read `b[2]` | use-after-free (read) |
| 44 | `b[3] = 1234` | use-after-free (write) |
| 45 | read `b[3]` | use-after-free (read) |

The behavior from line 42 on is undefined. In the normal run, line 42 printed
`121275051` instead of 22: the allocator had already overwritten the freed
block. Under Valgrind it printed 22, because Memcheck holds freed blocks back
from reuse. Neither value means the memory was valid.

## 3. `heap_example.c`

**After both `person_new` calls** (lines 51 and 52)

```
STACK                 HEAP
main: alice --------> A  (16 bytes) { name ---> An ("Alice\0", 6), age=30 }
      bob ----------> B  (16 bytes) { name ---> Bn ("Bob\0",   4), age=41 }
```

`person_new` allocates two blocks and returns ownership of both to `main`.
Its locals `p`, `i`, `len` are dead after return; `A` and `B` are not.
The parameter `name` pointed to a string literal, which is copied.

| Line | Action | Live program blocks afterward |
|---|---|---|
| 66 | `free(bob->name)` | A, An, B |
| 67 | `free(bob)` | A, An |
| 69 | `person_free_partial(alice)` frees only A | **An** |

At line 69, `p` inside the function aliases `alice`. `free(p)` ends the
lifetime of A, which held the only pointer to An. An is still allocated but
can no longer be freed: **leak due to lost ownership**. `alice` and `bob`
are left dangling; neither is used again.

## 4. AI mistake and correction

An earlier AI-written version of these maps (commit `3b7710e`) added `printf`
calls to a program and still expected Valgrind to count only the program's own
allocations. With glibc, the first output to `stdout` normally allocates a
buffer. For `heap_example` Valgrind reported **5** allocations, 4 frees and
4,138 bytes: 42 bytes in 4 program blocks plus a 4,096 byte buffer. Program
blocks and library blocks have to be counted separately.
