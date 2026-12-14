/* Dual mode boot stub: 4 KB at 0x26000 (dual/layout.h ZEN_DUAL_STUB_ADDR) */
MEMORY {
    STUB (rx) : ORIGIN = 0x26000, LENGTH = 0x1000
}

ENTRY(stub_reset)

SECTIONS {
    .text : {
        KEEP(*(.vectors))
        *(.text*)
        *(.rodata*)
    } > STUB

    /DISCARD/ : { *(.data*) *(.bss*) *(.ARM.*) *(.comment) }
}

ASSERT(SIZEOF(.text) <= 0x1000, "boot stub larger than 4 KB")
