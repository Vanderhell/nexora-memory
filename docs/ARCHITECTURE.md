<!-- SPDX-License-Identifier: Apache-2.0 -->

# Architecture — nexora-memory

Production target includes only core sources declared in CMake and public headers in `include/`. Tests, benchmarks, and experiments are separate optional targets. Context is caller-owned; private structures remain implementation details unless explicitly public.

Learns short contexts from symbol streams, predicts next symbols, and applies deterministic retention with configured eviction and decay.

See [API reference](API_REFERENCE.md), [contract](CONTRACT.md), and source for state representation and complexity drivers.
