#include "geheugen.h"

int strlen(char* a){
    int b = 0;
    while(1){
        if(!a[b++]){
            break;
        }
    }
    return b;
}