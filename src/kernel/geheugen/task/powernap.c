#include "beeldscherm.h"
#include "pci.h"

void powernap(int z){
    for(int i = 0 ; i < z ; i++){
        sleep(1000);
    }
}