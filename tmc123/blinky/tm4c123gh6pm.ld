/*
* Linker script for TMC123GH6PM
* Flash: 256 KB at 0x00000000
* SRAM: 32 KB at 0x20000000
*/

MEMORY
{
    FLASH (rx) : ORIGIN = 0x00000000, LENGTH = 256K
    SRAM (rwx): ORIGIN = 0x20000000, LENGTH = 32K
}

/*Top of stack = end of SRAM. Grows downwards in ARM */
_estack = ORIGIN(SRAM) + LENGTH(SRAM);

SECTIONS
{
    /* Vetor table and code go in Flash, starting as 0x00000000 */
    .isr_vector : 
    {
        KEEP(*(.isr_vector)) /*KEEP prevens linker from optimizing it away */
    } >FLASH

    .text :
    {
        *(.text*) /*All code */
        *(.rodata*) /* read-only data: const variables, string literals */
        _etext = .; /*End of text - marks where .data's source bytes live in Flash */
    } > FLASH

    /* Initialized data: lives in RAM at runtime, but its initial values
        * are stored in Flash and copied at startup by the reset handler.
        * AT> FLASH means "store source here", > SRAM means "live here at runtime". */
    .data : AT(_etext)
    {
        _sdata = .; /* start of .data in RAM */
        *(.data*)
        _edata = . ; /* end of data in RAM  */
    } >SRAM

    /* Zero out uninitialized data at startup */
    .bss :
    {
        _sbss = .;
        *(.bss*)
        *(COMMON)
        _ebss = .;
    }>SRAM
}