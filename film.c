/* Offline playback through the same renderer and controllers as the EXE.
   Write premultiplied BGRA tiles, grouped by shot and frame. */
#include <stdio.h>
#ifdef _WIN32
#include <io.h>
#include <fcntl.h>
#endif
#include "core.h"
static U32 bits[420*420];
static FILE *meta;
enum { FPS=50 };
static int output(int scene,int frame,int n,int k,int x,int y,int mx,int my,Pose *p){
    render((Surface){n,n,bits},k,p,0);
    if(clipped){fprintf(stderr,"edge %d %d %d\n",scene,frame,k);return 0;}
    fprintf(meta,"%d %d %d %d %d %d %d %d\n",scene,frame,n,k,x,y,mx,my);
    return fwrite(bits,4,n*n,stdout)==(size_t)n*n;
}
static int track(int scene,int n,int k,int frames){
    Rect work={-420,-420,1620,1120};
    Pet pet={0};Options o={k,1,1,0};
    for(int i=0;i<frames;i++){
        float t=i/(float)FPS;
        U64 now=20000+i*1000/FPS;
        float x,y;
        if(scene==0){
            x=693;y=218;
            if(i==25)react(&pet,ROLL,now,0);
            if(i==100)react(&pet,ROLL,now,1); /* continue the roll in reverse */
            if(i==199)react(&pet,WAVE,now,0);
        }else if(scene==1){
            x=258+512*ss(.2f,1.41f,t)-567*ss(1.62f,3.0f,t)+412*ss(3.28f,4.51f,t);
            y=288-111*ss(.27f,1.36f,t)+129*ss(1.66f,2.91f,t)-60*ss(3.69f,4.55f,t);
            if(i==160)react(&pet,HOP,now,0);
            if(i==232)react(&pet,TAP,now,0);
            if(i>=245&&i<=272)x+=42*sn((i-245)*PI*.20f);
        }else{
            x=778;y=202;
            if(i==26)pet.active=now-4880; /* skip the wait before grooming */
        }
        Point pointer={nearest(x),nearest(y)};
        advance(&pet,o,pointer,work,n,96,now);
        if(scene==1&&i==275&&pet.action.pose!=LOVE){
            fprintf(stderr,"Shake not recognized\n");return 0;
        }
        int px=nearest(pet.x),py=nearest(pet.y);
        if(!output(scene,i,n,k,px,py,pointer.x,pointer.y,&pet.pose))return 0;
    }
    return 1;
}
static int tricks(void){
    static const int k[]={MAINE,BLUE,PERSIAN,CALICO};
    static const int a[]={STRETCH,KNEAD,YAWN,PEEK};
    Pose p[4]={0};
    for(int frame=0;frame<147;frame++){
        for(int j=0;j<4;j++){
            Action demo={a[j],0,0};
            demoPose(&p[j],&demo,frame*20,.02f);
            if(!output(2,frame,264,k[j],143+j*225,245,0,0,&p[j]))return 0;
        }
    }
    return 1;
}
static int gallery(void){
    for(int k=0;k<COAT_COUNT;k++){
        Pose p={0};Action a={REST,0,0};
        p.time=.38f*k;
        demoPose(&p,&a,0,.02f);
        p.yaw=k%2?-.34f:.34f;p.headYaw=p.yaw*.36f;
        p.tailSide=k%2?-1.f:1.f;p.tilt=.08f*sn(3.7f*k);p.blink=0;
        if(!output(4,0,176,k,130+233*(k%4),120+157*(k/4),0,0,&p))return 0;
    }
    return 1;
}
int main(void){
#ifdef _WIN32
    _setmode(_fileno(stdout), _O_BINARY);
#endif
    meta=fopen("build/movie.txt","w");
    if(!meta)return 1;
    if(!track(0,420,DOLL,263)||!track(1,212,GINGER,331)||!tricks()||
       !track(3,354,SILVER,390)||!gallery())return 2;
    return fclose(meta);
}
