# Valgrind analysis: `_strdup`, `alloc_grid`, `free_grid`

> **Status: predicted, not captured.** The `programs/` directory was not
> available and Valgrind was not installed on the machine used. Nothing below
> is real Valgrind output. Each entry is what Valgrind Memcheck is expected to
> report, derived from the code in `malloc_free/`, and still has to be
> verified by a run.

Intended command (build with `-g`):

```
valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes ./driver
```

Object names (H1 to H4) are those of `memory_maps.md`: H1 is the string copy
(6 bytes), H2 the row-pointer array (16 bytes), H3 and H4 the rows (12 bytes
each), on a 64-bit target.

## Baseline driver

The driver in `memory_maps.md` frees every block it allocates and only
accesses live, initialized memory. Expected: no errors, 4 allocs, 4 frees.

Each case below is a deliberate one-line change to that driver or code.

## 1. Remove `free(copy)`

- **Expected report:** `definitely lost`, 6 bytes in 1 block.
- **Object:** H1.
- **Misuse:** leak due to lost ownership. `_strdup` hands ownership of H1 to
  the caller. `main` returns without releasing it, and its only pointer,
  `copy`, dies with the frame.

## 2. Remove `free_grid(g, 2)` and set `g = NULL`

- **Expected report:** `definitely lost`, 16 bytes in 1 block, and
  `indirectly lost`, 24 bytes in 2 blocks.
- **Objects:** H2 (definitely), H3 and H4 (indirectly).
- **Misuse:** `g` was the only pointer to H2, and H2 holds the only pointers
  to the rows. Losing H2 makes the rows unreachable too.

Without `g = NULL`, a stale copy of the address may survive on the dead stack
or in a register, so the classification should be checked in the real run.

## 3. Read `g[0][0]` after `free_grid(g, 2)`

- **Expected report:** `Invalid read of size 8`, then `Invalid read of size 4`.
- **Objects:** H2, then H3.
- **Misuse:** use-after-free, twice. `g[0]` first reads a pointer out of the
  freed array H2. `[0]` then reads an `int` from the freed row H3. The
  lifetime of both ended inside `free_grid`.

## 4. Write `g[0][3] = 1` before `free_grid`

- **Expected report:** `Invalid write of size 4`, 0 bytes after a block of
  size 12.
- **Object:** H3.
- **Misuse:** heap buffer overflow. Valid indices are 0 to 2. H3 is alive, so
  this is a bounds violation, not a lifetime violation.

## 5. Copy with `i < len` in `_strdup`, then call `strlen(copy)`

- **Expected report:** `Conditional jump or move depends on uninitialised
  value(s)`. If no zero byte is met inside H1, an invalid read past it may
  follow.
- **Object:** H1, byte 5.
- **Misuse:** use of uninitialized memory. `malloc` does not clear the block
  and the terminator is never written, so `strlen` branches on a garbage byte.

## 6. AI explanation that was partly incorrect

**AI claim** (first version of `memory_maps.md`, commit `3b7710e`): print the
pointers with `printf`, and Valgrind should report 4 allocs / 4 frees.

**Why it is incorrect:** 4 is the number of allocations made by this code.
With glibc, the first write to `stdout` normally allocates a stdio buffer, so
a build with `printf` is expected to show 5 allocs / 5 frees. The extra block
belongs to the C library and is not a defect in the program.

**Verification still needed:** compare the heap summary with and without the
`printf` calls.
