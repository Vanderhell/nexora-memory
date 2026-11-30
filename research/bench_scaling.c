#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif
#ifdef _WIN32
#define _CRT_SECURE_NO_WARNINGS
#endif
#include "structural_memory.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#ifdef _WIN32
#include <windows.h>
#include <intrin.h>
static uint64_t now_tick(void){unsigned aux;return __rdtscp(&aux);}
static uint64_t wall_ns(void){static LARGE_INTEGER f;LARGE_INTEGER x;if(!f.QuadPart)QueryPerformanceFrequency(&f);QueryPerformanceCounter(&x);return(uint64_t)((long double)x.QuadPart*1e9L/(long double)f.QuadPart);}
static void pause_calibration(void){Sleep(100);}
#else
#include <time.h>
#include <x86intrin.h>
static uint64_t now_tick(void){unsigned aux;return __rdtscp(&aux);}
static uint64_t wall_ns(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return(uint64_t)t.tv_sec*UINT64_C(1000000000)+(uint64_t)t.tv_nsec;}
static void pause_calibration(void){struct timespec t={0,100000000};nanosleep(&t,NULL);}
#endif
static double ns_per_tick=1.0;
static unsigned current_order=2;
static void calibrate_timer(void){uint64_t w0=wall_ns(),t0=now_tick();pause_calibration();uint64_t t1=now_tick(),w1=wall_ns();if(t1>t0&&w1>w0)ns_per_tick=(double)(w1-w0)/(double)(t1-t0);}
#define SAMPLES 2000u
typedef struct{sm_context c;void*raw;void*mem;size_t n;sm_config cfg;uint32_t r;uint64_t pos;volatile uint64_t sink;} M;
static uint32_t rnd(M*m){m->r^=m->r<<13;m->r^=m->r>>17;m->r^=m->r<<5;return m->r;}
static int create(M*m,sm_config c,uint32_t seed){size_t a;if(sm_memory_requirements(&c,&m->n,&a)!=SM_OK)return 0;m->raw=malloc(m->n+a);if(!m->raw)return 0;m->mem=(void*)(((uintptr_t)m->raw+a-1)&~(uintptr_t)(a-1));m->cfg=c;m->r=seed?seed:1;m->pos=0;m->sink=0;return sm_init(&m->c,m->mem,m->n,&c)==SM_OK;}
static void train_random(M*m,size_t n){for(size_t i=0;i<n;i++)if(sm_learn(&m->c,(uint8_t)rnd(m))!=SM_OK)abort();}
static void op_init(M*m){if(sm_init(&m->c,m->mem,m->n,&m->cfg)!=SM_OK)abort();}
static void op_update(M*m){static const uint8_t q[]={0,1,2,0,1,2};if(sm_learn(&m->c,q[m->pos++%6])!=SM_OK)abort();}
static void op_insert(M*m){uint8_t x=(uint8_t)rnd(m);if(sm_learn(&m->c,x)!=SM_OK)abort();}
static void op_predict(M*m){const uint8_t h[]={0,1};sm_prediction p;if(sm_predict(&m->c,h,2,&p)==SM_OK)m->sink+=p.next;}
static int cmp(const void*a,const void*b){double x=*(const double*)a,y=*(const double*)b;return x<y?-1:(x>y?1:0);}
static void record(FILE*f,size_t cap,const char*op,uint32_t i,double ticks){fprintf(f,"%u,%zu,%s,%u,%.0f,%.3f\n",current_order,cap,op,i,ticks,ticks*ns_per_tick);}
static void measure(FILE*f,size_t cap,const char*name,void(*op)(M*),M*m,unsigned n){double*v=malloc((size_t)n*sizeof *v);if(!v)abort();for(unsigned i=0;i<n;i++){uint64_t a=now_tick();op(m);uint64_t b=now_tick();v[i]=(double)(b-a)*ns_per_tick;record(f,cap,name,i,(double)(b-a));}qsort(v,n,sizeof *v,cmp);printf("capacity=%zu operation=%s samples=%u p50_ns=%.2f p95_ns=%.2f p99_ns=%.2f max_observed_ns=%.2f p50_tsc_ticks=%.0f p95_tsc_ticks=%.0f p99_tsc_ticks=%.0f max_observed_tsc_ticks=%.0f\n",cap,name,n,v[n/2],v[n*95/100],v[n*99/100],v[n-1],v[n/2]/ns_per_tick,v[n*95/100]/ns_per_tick,v[n*99/100]/ns_per_tick,v[n-1]/ns_per_tick);free(v);}
static void measure_new_insert(FILE*f,size_t cap,M*m,unsigned target){double*v=malloc((size_t)target*sizeof *v);if(!v)abort();unsigned done=0,attempts=0,limit=target*100u+1000u;while(done<target&&attempts++<limit){uint64_t before=m->c.insertions,a=now_tick();op_insert(m);uint64_t ticks=now_tick()-a;if(m->c.insertions!=before){v[done]=(double)ticks*ns_per_tick;record(f,cap,"new_insert",done,(double)ticks);done++;}}if(done!=target)abort();qsort(v,target,sizeof *v,cmp);printf("capacity=%zu operation=new_insert samples=%u p50_ns=%.2f p95_ns=%.2f p99_ns=%.2f max_observed_ns=%.2f p50_tsc_ticks=%.0f p95_tsc_ticks=%.0f p99_tsc_ticks=%.0f max_observed_tsc_ticks=%.0f\n",cap,target,v[target/2],v[target*95/100],v[target*99/100],v[target-1],v[target/2]/ns_per_tick,v[target*95/100]/ns_per_tick,v[target*99/100]/ns_per_tick,v[target-1]/ns_per_tick);free(v);}
int main(int argc,char**argv){calibrate_timer();const char*path=argc>1?argv[1]:"capacity_scaling_raw.csv";FILE*f=fopen(path,"w");if(!f)return 2;fputs("context_order,capacity,operation,sample,latency_tsc_ticks,latency_ns\n",f);const unsigned orders[]={1,2};const size_t caps[]={32,128,512,2048};for(size_t oi=0;oi<2;oi++){current_order=orders[oi];for(size_t ci=0;ci<4;ci++){size_t cap=caps[ci];M init={0},update={0},insert={0},predict={0},evict={0},decay={0};if(!create(&init,(sm_config){cap,current_order,1,0,0},1)||!create(&update,(sm_config){cap,current_order,1,0,0},2)||!create(&insert,(sm_config){cap,current_order,1,0,0},3)||!create(&predict,(sm_config){cap,current_order,1,0,0},4)||!create(&evict,(sm_config){cap,current_order,1,0,0},5)||!create(&decay,(sm_config){cap,current_order,UINT16_MAX,0,0},6))return 3;
 for(unsigned i=0;i<12;i++)op_update(&update);for(unsigned i=0;i<16;i++)op_update(&predict);train_random(&insert,cap/2);train_random(&evict,cap*12);train_random(&decay,cap*12);for(unsigned i=0;i<12;i++)op_update(&decay);decay.c.config.decay_interval=1;decay.c.config.decay_amount=1;
 measure(f,cap,"initialization",op_init,&init,500);measure(f,cap,"existing_update",op_update,&update,SAMPLES);sm_statistics ins0,ins1;if(sm_stats(&insert.c,&ins0)!=SM_OK)return 4;measure_new_insert(f,cap,&insert,(unsigned)(cap-ins0.live_entries));if(sm_stats(&insert.c,&ins1)!=SM_OK||ins1.live_entries!=cap||ins1.evictions!=0)return 4;measure(f,cap,"prediction",op_predict,&predict,SAMPLES);measure(f,cap,"full_eviction",op_insert,&evict,SAMPLES);measure(f,cap,"full_decay",op_insert,&decay,SAMPLES);
 sm_statistics a,b;if(sm_stats(&evict.c,&a)!=SM_OK||sm_stats(&decay.c,&b)!=SM_OK||a.live_entries!=cap||a.evictions==0||b.live_entries!=cap||b.decay_sweeps==0)return 4;
 printf("memory order=%u capacity=%zu bytes=%zu context=%zu full_utilization=%zu/%zu decay_full=%zu/%zu\n",current_order,cap,init.n,sizeof(sm_context),a.live_entries,a.capacity,b.live_entries,b.capacity);
 free(init.raw);free(update.raw);free(insert.raw);free(predict.raw);free(evict.raw);free(decay.raw);
 }}fclose(f);return 0;}
