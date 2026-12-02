/*
 * Interrupt Descriptor Table (IDT)
 */

#include "kernel/idt.h"

#include "kernel/console.h"
#include "kernel/types.h"

#define IDT_ENTRIES 256

struct idt_entry {
    uint16_t offset_low;
    uint16_t selector;
    uint8_t ist;
    uint8_t type_attr;
    uint16_t offset_mid;
    uint32_t offset_high;
    uint32_t reserved;
} __attribute__((packed));

struct idt_ptr {
    uint16_t limit;
    uint64_t base;
} __attribute__((packed));

static struct idt_entry idt[IDT_ENTRIES];
static struct idt_ptr idtr;

/* Legacy 8259 PIC pair: command and data ports, and the vectors its IRQs are moved to. */
#define PIC1_COMMAND 0x20
#define PIC1_DATA 0x21
#define PIC2_COMMAND 0xA0
#define PIC2_DATA 0xA1
#define PIC1_VECTOR_BASE 32
#define PIC2_VECTOR_BASE 40
#define PIC_MASK_ALL 0xFF

static inline void pic_outb(uint16_t port, uint8_t val)
{
    __asm__ volatile("outb %0, %1" : : "a"(val), "Nd"(port));
}

/*
 * The firmware leaves IRQ0-7 on vectors 8-15, which in long mode are CPU exceptions: a timer
 * tick after sti arrived as a double fault. Move the IRQs to 32-47 and mask every line until
 * a driver exists that unmasks its own.
 */
static void pic_remap_and_mask(void)
{
    pic_outb(PIC1_COMMAND, 0x11); /* ICW1: initialise, ICW4 follows */
    pic_outb(PIC2_COMMAND, 0x11);
    pic_outb(PIC1_DATA, PIC1_VECTOR_BASE); /* ICW2: vector offsets */
    pic_outb(PIC2_DATA, PIC2_VECTOR_BASE);
    pic_outb(PIC1_DATA, 0x04); /* ICW3: secondary PIC on IRQ2 */
    pic_outb(PIC2_DATA, 0x02);
    pic_outb(PIC1_DATA, 0x01); /* ICW4: 8086 mode */
    pic_outb(PIC2_DATA, 0x01);
    pic_outb(PIC1_DATA, PIC_MASK_ALL);
    pic_outb(PIC2_DATA, PIC_MASK_ALL);
}

/* Exception handlers (implemented in assembly stub) */
extern void isr0(void);
extern void isr1(void);
extern void isr2(void);
extern void isr3(void);
extern void isr4(void);
extern void isr5(void);
extern void isr6(void);
extern void isr7(void);
extern void isr8(void);
extern void isr10(void);
extern void isr11(void);
extern void isr12(void);
extern void isr13(void);
extern void isr14(void);
extern void isr16(void);
extern void isr32(void);  /* Timer */
extern void isr128(void); /* Syscall */

static void idt_set_gate(uint8_t num, uint64_t handler, uint16_t selector, uint8_t flags)
{
    idt[num].offset_low = handler & 0xFFFF;
    idt[num].offset_mid = (handler >> 16) & 0xFFFF;
    idt[num].offset_high = (handler >> 32) & 0xFFFFFFFF;
    idt[num].selector = selector;
    idt[num].ist = 0;
    idt[num].type_attr = flags;
    idt[num].reserved = 0;
}

void idt_init(void)
{
    /* Clear IDT */
    for (int i = 0; i < IDT_ENTRIES; i++) {
        idt[i] = (struct idt_entry){0};
    }

    /* Install exception handlers */
    idt_set_gate(0, (uint64_t) isr0, 0x08, 0x8E);
    idt_set_gate(1, (uint64_t) isr1, 0x08, 0x8E);
    idt_set_gate(2, (uint64_t) isr2, 0x08, 0x8E);
    idt_set_gate(3, (uint64_t) isr3, 0x08, 0x8E);
    idt_set_gate(4, (uint64_t) isr4, 0x08, 0x8E);
    idt_set_gate(5, (uint64_t) isr5, 0x08, 0x8E);
    idt_set_gate(6, (uint64_t) isr6, 0x08, 0x8E);
    idt_set_gate(7, (uint64_t) isr7, 0x08, 0x8E);
    idt_set_gate(8, (uint64_t) isr8, 0x08, 0x8E);
    idt_set_gate(10, (uint64_t) isr10, 0x08, 0x8E);
    idt_set_gate(11, (uint64_t) isr11, 0x08, 0x8E);
    idt_set_gate(12, (uint64_t) isr12, 0x08, 0x8E);
    idt_set_gate(13, (uint64_t) isr13, 0x08, 0x8E);
    idt_set_gate(14, (uint64_t) isr14, 0x08, 0x8E);
    idt_set_gate(16, (uint64_t) isr16, 0x08, 0x8E);
    idt_set_gate(32, (uint64_t) isr32, 0x08, 0x8E);
    idt_set_gate(128, (uint64_t) isr128, 0x08, 0xEE); /* Syscall */

    /* Load IDT */
    idtr.limit = sizeof(idt) - 1;
    idtr.base = (uint64_t) &idt;
    __asm__ volatile("lidt %0" : : "m"(idtr));

    /* Must happen before anyone executes sti */
    pic_remap_and_mask();

    kprintf("[IDT] Exception handlers installed\n");
}

void exception_handler(struct interrupt_frame *frame)
{
    kprintf("\n[EXCEPTION] Interrupt %d, error code: %x\n", frame->int_no, frame->err_code);
    kprintf("  RIP: %p\n", frame->rip);
    kprintf("  RSP: %p\n", frame->rsp);
    kprintf("  CS:  %x, SS: %x\n", frame->cs, frame->ss);
    kprintf("  RFLAGS: %p\n", frame->rflags);

    if (frame->int_no == 14) {
        /* Page fault */
        uint64_t cr2;
        __asm__ volatile("mov %%cr2, %0" : "=r"(cr2));
        kprintf("  CR2 (fault address): %p\n", cr2);
    }

    kprintf("[PANIC] Halting system\n");
    while (1) {
        __asm__ volatile("hlt");
    }
}

/* Weak timer handler (can be overridden by scheduler) */
__attribute__((weak)) void timer_handler(struct interrupt_frame *frame)
{
    (void) frame;
    /* Do nothing by default */
}
