/* Blink red LED (PF1) on the tm4123gxl launchpad
* red led is on port F
* PF1 = Red, PF2 = Blue, PF3 = Green
*
* Register addresses come from the TM4C123GH6PM datasheet
* section "system control" and "GPIO"
*/

#include<stdint.h>

/*system control: run-mode clock gating control for gpio*/
#define SYSCTL_RCGCGPIO (*((volatile uint32_t *)0x400FE608))

/*GPIO Port F registers (using AHB) woulld be 0x4005D000
* here we use the legacy APB aperture at 0x40025000
*/
#define GPIO_PORTF_DATA (*((volatile uint32_t *)(0x40025000 + 0x3FC))) //all bits
#define GPIO_PORTF_DIR (*((volatile uint32_t *)(0x40025000 + 0x400))) //all bits
#define GPIO_PORTF_DEN    (*((volatile uint32_t *)(0x40025000 + 0x51C)))

#define PF1 (1U << 1)

static void delay(volatile uint32_t count)
{
    while (count--) {__asm__("nop");}
}

int main (void)
{
    // enable clock to GPO port F (bit 5 of RCGCGPIO)
    // must wait a few cycles after enabling before accessing the port
    // a few NOPs is enough
    SYSCTL_RCGCGPIO |= (1U << 5);
    // __asm__("nop"); __asm__("nop"); __asm__("nop");
    // Read the register back to stall the CPU until the clock is ready
    volatile uint32_t delay_dummy = SYSCTL_RCGCGPIO;
    (void)delay_dummy;
    //configure pf1 as output
    GPIO_PORTF_DIR |= PF1;

    //enale digital functio on pf1
    GPIO_PORTF_DEN |= PF1;

    // toggle forever

    while(1){
        GPIO_PORTF_DATA ^= PF1;
        delay(800000);
    }
}