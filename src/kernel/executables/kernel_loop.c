#include "bootloader.h"
#include "beeldscherm.h"
#include "pci.h"
#include "bestandensysteem.h"

void kernel_loop(){
    printk("kernel loop aan!\n");
    wachten_op_bestandssysteem();
    beeldscherm_leeg();
    powernap(20);
    printk("Het bestandssysteem is gesignaleerd!\n");
    char *eargs[] = {0};
    execvp("HELLO.BAS",eargs);
    while(1);
}