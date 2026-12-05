#include "ps2.h"
#include "geheugen.h"

uint8_t ps2_read_status_register(){
    return inportb(PS2_STATUS_REGISTER);
}