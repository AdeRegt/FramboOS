#include <geheugen.h>

void set_ioapic_route(int n, unsigned char vector){
    uint8_t requested_register = IOAPIC_REDIRECTION_TABLE + n * 2;
    *(volatile uint32_t*) (IOAPIC_BASE + IOAPIC_IOREGSEL) = requested_register;
    *(volatile uint32_t*) (IOAPIC_BASE + IOAPIC_IOWIN) = vector | (0<<16);
    *(volatile uint32_t*) (IOAPIC_BASE + IOAPIC_IOREGSEL) = requested_register + 1;
    *(volatile uint32_t*) (IOAPIC_BASE + IOAPIC_IOWIN) = get_lapic_id() << 24;
}