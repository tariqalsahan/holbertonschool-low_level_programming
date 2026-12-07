# Crash report: `crash_example.c`

> **Status.** Derived from the source. The program has not been run for this
> document, so the crash still has to be confirmed.

## Description

The program is expected to receive `SIGSEGV` at line 32, `nums[0] = 42;`.

## Root cause and causal chain

1. Line 25 sets `n = 0`.
2. Line 30 calls `allocate_numbers(0)`.
3. Line 9 (`n <= 0`) is true, so line 10 returns `NULL`. `malloc` is never
   called.
4. Line 30 stores `NULL` in `nums`. **`main` does not check it.**
5. Line 32 writes 4 bytes to `*(nums + 0)`, which is address `0x0`.
6. No object exists there, and Linux normally leaves that page unmapped. The
   processor faults and the kernel sends `SIGSEGV`.

Lines 34 to 37 never run.

## Why the access is invalid

This is a **null pointer dereference** (a write), which is undefined behavior.
A null pointer points to no object. The segmentation fault is how Linux
normally exposes it; the C standard does not promise a crash.

## Stack and heap

`nums` is a valid stack variable holding `NULL`. The program allocated no heap
block. This is not a use-after-free, an overflow or a leak.

## Expected Valgrind report

`Invalid write of size 4` at line 32, `Address 0x0 is not stack'd, malloc'd or
(recently) free'd`, then termination by signal 11. A `stdout` buffer may be
listed as still reachable because the program never exits normally.

## Critique of AI-proposed causes and fixes

Proposed by an AI tool (Claude) and checked against the source.

| Proposal | Verdict | Reason |
|---|---|---|
| `nums` is `NULL` because `n` is 0 | Correct | Lines 25, 9, 10 |
| `malloc` failed | Incorrect | Line 12 is never reached |
| `malloc(0)` returned a tiny block that overflowed | Incorrect | The guard returns first |
| `free(nums)` causes the crash | Incorrect | Never reached, and `free(NULL)` does nothing |
| Check `nums == NULL` before line 32 | Correct fix | Removes the invalid write |
| Only change `n` to 5 | Incomplete | A failed `malloc` would still be unchecked |
| Make `allocate_numbers` call `malloc(0)` | Wrong fix | `nums[0]` would still be out of bounds or null |

## Suggested fix (not applied)

```c
nums = allocate_numbers(n);
if (nums == NULL)
    return (1);
```

With `n = 0` this exits with an error instead of crashing. If the program is
meant to store a number, `n` must also be at least 1.
