# Memory maps: `_strdup`, `alloc_grid`, `free_grid`

> **Status of this document (read first).** The `programs/` directory and
> provided `Makefile` for this task were not available in my clone, and no C
> compiler was installed on the machine I wrote this on. So the maps below are
> derived by **reading the code** in `malloc_free/` (`1-strdup.c`,
> `3-alloc_grid.c`, `4-free_grid.c`), **not by running it**. Addresses are
> symbolic (`H1`, `H2`...), never real values. Before submitting, compile
> with the real Makefile, run it, run `valgrind --leak-check=full`, and check
> each map against the output. Section 5 must be replaced with the actual AI
> transcript you reviewed.

## Driver used for the maps

```c
int main(void)
{
    char *src = "Hello";          /* L1 */
    char *copy = _strdup(src);    /* L2 */
    int **g = alloc_grid(3, 2);   /* L3 */
    g[1][2] = 7;                  /* L4 */
    free_grid(g, 2);              /* L5 */
    free(copy);                   /* L6 */
    return 0;
}
```

## 1. Memory regions

| Region | What lives there | Lifetime |
|---|---|---|
| Stack | locals and parameters (`src`, `copy`, `g`, `len`, `i`, `dup`, `grid`, `j`) | from function entry to function return; the frame is reused afterward |
| Heap | blocks returned by `malloc` | from `malloc` until `free` (or process exit) |
| Read-only data | the literal `"Hello"` (6 bytes, with `'\0'`) | whole program; must not be written |

`src` points into read-only data. It is neither stack nor heap, so
`free(src)` would be undefined behavior.

## 2. `_strdup(src)` step by step

**L2, inside `_strdup`**

```
STACK                                 HEAP                RODATA
main frame                                                R0: "Hello\0"
  src  = R0  ----------------------------------------->   (6 bytes)
  copy = (uninitialized)
_strdup frame (alive only during call)
  str  = R0  (alias of src)  -------------------------->  R0
  len  = 5   (after the first loop)
  i    = (uninit)
  dup  = H1  ----------------> H1: 6 bytes (malloc(1*(5+1)), uninit)
```

The copy loop uses `i <= len`, so it copies indices 0..5. Index 5 is the
terminating `'\0'`. With `<` it would leave the string unterminated.

**After `return dup;`**

```
STACK                                 HEAP
main frame                            H1: 'H' 'e' 'l' 'l' 'o' '\0'
  src  = R0
  copy = H1  ------------------------> H1
(_strdup frame is gone: str, len, i, dup no longer exist)
```

- `dup` (the stack variable) dies at return. The **value** `H1` survives
  because it was copied into `copy`. The heap block lives on because heap
  lifetime does not depend on the function that allocated it.
- Aliasing: `src` and `copy` do **not** alias. `src` -> R0, `copy` -> H1,
  different bytes. Writing `copy[0] = 'J'` is legal; `src[0] = 'J'` is
  undefined behavior.

## 3. `alloc_grid(3, 2)` step by step (`width = 3`, `height = 2`)

**After `grid = malloc(sizeof(int *) * 2)`** (16 bytes on a 64-bit target)

```
STACK (alloc_grid frame)             HEAP
  width = 3, height = 2               H2: [ ?, ? ]   <- 2 x int*, uninitialized
  grid  = H2 -----------------------> H2
  i, j  = uninit
```

**After the loop finishes (i = 0, 1; each row zeroed)**

```
grid = H2 --> H2: [ H3 , H4 ]
                    |     |
                    v     v
                   H3:[0,0,0]   H4:[0,0,0]      (3 x int = 12 bytes each)
```

Three separate allocations: one for the row-pointer array (H2) and one per
row (H3, H4). Rows are **not** contiguous with each other.

**Return to `main`**: `g = H2`. The `alloc_grid` frame (`width`, `height`,
`grid`, `i`, `j`) is dead. Heap blocks H2, H3, H4 are alive.

**L4, `g[1][2] = 7`**: `g[1]` is `H4`, so `H4[2] = 7`. H4 is now `[0,0,7]`.
H3 is untouched. `g` and `g[0]`/`g[1]` are different levels: `g` points to
the pointer array, not to ints.

### Failure path (malloc returns NULL when allocating row `i`)

```c
while (i-- > 0)
    free(grid[i]);
free(grid);
return (NULL);
```

Suppose row 2 of a 3-row grid fails (`i == 2`, `grid[2] == NULL`).
The loop condition tests `i > 0` then decrements, so the body runs with
`i = 1`, then `i = 0`. Rows 1 and 0 are freed, row 2 is not (it never
existed), then the array `grid` is freed. All three earlier allocations are
released and no leak remains.

## 4. `free_grid(g, 2)` and `free(copy)`

**L5**, parameters `grid = H2` (alias of `g`), `height = 2`:

| step | action | state |
|---|---|---|
| 1 | `free(grid[0])` | H3 freed |
| 2 | `free(grid[1])` | H4 freed |
| 3 | `free(grid)` | H2 freed |

**Order matters.** If `free(grid)` ran first, `grid[i]` would read from freed
memory (use-after-free) and the row pointers H3/H4 would be lost, leaking both.

**After return to `main`**: `g` still holds the numeric value `H2`, but H2 is
freed. `g` is now a **dangling pointer**. `g[0][0]` would be a use-after-free;
the fix is `g = NULL;` right after `free_grid`.

**L6**: `free(copy)` releases H1. `copy` is dangling too.
At `return 0` every heap block (H1, H2, H3, H4) is freed: zero leaks expected.

## 5. Documented AI error: failure-path cleanup

> **Replace this with the actual output of your AI tool.** The text below is
> the *kind* of mistake to look for and the correction, written from my own
> reading of the code. Do not present it as AI output unless your tool really
> said it.

**Plausible incorrect map:** "On failure at row `i`, the `while` loop frees
`grid[i]`, then `grid[i-1]`, ... down to `grid[0]`, then frees `grid`."

**Why it is wrong:** `while (i-- > 0)` compares the *old* `i`, then decrements
before the body. For `i == 2` the first freed row is `grid[1]`, not `grid[2]`.
That is the right behavior: `grid[2]` is the failed `malloc` (NULL) and was
never a live block. An explanation that includes `grid[i]` would imply
`free(NULL)`, which is harmless but means the map has the wrong number of
live heap blocks (it would show 3 row blocks instead of 2).

**Correction:** at the failure point the live blocks are exactly H2 (the
pointer array) plus rows `0..i-1`. The cleanup frees exactly those, so the
heap is empty when `NULL` is returned.

**Second thing to check in any AI answer:** claims that after `_strdup`
returns, `dup` "still points to the string". The variable `dup` no longer
exists. Only its value survives, copied into `copy`.

## 6. Checklist to validate against real runs

- [ ] Compile with the provided Makefile; run normally.
- [ ] Print `(void *)src`, `(void *)copy`, `(void *)g`, `(void *)g[0]`,
      `(void *)g[1]` and confirm `src` is in a different region than `copy`
      and that `g[0]` and `g[1]` are separate, non-adjacent-by-design blocks.
- [ ] Run Valgrind: expect `All heap blocks were freed -- no leaks are possible`
      and 4 allocs / 4 frees for this driver.
- [ ] Remove `g = NULL` handling and add a read of `g[0][0]` after
      `free_grid` to see Valgrind report `Invalid read` for the dangling pointer.
