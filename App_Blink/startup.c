/*
 * Minimal Cortex-M4 startup for App_Blink.
 *
 * Provides the vector table, the reset handler (copies .data, zeros .bss,
 * then calls main) and a catch-all default handler.  Only the core exception
 * vectors are populated; the firmware uses no peripheral interrupts.
 */

#include <stdint.h>

extern uint32_t _sidata;   /* .data load address in flash   */
extern uint32_t _sdata;    /* .data start in RAM            */
extern uint32_t _edata;    /* .data end in RAM              */
extern uint32_t _sbss;     /* .bss  start in RAM            */
extern uint32_t _ebss;     /* .bss  end in RAM              */
extern uint32_t _estack;   /* top of stack                 */

int  main(void);
void Reset_Handler(void);
void Default_Handler(void);

void Reset_Handler(void)
{
    uint32_t *src = &_sidata;
    uint32_t *dst = &_sdata;

    while (dst < &_edata)
        *dst++ = *src++;

    for (dst = &_sbss; dst < &_ebss; )
        *dst++ = 0;

    main();

    for (;;)                /* main() should never return */
        ;
}

void Default_Handler(void)
{
    for (;;)
        ;
}

/* Vector table - placed at the very start of flash (0x08004000) by the
 * linker script.  main() loads its address into VTOR. */
__attribute__((section(".isr_vector"), used))
uint32_t *_isr_vector[] = {
    (uint32_t *)&_estack,          /* 0  Initial stack pointer */
    (uint32_t *)Reset_Handler,     /* 1  Reset                 */
    (uint32_t *)Default_Handler,   /* 2  NMI                   */
    (uint32_t *)Default_Handler,   /* 3  HardFault             */
    (uint32_t *)Default_Handler,   /* 4  MemManage             */
    (uint32_t *)Default_Handler,   /* 5  BusFault              */
    (uint32_t *)Default_Handler,   /* 6  UsageFault            */
    0, 0, 0, 0,                    /* 7-10 reserved            */
    (uint32_t *)Default_Handler,   /* 11 SVCall                */
    (uint32_t *)Default_Handler,   /* 12 Debug Monitor         */
    0,                             /* 13 reserved              */
    (uint32_t *)Default_Handler,   /* 14 PendSV                */
    (uint32_t *)Default_Handler,   /* 15 SysTick               */
};
