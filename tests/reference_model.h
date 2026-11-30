#ifndef REFERENCE_MODEL_H
#define REFERENCE_MODEL_H
#include "structural_memory.h"
typedef struct { uint8_t order,a,b,next; uint16_t weight; uint64_t touch; } ref_edge;
typedef struct { sm_config cfg; ref_edge *edges; uint8_t hist[2],hist_count; uint64_t calls,ordinal,updates,inserts,evictions,sweeps; } ref_model;
sm_status ref_init(ref_model *, const sm_config *);
void ref_destroy(ref_model *);
sm_status ref_learn(ref_model *, uint8_t);
sm_status ref_predict(const ref_model *, const uint8_t *, size_t, sm_prediction *);
#endif
