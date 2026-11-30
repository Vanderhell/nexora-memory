<!-- SPDX-License-Identifier: Apache-2.0 -->

# Integration — nexora-memory

```cmake
add_subdirectory(path/to/nexora-memory)
target_link_libraries(my_app PRIVATE nexora::memory)
```

The build target is `nexora::memory`. There is no mandatory sibling dependency. Tests, examples, benchmarks, and research are opt-in. Installed package name is `nexora-memory`. Manual integration compiles production source file(s) with the public include directory; header-only use is not promised.
