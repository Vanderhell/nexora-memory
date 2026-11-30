#include "structural_memory.h"
#include <assert.h>
#include <stdlib.h>
#include <stdint.h>
int main(void){sm_config c={32,2,5,7,2};size_t n,a;assert(sm_memory_requirements(&c,&n,&a)==SM_OK);void*m=malloc(n+a);assert(m);uintptr_t u=((uintptr_t)m+a-1)&~(uintptr_t)(a-1);sm_context x;assert(sm_init(&x,(void*)u,n,&c)==SM_OK);for(unsigned i=0;i<10000;i++)assert(sm_learn(&x,(uint8_t)i)==SM_OK);size_t z,w;assert(sm_export_size(&x,&z)==SM_OK);void*b=malloc(z);assert(b&&sm_export(&x,b,z,&w)==SM_OK);assert(sm_import(&x,b,z)==SM_OK);sm_prediction p;(void)sm_predict_current(&x,&p);free(b);free(m);return 0;}
