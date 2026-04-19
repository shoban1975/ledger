# ledger

A small C utility that reads a CSV of ledger entries and computes totals in integer cents using half-up rounding. Used by a couple of internal scripts and an older text-reporting tool.

## Build and test

```
make
make test
```

That builds `ledger_run` (a tiny CLI) and `test_ledger` (the test binary), then runs the tests. Requires `gcc` and `make`. No external libraries.
