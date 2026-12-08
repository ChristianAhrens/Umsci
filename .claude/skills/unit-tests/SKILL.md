---
name: unit-tests
description: Writing, running or fixing unit tests.
---

# Unit tests

- Suite: `Tests/` (UmsciTests), based on `juce::UnitTest`. The `.jucer` only exports a Linux Makefile (CI: `.github/workflows/ci-umsci-tests.yml`).
- A new test file or tested source must be listed in `Tests/UmsciTests.jucer`.
- Coverage is basic (configuration, dbpr project utils). Extend it with changes where logic can be tested without GUI or device.

- A test that fails because the product is wrong stays correct: do not bend it to pass. Name the bug, and fix it in a separate commit with a regression test when asked.
- Split test files by the unit under test, not by the order they were written.
- Same copyright header as other sources.
