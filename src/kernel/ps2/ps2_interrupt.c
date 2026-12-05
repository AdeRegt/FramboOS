#include "ps2.h"

INTERRUPT ps2_interrupt(interrupt_frame* frame){
    printk("__KEYBOARD INT %d__\n",inportb(PS2_DATA_REGISTER));
    acknowledge_interrupt();
}