.syntax unified
.cpu cortex-m0
.thumb

.section .isr_vector,"a",%progbits
.balign 4
vector_table:
    .word __stack_top
    .word Reset_Handler
    .word Default_Handler                 /* NMI */
    .word Default_Handler                 /* HardFault */
    .rept 7
    .word 0
    .endr
    .word Default_Handler                 /* SVC */
    .word 0, 0
    .word Default_Handler                 /* PendSV */
    .word Default_Handler                 /* SysTick */

    .rept 8                               /* IRQ 0–7 */
    .word Default_Handler
    .endr
    .word TIM0_0_IRQHandler               /* IRQ 8 */
    .word Default_Handler, Default_Handler
    .word EXTI0_IRQHandler                /* IRQ 11 */
    .rept 4                               /* IRQ 12–15 */
    .word Default_Handler
    .endr
    .word EXTI1_IRQHandler                /* IRQ 16 */
    .rept 4                               /* IRQ 17–20 */
    .word Default_Handler
    .endr
    .word 0                               /* Reserved IRQ 21 */
    .rept 4                               /* IRQ 22–25 */
    .word Default_Handler
    .endr

.section .text.Reset_Handler,"ax",%progbits
.global Reset_Handler
.type Reset_Handler, %function
.thumb_func
Reset_Handler:
    cpsid i
    ldr r0, =__stack_top
    mov sp, r0

    /* Both the Keil image and GCC reference relocate vectors via VTOR. */
    ldr r0, =vector_table
    ldr r1, =0xe000ed08
    str r0, [r1]
    dsb
    isb

    ldr r0, =__data_load
    ldr r1, =__data_start
    ldr r2, =__data_end
1:
    cmp r1, r2
    bhs 2f
    ldmia r0!, {r3}
    stmia r1!, {r3}
    b 1b

2:
    ldr r1, =__bss_start
    ldr r2, =__bss_end
    movs r3, #0
3:
    cmp r1, r2
    bhs 4f
    stmia r1!, {r3}
    b 3b

4:
    cpsie i
    bl main
    b Default_Handler
.size Reset_Handler, .-Reset_Handler
.ltorg

.section .text.Default_Handler,"ax",%progbits
.type Default_Handler, %function
.thumb_func
Default_Handler:
    b .
.size Default_Handler, .-Default_Handler

.section .note.GNU-stack,"",%progbits
