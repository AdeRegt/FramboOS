#include "geheugen.h"

int strcmp(char* a,char* b){
    int c = 0;
    while(1){
        if(a[c]!=b[c]){
            return 1;
        }
        if(a[c]==0&&b[c]==0){
            break;
        }
        c++;
    }
    return 0;
}