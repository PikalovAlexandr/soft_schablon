#include "board_util.h"

#include "gd32vf103.h"

void board_delay_ms(uint32_t ms)
{
    uint32_t cycles = ms * (SystemCoreClock / 4000U);
    while (cycles--) {
        __asm volatile("nop");
    }
}

void board_delay_us(uint32_t us)
{
    uint32_t cycles = us * (SystemCoreClock / 4000000U);
    while (cycles--) {
        __asm volatile("nop");
    }
}
