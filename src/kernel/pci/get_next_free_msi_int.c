#include "pci.h"

static uint32_t intlist = 0x21;

uint32_t get_next_free_msi_int(){
    return intlist++;
}