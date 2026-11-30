#include "structural_memory.h"
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

int main(void) {
    sm_context context;
    union { max_align_t align; unsigned char bytes[4096]; } arena;
    const sm_config config = {32u, 2u, 1u, 0u, 0u};
    const uint8_t stream[] = {1u,2u,3u,1u,2u,3u};
    sm_prediction prediction;
    size_t need, alignment;
    if (sm_memory_requirements(&config, &need, &alignment) != SM_OK ||
        need > sizeof arena.bytes || (uintptr_t)arena.bytes % alignment != 0u) return 1;
    if (sm_init(&context, arena.bytes, sizeof arena.bytes, &config) != SM_OK) return 2;
    for (size_t i = 0; i < sizeof stream; ++i)
        if (sm_learn(&context, stream[i]) != SM_OK) return 3;
    if (sm_predict_current(&context, &prediction) != SM_OK) return 4;
    printf("next-symbol=%u weight=%u\n", (unsigned)prediction.next,
           (unsigned)prediction.weight);
    return 0;
}
