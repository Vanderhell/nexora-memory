<!-- SPDX-License-Identifier: Apache-2.0 -->

# Validation — nexora-memory

## Host builds and tests

- **Windows x64, GCC/UCRT:** production build, regression suite (CTest 1/1), and examples (2/2).
- **Windows GNU target, Clang:** strict C11 build and link for tests and examples; both examples executed successfully.

## Regression scope

The host regression covers learning, next-symbol prediction, capacity handling, deterministic behavior, and native snapshot operations.
