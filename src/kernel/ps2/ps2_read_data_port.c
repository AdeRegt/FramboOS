#include "ps2.h"
#include "geheugen.h"

uint8_t ps2_read_data_port(){
    while((ps2_read_status_register()&PS2_STATUS_FLAG_OUTPUT_BUFFER_STATUS)==0);
    return inportb(PS2_DATA_REGISTER);
}