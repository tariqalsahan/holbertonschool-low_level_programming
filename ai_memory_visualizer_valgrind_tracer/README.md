# AI memory visualizer and Valgrind tracer

**Read first:** the course `programs/` directory was not available. The
reports analyze code from `malloc_free/` and small variations of it. Nothing
was compiled or run, so all Valgrind and crash results are predictions.

| Report | Shows |
|---|---|
| [memory_maps.md](analysis/memory_maps.md) | stack vs heap, lifetimes, ownership, aliasing |
| [valgrind_analysis.md](analysis/valgrind_analysis.md) | each expected warning and the misuse behind it |
| [crash_report.md](analysis/crash_report.md) | causal chain of a null pointer dereference |

## How AI was used

The reports were written by an AI tool (Claude). AI mistakes and rejected
explanations are recorded in section 5 of the memory maps, section 6 of the
Valgrind analysis and the critique table of the crash report. These checks
were made by reading the code, not by running it.
