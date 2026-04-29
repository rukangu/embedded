/* startup code for TM4C123GH6PM
* Andrew Rukangu
*- defines vector table
*- implements the reset handler that sets up the C runtime
*/

#include <stdint.h>

/*symbols defined in linker script*/
extern uint32_t _estack;
extern uint32_t _etext;
extern uint32_t _sdata;
extern uint32_t _edata;
extern uint32_t _sbss;
extern uint32_t _ebss;

int main(void);
void Reset_Handler(void);
void Default_Handler(void);

/* All exception/interrupt handlers default to Default_Handler unless
* overridden elsewhere. "weak" attribute allows main.c or a peripheral driver to define a real handler with the same name and have it take precedence */

void NMI_Handler(void)          __attribute__((weak, alias ("Default_Handler")));
void HardFault_Handler(void)    __attribute__((weak, alias("Default_Handler")));
void MemManage_Handler(void)    __attribute__((weak, alias("Default_Handler")));
void BusFault_Handler(void)     __attribute__((weak, alias("Default_Handler")));
void UsageFault_Handler(void)   __attribute__((weak, alias("Default_Handler")));
void SVC_Handler(void)          __attribute__((weak, alias("Default_Handler")));
void DebugMon_Handler(void)     __attribute__((weak, alias("Default_Handler")));
void PendSV_Handler(void)       __attribute__((weak, alias("Default_Handler")));
void Systick_Handler(void)      __attribute__((weak, alias("Default_Handler")));

/*Vector table
* goes in section .isr_vector so the linker script can place it at 0x00000000
* cpu reads entries [0] and [1] on reset:
* [0] = intial stack pointer
* [1] = address of the reset handler  (must have LSB set => Thumb mode, hence (uint32_t)Reset_Handler)
*/

__attribute__((section(".isr_vector")))
const uint32_t vector_table[]={
    (uint32_t)&_estack,             //0: intial stack pointer
    (uint32_t)Reset_Handler,        //1: Reset
    (uint32_t)NMI_Handler,          //2: NMI
    (uint32_t)HardFault_Handler,    //3:Hard fault
    (uint32_t)MemManage_Handler,    //4: Memory management fault
    (uint32_t)BusFault_Handler,     //5: Bus fault
    (uint32_t)UsageFault_Handler,   //6: Usage fault
    0,0,0,0,                        //7-10: Reserved
    (uint32_t)SVC_Handler,          //11: SVCall
    (uint32_t)DebugMon_Handler,     //12: Debug monitor
    0,                              //13: Reserved
    (uint32_t)PendSV_Handler,       //14: PendSV
    (uint32_t)Systick_Handler       //15: Systick
    /* omitting peripheral interrupts (16+) for now
    * will add as we enable them. chip won't fault on entry as long as the entry isn't enabled
    */
};

/*Reset handler
* runs immediately after power on
* must set the C runtime before calling main(): copy initialized data from flash to RAM,
* zero out .bss
*/

void Reset_Handler(void)
{
    // copy .data from flash to RAM
    uint32_t *src = &_etext;
    uint32_t *dst = &_sdata;
    while (dst < &_edata){
        *dst++ = *src++;
    }

    // zero out .bss
    dst = &_sbss;
    while(dst < &_ebss){
        *dst++=0;
    }

    // now we can call main() - all globals initialized, and C world exists
    main();

    // if main ever returns, spin forever. returing from main in a bearemetal system is 
    // undefined behavior. better to halt visibly
    while(1){}

}

/* catch all for unimplemented handlers. if rhis hits, it means an interrupt fired that you didn't handle.
set breakpoint here when debuggin mysterious resets
*/
void Default_Handler(void){
    while(1){}
}

