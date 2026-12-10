.section .text

# --------------------------------------------------------------------------
# default_stub: every IDT entry initially points here. If an unexpected
# exception or IRQ fires, we disable interrupts, try to print '!' to COM1
# (serial) so the developer knows a fault occurred, then halt. No triple
# fault, no reset loop.
# --------------------------------------------------------------------------
.global default_stub
.type default_stub, @function
default_stub:
    cli

    # Wait for COM1 TX ready
    movw $0x3FD, %dx            # Line Status Register
1:  inb  %dx, %al
    testb $0x20, %al
    jz 1b

    # Send '!'
    movb $'!', %al
    movw $0x3F8, %dx
    outb %al, %dx

2:  hlt
    jmp 2b
.size default_stub, . - default_stub

# --------------------------------------------------------------------------
# keyboard_irq_stub: IRQ1 (INT 0x21). Saves all GP registers, calls C
# handler, restores, then iretq. CLD clears DF per SysV ABI.
# --------------------------------------------------------------------------
.global keyboard_irq_stub
.type keyboard_irq_stub, @function
keyboard_irq_stub:
    cld

    pushq %rax
    pushq %rbx
    pushq %rcx
    pushq %rdx
    pushq %rsi
    pushq %rdi
    pushq %rbp
    pushq %r8
    pushq %r9
    pushq %r10
    pushq %r11
    pushq %r12
    pushq %r13
    pushq %r14
    pushq %r15

    call keyboard_irq_handler_c

    popq %r15
    popq %r14
    popq %r13
    popq %r12
    popq %r11
    popq %r10
    popq %r9
    popq %r8
    popq %rbp
    popq %rdi
    popq %rsi
    popq %rdx
    popq %rcx
    popq %rbx
    popq %rax

    iretq
.size keyboard_irq_stub, . - keyboard_irq_stub
