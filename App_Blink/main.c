/*
 * App_Blink - minimal blink firmware for the WeAct STM32F411CEU6 "Black Pill".
 *
 * Runs as an APPLICATION above the HID bootloader: it is linked at 0x08004000
 * (the bootloader owns the first 16 KB at 0x08000000) and the vector table is
 * relocated there via VTOR.  Blinks the on-board LED on PC13 (active low).
 *
 * Bare-metal / register level - no CMSIS or HAL dependency, so it builds with
 * just arm-none-eabi-gcc.  Clock left at the reset default (HSI, 16 MHz).
 */

#include <stdint.h>

/* ---- Peripheral registers (STM32F411) -------------------------------- */
#define RCC_BASE     0x40023800UL
#define GPIOC_BASE   0x40020800UL
#define SCB_VTOR     (*(volatile uint32_t *)0xE000ED08UL)

#define RCC_AHB1ENR  (*(volatile uint32_t *)(RCC_BASE + 0x30))
#define GPIOC_MODER  (*(volatile uint32_t *)(GPIOC_BASE + 0x00))
#define GPIOC_BSRR   (*(volatile uint32_t *)(GPIOC_BASE + 0x18))

#define RCC_AHB1ENR_GPIOCEN  (1U << 2)
#define LED_PIN              13

/* Set by the linker script to the start of the vector table (0x08004000). */
extern uint32_t _isr_vector[];

static void delay(volatile uint32_t n)
{
    while (n--)
        __asm__ volatile ("nop");
}

int main(void)
{
    /* Point the CPU at our relocated vector table. */
    SCB_VTOR = (uint32_t)_isr_vector;

    /* Enable the GPIOC clock. */
    RCC_AHB1ENR |= RCC_AHB1ENR_GPIOCEN;

    /* PC13 -> general purpose output (MODER13 = 0b01). */
    GPIOC_MODER &= ~(3U << (LED_PIN * 2));
    GPIOC_MODER |=  (1U << (LED_PIN * 2));

    for (;;) {
        GPIOC_BSRR = (1U << (LED_PIN + 16)); /* drive low  -> LED on  */
        delay(800000);
        GPIOC_BSRR = (1U << LED_PIN);        /* drive high -> LED off */
        delay(800000);
    }
}
