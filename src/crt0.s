    .section .crt0,"ax",%progbits
    .global _start
    .arm
_start:
    b       real_start
    .space  0xBC, 0x00          @ 0x04..0xBF: logo + header, patched by fixheader.py
real_start:
    @ set stack (System mode, top of IWRAM)
    mov     r0, #0x1F
    msr     cpsr, r0
    ldr     sp, =0x03007F00
    @ copy .data from ROM to IWRAM
    ldr     r0, =__data_lma
    ldr     r1, =__data_start
    ldr     r2, =__data_end
1:  cmp     r1, r2
    ldrlo   r3, [r0], #4
    strlo   r3, [r1], #4
    blo     1b
    @ clear .bss
    ldr     r1, =__bss_start
    ldr     r2, =__bss_end
    mov     r3, #0
2:  cmp     r1, r2
    strlo   r3, [r1], #4
    blo     2b
    @ jump to main (Thumb, via bx)
    ldr     r0, =main
    bx      r0
    .pool
