#include "ps2.h"
#include "geheugen.h"

void ps2_write_data_port(uint8_t data){
    while((ps2_read_status_register()&PS2_STATUS_FLAG_INPUT_BUFFER_STATUS)==1);
    outportb(PS2_DATA_REGISTER,data);
}