# Spool Estimate Check

Find out whether the spools already on a workshop shelf can cover a queue of ordinary 3D prints without a mid-job spool change. Unlike adding up remaining grams, this distinguishes stock split across spools from a single usable roll, and distinguishes a conservative fit from a plan that only works under favorable tare assumptions.

```sh
c++ -std=c++17 -O2 -Wall -Wextra -Wpedantic spool.cpp -o spool-estimate-check
./spool-estimate-check examples/school.plan
python3 test_cli.py ./spool-estimate-check
```

In the example, the label holders need 100 g, but the lower bound on the bigger black spool is only 98 g. The report includes an optimistic assignment and says to weigh again before committing.

## Input

Save a whitespace-separated plan. Empty lines and full-line comments starting with `#` are allowed. IDs, materials and colors are case-sensitive and use ASCII letters, digits, underscores or hyphens (up to 48 characters).

| Record | Fields |
| --- | --- |
| `spool` | ID, material, color, gross low/high, empty spool tare low/high |
| `job` | ID, material, color, slicer grams, purge grams, reserve grams |

Use integer grams. Round low weight bounds down, high bounds up, and consumption estimates up, and include scale uncertainty. Each capacity is `max(0, gross_low - tare_high)` through `gross_high - tare_low`. Slicer + purge + reserve is charged once to a matching spool. Do not add purge twice if it is already included in your slicer estimate. Limits: 32 spools, 40 jobs, and 250,000 search nodes per capacity bound.

## Output

- `FITS_CONSERVATIVELY` (exit 0): the assignment works even at the lower capacity bounds; `left` reflects the lower bounds.
- `WEIGH_TO_CONFIRM` (exit 1): the shown assignment only works at the optimistic bounds; `left` is optimistic.
- `NO_FIT_EVEN_OPTIMISTIC` (exit 1): no whole-job assignment fits even at the upper bounds.
- `SEARCH_INCOMPLETE` (exit 1): the bounded search could not settle the answer. An assignment is printed only if an optimistic one was found.
- Invalid input/I/O produces exit 2 and no plan.

The solver considers the queue as a whole rather than greedily allocating each job. It is deterministic and does not optimize leftover distribution or change print order. This checks only mass accounting under supplied estimates; print failures, changed settings, spool compatibility, and material condition are outside scope.

MIT licensed.
