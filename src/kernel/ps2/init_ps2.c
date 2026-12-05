#include "ps2.h"
#include "geheugen.h"

void init_ps2(){

    uint32_t intlist = get_next_free_msi_int();
    
    //
    // idt vertellen dat er een nieuwe interrupt is
    idt_set_entry(&idt[intlist],(void (*)(void)) ps2_interrupt, GDT_KERNEL_CODE, 0, IDT_TYPE_INTERRUPT_GATE);

    //
    // controleer of de echo goed is
    ps2_write_data_port(PS2_DATA_COMMAND_ECHO);
    uint8_t res = ps2_read_data_port();
    if(res!=PS2_DATA_COMMAND_ECHO){
        printk("unexpected responsein %s !=%x \n",__func__,res);
        return;
    }
    printk("Keyboard is daar!\n");

    //
    // aanzetten van de dinges
    ps2_write_data_port(PS2_DATA_COMMAND_ENABLESCANNING);
    res = ps2_read_data_port();
    if(res!=PS2_DATA_RESPONSE_ACK){
        printk("Kon de scan niet activeren\n");
    }

    //
    // zet de ioapic route
    set_ioapic_route(IOAPIC_GSI_KEYBOARD, intlist);

}