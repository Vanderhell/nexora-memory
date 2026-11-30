<!-- SPDX-License-Identifier: Apache-2.0 -->

# API reference — nexora-memory

Exact declarations below are reproduced from public headers; headers are canonical. Existing C symbols are retained.

## structural_memory.h

`include/structural_memory.h` is canonical.

```c
#ifndef STRUCTURAL_MEMORY_H
#define STRUCTURAL_MEMORY_H
#include <stddef.h>
#include <stdint.h>

typedef enum { SM_OK=0, SM_INVALID_ARGUMENT, SM_INVALID_CONFIG, SM_INSUFFICIENT_BUFFER, SM_INVALID_STATE, SM_NOT_FOUND, SM_CORRUPT_SNAPSHOT, SM_INCOMPATIBLE_SNAPSHOT, SM_OVERFLOW } sm_status;
typedef struct { size_t max_edges; uint8_t order; uint16_t learn_increment; uint32_t decay_interval; uint16_t decay_amount; } sm_config;
typedef struct { uint8_t next; uint16_t weight; uint64_t outgoing_weight; } sm_prediction;
typedef struct { size_t capacity, live_entries; uint64_t updates, insertions, evictions, decay_sweeps, processed_symbols; } sm_statistics;
typedef struct { void *storage; size_t storage_bytes; sm_config config; uint64_t learn_calls, next_ordinal; uint64_t updates, insertions, evictions, decay_sweeps, processed_symbols; uint8_t history[2], history_count; uint32_t signature; } sm_context;
sm_status sm_memory_requirements(const sm_config *, size_t *, size_t *);
sm_status sm_init(sm_context *, void *, size_t, const sm_config *);
sm_status sm_learn(sm_context *, uint8_t);
sm_status sm_predict(const sm_context *, const uint8_t *, size_t, sm_prediction *);
sm_status sm_predict_current(const sm_context *, sm_prediction *);
sm_status sm_reset(sm_context *);
sm_status sm_export_size(const sm_context *, size_t *);
sm_status sm_export(const sm_context *, void *, size_t, size_t *);
sm_status sm_import(sm_context *, const void *, size_t);
sm_status sm_stats(const sm_context *, sm_statistics *);
#endif

```
