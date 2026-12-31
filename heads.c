#include <stdio.h>
#include "kitten.h"
static U32 raw[256*256];
int main(void){
    FILE *f=fopen("build/heads.bgra","wb");
    if(!f)return 1;
    Pose p={0};
    for(int k=0;k<COAT_COUNT;k++){
        render((Surface){256,256,raw},k,&p,1);
        fwrite(raw,4,256*256,f);
    }
    return fclose(f);
}
