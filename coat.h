#pragma once
/* Pigments and measures in model units. Keep the three v3 coat IDs stable. */
enum { DOLL,GINGER,SILVER,BLUE,SIAM,CALICO,TUX,GOLD,MAINE,BENGAL,PERSIAN,BOMBAY,COAT_COUNT };
typedef struct {
    U32 base,deep,white,tip,body,mask,eye,shadow,nose,pad;
    float breadth,depth,ear,flare,ruff,plume,bulk,eyeScale;
} Coat;
static const Coat coats[COAT_COUNT]={
 /*               bib      tips    body     points   iris     limbus   nose     pads      head  muzzle ears  tilt mane tail build eyes */
 {0xcab5a3,0x4c3540,0xfffbf4,0xf9eee3,0xf2e5d6,0x785e5b,0x6cd8ff,0x215291,0xd57677,0xfa939b, 1.01f,1,1,.40f,1.09f,1.16f,1,1.02f},
 {0xffb254,0xb84e16,0xfffaec,0xffdb97,0xf6a345,0xd46923,0x9aebbb,0x236856,0xde7364,0xf78f91, 1,1,1.01f,.43f,.55f,.91f,1,1},
 {0xb4b7bd,0x403945,0xfffdf7,0xe1e3e4,0xb5b6be,0x666370,0xffcd53,0x995028,0xb86865,0xe89697, 1.02f,.99f,.97f,.43f,.58f,.96f,1.02f,1},
 {0x76869e,0x39415a,0x90a1b4,0xa7b5c8,0x738096,0x465368,0xffb935,0x9d4123,0x534359,0x926877, 1.065f,.96f,.81f,.52f,.57f,.95f,1.09f,1.045f},
 {0xf4d7ac,0x362331,0x664741,0xf9e3c1,0xefd1a9,0x573735,0x6adfff,0x21489e,0x392030,0xb57076, .925f,1.075f,1.12f,.58f,.22f,.70f,.91f,.985f},
 {0xfff9ee,0x302b38,0xfffcf4,0xe88c36,0xfff8ee,0xa45326,0xe4ed77,0x587a43,0xdb7372,0xf7939c, 1,1,1.035f,.45f,.58f,.88f,.96f,1},
 {0x36313f,0x1b1824,0xfffcf6,0x564d59,0x383344,0x322e38,0x94efb4,0x226443,0xd47676,0xf3909b, .99f,1,1.04f,.39f,.51f,.88f,.97f,1},
 {0xecac52,0x733f22,0xfff5d8,0xffdd92,0xf1bb61,0x975224,0x70efae,0x206653,0xb96955,0xba6f70, 1.063f,.96f,.82f,.54f,.78f,1,1.06f,1.04f},
 {0x94715a,0x392634,0xfff0d8,0xdbb889,0x89654d,0x594136,0xd6f477,0x527a3d,0xa85c53,0xae7372, 1.015f,1.09f,1.16f,.31f,1.45f,1.24f,1.04f,.94f},
 {0xe8a951,0x4b2924,0xffdd9c,0xf9c56e,0xe7a353,0x8e451d,0xb4ee6b,0x48712d,0x994b41,0x724349, .955f,1.055f,.99f,.53f,.22f,.79f,.96f,.98f},
 {0xfff9ed,0xcdbea7,0xfffffc,0xfffdf9,0xfffaf2,0xe5d7c8,0x78dbff,0x375599,0xe57f86,0xff9da6, 1.07f,.91f,.77f,.57f,1.34f,1.17f,1.065f,1.04f},
 {0x383447,0x14111d,0x454153,0x57586b,0x312e40,0x191626,0xffb340,0xa34621,0x241928,0x744755, .98f,.99f,.96f,.42f,.37f,.81f,.98f,1.04f}
};
static Coat skin;
static int coatIndex;
static U32 chestColor(void){
    if(coatIndex==SIAM)return skin.tip;
    if(coatIndex==MAINE)return 0xe4c8a8;
    return skin.white;
}
static U32 toeColor(void){
    if(coatIndex==BENGAL)return 0xc5803d;
    if(coatIndex==MAINE)return 0xe1c098;
    return skin.white;
}
static U32 earColor(int s){
    if(coatIndex==SIAM||coatIndex==DOLL)return skin.mask;
    if(coatIndex==CALICO)return s>0?skin.tip:skin.deep;
    return skin.base;
}
static int barred(void){
    return coatIndex==GINGER||coatIndex==SILVER||coatIndex==MAINE||coatIndex==BENGAL;
}
