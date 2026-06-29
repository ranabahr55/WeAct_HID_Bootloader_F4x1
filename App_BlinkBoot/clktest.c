#include <stdint.h>
#define RCC_CR      (*(volatile uint32_t*)0x40023800UL)
#define RCC_PLLCFGR (*(volatile uint32_t*)0x40023804UL)
#define RCC_CFGR    (*(volatile uint32_t*)0x40023808UL)
#define RCC_AHB1ENR (*(volatile uint32_t*)0x40023830UL)
#define FLASH_ACR   (*(volatile uint32_t*)0x40023C00UL)
static const uintptr_t ports[]={0x40020000UL,0x40020400UL,0x40020800UL,0x40020C00UL,
    0x40021000UL,0x40021400UL,0x40021800UL,0x40021C00UL,0x40022000UL};
#define NP (sizeof(ports)/sizeof(ports[0]))
static void delay(volatile uint32_t n){ while(n--) __asm__ volatile("nop"); }
int main(void){
    FLASH_ACR = (1u<<8)|(1u<<9)|(1u<<10)|5u;     /* prefetch+caches, 5 wait states */
    RCC_CR |= (1u<<16);                          /* HSE ON */
    while(!(RCC_CR & (1u<<17)));                  /* wait HSERDY  (hangs if crystal dead) */
    RCC_PLLCFGR = 8u | (336u<<6) | (1u<<16) | (1u<<22) | (7u<<24); /* M8 N336 P4 srcHSE Q7 */
    RCC_CR |= (1u<<24);                           /* PLL ON */
    while(!(RCC_CR & (1u<<25)));                   /* wait PLLRDY */
    RCC_CFGR = (4u<<10) | 2u;                      /* APB1 /2, SYSCLK = PLL */
    while(((RCC_CFGR>>2)&3u)!=2u);                 /* wait switch */
    RCC_AHB1ENR |= 0x1FFu;
    for(unsigned p=0;p<NP;p++) *(volatile uint32_t*)(ports[p]+0x00)=0x55555555u;
    for(;;){
        for(unsigned p=0;p<NP;p++) *(volatile uint32_t*)(ports[p]+0x14) ^= 0xFFFFu;
        delay(3000000);
    }
}
