#include "structural_memory.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#ifdef _WIN32
#include <windows.h>
static uint64_t now_ns(void){static LARGE_INTEGER f;LARGE_INTEGER x;if(!f.QuadPart)QueryPerformanceFrequency(&f);QueryPerformanceCounter(&x);return(uint64_t)((long double)x.QuadPart*1000000000.0L/(long double)f.QuadPart);}
#else
#include <time.h>
static uint64_t now_ns(void){struct timespec t;timespec_get(&t,TIME_UTC);return(uint64_t)t.tv_sec*UINT64_C(1000000000)+(uint64_t)t.tv_nsec;}
#endif
#define CAP 2048u
#define NSAMPLES 4000u
#define BATCH 8u
typedef struct {sm_context ctx;void*raw;void*storage;size_t bytes;sm_config cfg;uint32_t rng;uint64_t stream;volatile uint64_t sink;uint8_t history[2];} state;
typedef void(*operation)(state*);
static uint32_t random32(state*s){s->rng^=s->rng<<13;s->rng^=s->rng>>17;s->rng^=s->rng<<5;return s->rng;}
static int init_state(state*s,sm_config c){size_t a;if(sm_memory_requirements(&c,&s->bytes,&a)!=SM_OK)return 0;s->raw=malloc(s->bytes+a);if(!s->raw)return 0;uintptr_t p=(uintptr_t)s->raw;s->storage=(void*)((p+a-1)&~(uintptr_t)(a-1));s->cfg=c;s->rng=0x8f7011ee;s->stream=0;s->sink=0;return sm_init(&s->ctx,s->storage,s->bytes,&c)==SM_OK;}
static void op_init(state*s){if(sm_init(&s->ctx,s->storage,s->bytes,&s->cfg)!=SM_OK)abort();}
static void op_learn_update(state*s){static const uint8_t q[]={0,1,2,3,4,5,6,7};if(sm_learn(&s->ctx,q[s->stream++&7])!=SM_OK)abort();}
static void op_predict(state*s){sm_prediction p;if(sm_predict(&s->ctx,s->history,2,&p)==SM_OK)s->sink+=p.next;}
static void op_learn_evict(state*s){if(sm_learn(&s->ctx,(uint8_t)random32(s))!=SM_OK)abort();}
static void op_learn_decay(state*s){if(sm_learn(&s->ctx,(uint8_t)random32(s))!=SM_OK)abort();}
static int cmpdouble(const void*a,const void*b){double x=*(const double*)a,y=*(const double*)b;return x<y?-1:(x>y?1:0);}
static void measure(const char*name,operation op,state*s){double*times=malloc(NSAMPLES*sizeof *times);if(!times)abort();for(unsigned i=0;i<NSAMPLES;i++){uint64_t a=now_ns();for(unsigned j=0;j<BATCH;j++)op(s);uint64_t b=now_ns();times[i]=(double)(b-a)/(double)BATCH;}qsort(times,NSAMPLES,sizeof *times,cmpdouble);printf("latency operation=%s unit=ns_per_call samples=%u batch=%u p50=%.2f p95=%.2f p99=%.2f max=%.2f\n",name,NSAMPLES,BATCH,times[NSAMPLES/2],times[(NSAMPLES*95)/100],times[(NSAMPLES*99)/100],times[NSAMPLES-1]);free(times);}
static void measure_single(const char*name,operation op,state*s,unsigned n){double*times=malloc((size_t)n*sizeof *times);if(!times)abort();for(unsigned i=0;i<n;i++){uint64_t a=now_ns();op(s);uint64_t b=now_ns();times[i]=(double)(b-a);}qsort(times,n,sizeof *times,cmpdouble);printf("latency operation=%s unit=ns_per_call samples=%u batch=1 p50=%.2f p95=%.2f p99=%.2f max=%.2f\n",name,n,times[n/2],times[(n*95)/100],times[(n*99)/100],times[n-1]);free(times);}
static void warm_random(state*s,size_t n){for(size_t i=0;i<n;i++)if(sm_learn(&s->ctx,(uint8_t)random32(s))!=SM_OK)abort();}
int main(void){state init={0},learn={0},predict={0},insert={0},evict={0},decay={0};sm_config normal={CAP,2,1,0,0};if(!init_state(&init,normal)||!init_state(&learn,normal)||!init_state(&predict,normal)||!init_state(&evict,normal)||!init_state(&insert,(sm_config){4096,2,1,0,0}))return 2;sm_config dc={CAP,2,UINT16_MAX,1,1};if(!init_state(&decay,dc))return 2;for(unsigned i=0;i<64;i++)op_learn_update(&learn);for(unsigned i=0;i<64;i++){if(sm_learn(&predict.ctx,(uint8_t)(i&7))!=SM_OK)abort();}predict.history[0]=6;predict.history[1]=7;for(unsigned i=0;i<20000;i++)op_learn_evict(&evict);warm_random(&decay,12000);sm_statistics es,ds;if(sm_stats(&evict.ctx,&es)!=SM_OK||sm_stats(&decay.ctx,&ds)!=SM_OK||es.live_entries!=CAP||ds.live_entries!=CAP)return 3;printf("profile compiler=%s optimization=O2 capacity=%u core_storage_bytes=%zu context_bytes=%zu insertion_profile_capacity=4096 full_profiles=%u sink=%llu\n",
#if defined(__clang__)
"clang-" __clang_version__,
#elif defined(__GNUC__)
"gcc-" __VERSION__,
#else
"unknown",
#endif
CAP,init.bytes,sizeof(sm_context),CAP,(unsigned long long)(learn.sink+predict.sink+evict.sink+decay.sink));uint64_t ta=now_ns();for(unsigned i=0;i<NSAMPLES;i++)(void)now_ns();uint64_t tb=now_ns();printf("timer_overhead_ns=%.2f sample=%u\n",(double)(tb-ta)/NSAMPLES,NSAMPLES);measure("init",op_init,&init);measure("learn_existing_update",op_learn_update,&learn);measure_single("learn_new_insert",op_learn_evict,&insert,2000);if(sm_stats(&insert.ctx,&ds)!=SM_OK||ds.evictions!=0)return 4;printf("insertion_profile_live=%zu insertion_profile_evictions=%llu\n",ds.live_entries,(unsigned long long)ds.evictions);measure("predict",op_predict,&predict);measure("learn_full_capacity_eviction",op_learn_evict,&evict);measure("learn_decay_full_sweep",op_learn_decay,&decay);free(init.raw);free(learn.raw);free(predict.raw);free(insert.raw);free(evict.raw);free(decay.raw);return 0;}
