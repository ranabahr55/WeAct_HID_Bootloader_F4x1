#include <stdint.h>
#define RCC_AHB1ENR (*(volatile uint32_t *)0x40023830UL)
#define GPIOA_BASE 0x40020000UL
/* Ports B..I (GPIOA handled separately so we can spare the SWD/USB pins). */
static const uintptr_t ports[] = {
    0x40020400UL,0x40020800UL,0x40020C00UL,0x40021000UL,  /* B-E */
    0x40021400UL,0x40021800UL,0x40021C00UL,0x40022000UL,  /* F-I */
};
#define NP (sizeof(ports)/sizeof(ports[0]))
static void delay(volatile uint32_t n){ while(n--) __asm__ volatile("nop"); }
int main(void){
    RCC_AHB1ENR |= 0x1FFU;                       /* clocks GPIOA..I */
    /* GPIOA: outputs on every pin EXCEPT 11,12 (USB) and 13,14 (SWD). */
    uint32_t keep = (3u<<22)|(3u<<24)|(3u<<26)|(3u<<28);
    volatile uint32_t *am = (volatile uint32_t *)(GPIOA_BASE+0x00);
    *am = ((*am) & keep) | (0x55555555u & ~keep);
    for(unsigned p=0;p<NP;p++)
        *(volatile uint32_t *)(ports[p]+0x00) = 0x55555555u;
    uint32_t atog = 0xFFFFu & ~((1u<<11)|(1u<<12)|(1u<<13)|(1u<<14));
    for(;;){
        *(volatile uint32_t *)(GPIOA_BASE+0x14) ^= atog;          /* GPIOA, spare SWD/USB */
        for(unsigned p=0;p<NP;p++)
            *(volatile uint32_t *)(ports[p]+0x14) ^= 0xFFFFu;     /* B-I toggle all */
        delay(1500000);
    }
}
