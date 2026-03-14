#include <stdint.h>

// 1. CLOCK CONTROL MODULE CCM
// GPIO4 use Clock Gate 6(CG6) at bit 12-13 of register CCGR3
// Base: 0x020C4000 + Offset: 0x74 = 0x020C4074
#define CCM_CCGR3       (*((volatile uint32_t *)0x020C4074))

// 2.IOMUX CONTROLLER
// Pad NAND_DATA02
// Base: 0x020E0000 + Offset: 0x158 = 0x020E0158
#define IOMUX_MUX_NAND_DATA02 (*((volatile uint32_t *)0x020E0158))

// Pad control register for NAND_DATA02
#define IOMUX_PAD_NAND_DATA02 (*((volatile uint32_t *)0x020E0000 + 0x35C))


// 3. GPIO CONTROLLER
// Base: 0x020A8000
#define GPIO4_DR        (*((volatile uint32_t *)0x020A8000))
#define GPIO4_GDIR      (*((volatile uint32_t *)0x020A8004))

// Delay
void delay(volatile unsigned int count) {
    while (count--) {
        __asm__("nop");
    }
}

int main(void) {
    /* 1. Bật Clock: Ghi 0x3000 vào 0x020C4074 */
    /* Dùng biến tạm để đảm bảo ghi 1 lần dứt khoát */
    volatile uint32_t val;

    // 1. Enable clock for GPIO4
    // Set bit 12-13 to 1 (0x03)
    CCM_CCGR3 |= (3<<12);

    // 2. Set MUX for NAND_DATA02 to GPIO4_IO06 ALT5 (0x05)
    // Bit SION (Software Input On)
    IOMUX_MUX_NAND_DATA02 = 0x05;

    // IOMUX_PAD_NAND_DATA02 = 0x10B0;

    // 3. Set GPIO4_IO06 as output
    GPIO4_GDIR |= (1 << 6);

    // Enable led
    GPIO4_DR |= (1 << 6);

    while (1) {
        // Set GPIO4_IO06 high
        GPIO4_DR |= (1<<6);
        delay(5000000);

        // Set GPIO4_IO06 low
        GPIO4_DR &= ~(1<<6);
        delay(5000000);
    }

    return 0;
}

