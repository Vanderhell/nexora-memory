#include "structural_memory.h"
#include <stddef.h>
#include <stdint.h>

void *memset(void *dst,int value,size_t n){unsigned char*p=dst;while(n--)*p++=(unsigned char)value;return dst;}
void *memcpy(void *dst,const void *src,size_t n){unsigned char*d=dst;const unsigned char*s=src;while(n--)*d++=*s++;return dst;}
int memcmp(const void*a,const void*b,size_t n){const unsigned char*x=a,*y=b;while(n--){if(*x!=*y)return *x<*y?-1:1;x++;y++;}return 0;}

static sm_context context;
_Alignas(8) static unsigned char backing[512];
_Alignas(8) static unsigned char snapshot[256];
static volatile uint32_t *const uart_fifo=(volatile uint32_t*)UINT32_C(0x60000000);
static void uart_putc(char ch){*uart_fifo=(uint32_t)(unsigned char)ch;}
static void report(const char*s){while(*s)uart_putc(*s++);}
__attribute__((noreturn)) static void finish(unsigned pass){report(pass?"SM001_RAM_PASS\r\n":"SM001_RAM_FAIL\r\n");for(;;){} }

__attribute__((section(".text.entry"),noreturn)) void sm_probe_entry(void){
 sm_config cfg={32,2,1,0,0};size_t need=0,alignment=0,written=0;sm_prediction p;sm_statistics st;
 report("A");
 int ok=sm_memory_requirements(&cfg,&need,&alignment)==SM_OK&&need<=sizeof backing&&alignment<=8;
 report("B");
 ok=ok&&sm_init(&context,backing,sizeof backing,&cfg)==SM_OK;
 report("C");
 ok=ok&&sm_predict_current(&context,&p)==SM_NOT_FOUND;
 ok=ok&&sm_learn(&context,1)==SM_OK&&sm_learn(&context,2)==SM_OK&&sm_learn(&context,3)==SM_OK;
 report("D");
 {uint8_t h[]={1,2};ok=ok&&sm_predict(&context,h,2,&p)==SM_OK&&p.next==3&&p.weight==1&&p.outgoing_weight==1;}
 ok=ok&&sm_learn(&context,1)==SM_OK&&sm_learn(&context,2)==SM_OK&&sm_learn(&context,3)==SM_OK;
 report("E");
 {uint8_t h[]={1,2};ok=ok&&sm_predict(&context,h,2,&p)==SM_OK&&p.next==3&&p.weight==2&&p.outgoing_weight==2;}
 ok=ok&&sm_export(&context,snapshot,sizeof snapshot,&written)==SM_OK&&sm_export_size(&context,&need)==SM_OK&&written==need;
 report("F");
 ok=ok&&sm_reset(&context)==SM_OK&&sm_import(&context,snapshot,written)==SM_OK;
 report("G");
 {uint8_t h[]={1,2};ok=ok&&sm_predict(&context,h,2,&p)==SM_OK&&p.next==3&&p.weight==2;}
 ok=ok&&sm_stats(&context,&st)==SM_OK&&st.live_entries==3&&st.processed_symbols==6;
 finish((unsigned)ok);
}
