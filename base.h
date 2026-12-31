#pragma once
typedef unsigned char U8;
typedef unsigned short U16;
typedef unsigned int U32;
typedef unsigned long long U64;
typedef long long I64;
typedef struct {int x,y;} Point;
typedef struct {int l,t,r,b;} Rect;
typedef struct {int w,h;U32 *bits;} Surface;
typedef struct {int coat,size,speed,quiet;} Options;
static int min(int x,int y){return x<y?x:y;}
static int max(int x,int y){return x>y?x:y;}
static int clamp(int v,int lo,int hi){return min(max(v,lo),hi);}
static int mag(int x){return x<0?-x:x;}
static int nearest(float v){return (int)(v+(v<0?-.5f:.5f));}
static float low(float x,float y){return x<y?x:y;}
static float high(float x,float y){return x>y?x:y;}
static float limit(float x,float a,float b){return low(b,high(a,x));}
static float F(float x){return x<0?-x:x;}
static float sat(float x){return limit(x,0,1);}
static float mix(float a,float b,float t){return a+(b-a)*t;}
static float sq(float a){return a*a;}
static float ease(float x){x=sat(x);return x*x*(3-2*x);}
static float ss(float a,float b,float x){return ease((x-a)/(b-a));}
static float pulse(float a,float b,float c,float d,float t){return ss(a,b,t)*ss(d,c,t);}
#ifdef _MSC_VER
#include <math.h>
#define root sqrtf
#define JOB __declspec(noinline)
#else
#define root __builtin_sqrtf
#define JOB __attribute__((noinline))
#endif
#define PI 3.141592654f
#define TAU 6.283185307f
static float sn(float a){
    a-=nearest(a/TAU)*TAU;
    if(a>PI/2)a=PI-a;
    if(a<-PI/2)a=-PI-a;
    float b=a*a;
    return a*(1-b*(.166666665f-b*(.00833332f-b*(.000198409f-b*(.0000027526f-b*2.39e-8f)))));
}
static float cs(float a){return sn(a+PI/2);}
static float wrap(float a){return a-TAU*nearest(a/TAU);}
typedef struct {float x,y,z;} V;
static V v(float x,float y,float z){V r={x,y,z};return r;}
static V add(V a,V b){return v(a.x+b.x,a.y+b.y,a.z+b.z);}
static V sub(V a,V b){return v(a.x-b.x,a.y-b.y,a.z-b.z);}
static V mul(V a,float k){return v(a.x*k,a.y*k,a.z*k);}
static float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
static V cross(V a,V b){return v(a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x);}
static V unit(V a){return mul(a,1.f/root(dot(a,a)+1e-12f));}
static V blend(V a,V b,float k){return add(a,mul(sub(b,a),k));}
static V bezier(V a,V b,V c,V d,float t){
    float s=1-t;
    return add(add(mul(a,s*s*s),mul(b,3*s*s*t)),add(mul(c,3*s*t*t),mul(d,t*t*t)));
}
typedef struct {V o,x,y,z;} Space;
static Space identity(void){Space a={{0,0,0},{1,0,0},{0,1,0},{0,0,1}};return a;}
static V tangent(Space a,V p){return add(mul(a.x,p.x),add(mul(a.y,p.y),mul(a.z,p.z)));}
static V pos(Space a,V p){return add(a.o,tangent(a,p));}
static Space shift(Space a,V p){a.o=pos(a,p);return a;}
static Space rx(Space a,float t){V y=a.y;float c=cs(t),s=sn(t);a.y=add(mul(y,c),mul(a.z,s));a.z=sub(mul(a.z,c),mul(y,s));return a;}
static Space ry(Space a,float t){V x=a.x;float c=cs(t),s=sn(t);a.x=sub(mul(x,c),mul(a.z,s));a.z=add(mul(a.z,c),mul(x,s));return a;}
static Space rz(Space a,float t){V x=a.x;float c=cs(t),s=sn(t);a.x=add(mul(x,c),mul(a.y,s));a.y=sub(mul(a.y,c),mul(x,s));return a;}
enum { REST,TAP,WAVE,HOP,ROLL,LOVE,STRETCH,KNEAD,YAWN,PEEK,TRICK_COUNT };
typedef struct {
    float time,cycle,walk,gallop,stand,sleep,breath;
    float yaw,headYaw,look,tilt,gaze,ear,tail,blink,smile;
    float raise,wave,grab,jump,crouch,spin,tuck,heart,star,effect,front,tailSide;
    float bank,turn,focus,groom,lick,pointerX,pointerY,lean;
    float yawn,stretch,knead,paddle,peek,recoil,rollDir,rollPhase,pressL,pressR;
    int side;
} Pose;
