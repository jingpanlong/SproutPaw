#pragma once
#include "art.h"
#include "motion.h"
#include "kitten.h"
/* Fully bounded decoding. Each image can be unpacked independently. */
static const U8 *art;
static U32 artSize;
static int unpack(Surface *out,U32 *store,int capacity,int id){
    if(!art||id<0||id>=ART_COUNT||artSize<ART_COUNT*4)return 0;
    const U32 *off=(const U32*)art;
    U32 start=off[id],end=id+1<ART_COUNT?off[id+1]:artSize;
    if(end>artSize||start>end||end-start<1028||(start&3))return 0;
    const U16 *hdr=(const U16*)(art+start);
    int w=hdr[0],h=hdr[1];
    if(!w||!h||w>capacity/h)return 0;
    const U32 *pal=(const U32*)(art+start+4);
    const U8 *s=art+start+1028,*limit=art+end;
    int total=w*h,i=0;
    while(i<total){
        if(s>=limit)return 0;
        int code=*s++,n=(code&127)+1;
        if(n>total-i||limit-s<(code<128?n:1))return 0;
        if(code>=128){U32 v=pal[*s++];while(n--)store[i++]=v;}
        else while(n--)store[i++]=pal[*s++];
    }
    out->w=w;out->h=h;out->bits=store;return 1;
}
static U32 lerp(U32 a,U32 b,U32 k){
    const U32 mask=0x00ff00ff;
    U32 rb=(((a&mask)*(256-k)+(b&mask)*k+0x800080)>>8)&mask;
    return rb|((((a>>8)&mask)*(256-k)+((b>>8)&mask)*k+0x800080)&0xff00ff00);
}
static U32 over(U32 src,U32 dst){
    U32 alpha=src>>24;
    if(!alpha)return dst;
    if(alpha==255)return src;
    return src+lerp(dst,0,alpha+1);
}
static void blit(Surface out,int x,int y,int w,int h,Surface in,int flip,int blend){
    if(w<=0||h<=0||w>out.w||h>out.h||x<0||y<0||x>out.w-w||y>out.h-h||!in.bits)return;
    int xstep=(in.w<<16)/w,ystep=(in.h<<16)/h;
    for(int j=0;j<h;j++){
        int sy=clamp(ystep*j+ystep/2-32768,0,(in.h-1)<<16);
        U32 *a=in.bits+(sy>>16)*in.w,*b=a+((sy>>16)+1<in.h?in.w:0);
        U32 *dst=out.bits+(y+j)*out.w+x;
        for(int i=0;i<w;i++){
            int sx=clamp(xstep*i+xstep/2-32768,0,(in.w-1)<<16);
            int l=sx>>16,r=min(in.w-1,l+1),k=(sx>>8)&255;
            U32 pixel=lerp(lerp(a[l],a[r],k),lerp(b[l],b[r],k),(sy>>8)&255);
            int at=flip?w-1-i:i;
            dst[at]=blend?over(pixel,dst[at]):pixel;
        }
    }
}
enum {SIZE_BTN=COAT_COUNT,SPEED_BTN=SIZE_BTN+4,QUIET_BTN=SPEED_BTN+3,START_BTN,
      PLAY_BTN,HIDE_BTN,EXIT_BTN,ABOUT_BTN,LANG_BTN,BACK_BTN,WECHAT_BTN,REDNOTE_BTN,PREVIEW_X=244,PREVIEW_D=192};
typedef char check_buttons[(int)HIT_COUNT==REDNOTE_BTN+1?1:-1];
#define UI_CAP (4*416*50)
static U32 demoPixels[256*256],bgPixels[4*PANEL_W*PANEL_H],uiPixels[UI_CAP];
static Surface bg,buttonImg;
enum { START_OFF, START_ON, START_MOVED, START_UNAVAILABLE };
typedef struct {int english,about,copied,startup;} PanelView;
static int bgId=-1;
static int enabledOnPage(PanelView view,int i){
    if(i<0||i>=HIT_COUNT)return 0;
    if(i==LANG_BTN)return 1;
    return view.about?i>=BACK_BTN:i<=ABOUT_BTN;
}
static int keyboardStep(PanelView view,int focus,int back){
    int i=focus<0?(back?0:HIT_COUNT-1):focus;
    for(int j=0;j<HIT_COUNT;j++){
        i=(i+(back?-1:1)+HIT_COUNT)%HIT_COUNT;
        if(enabledOnPage(view,i))return i;
    }
    return -1;
}
static int scale(int val,int dpi){return (val*dpi+48)/96;}
static int selected(Options o,int i,int hidden){
    if(i<SIZE_BTN)return o.coat==i;
    if(i<SPEED_BTN)return o.size==i-SIZE_BTN;
    if(i<QUIET_BTN)return o.speed==i-SPEED_BTN;
    if(i==QUIET_BTN)return o.quiet;
    if(i==HIDE_BTN)return hidden;
    return 0;
}
static void panelRender(Surface dst,int dpi,Options o,int hidden,int hotkey,Pose *pose,int hover,int focus,int redraw,PanelView view){
    int bgWanted=view.english?(view.about?EN_ABOUT_BG:EN_BACKGROUND):(view.about?ABOUT_BG:BACKGROUND);
    if(!bg.bits||bgId!=bgWanted){
        if(!unpack(&bg,bgPixels,4*PANEL_W*PANEL_H,bgWanted))return;
        bgId=bgWanted;redraw=1;
    }
    if(redraw){
        blit(dst,0,0,dst.w,dst.h,bg,0,0);
        for(int i=0;i<HIT_COUNT;i++){
            if(!enabledOnPage(view,i))continue;
            int active=i>=WECHAT_BTN?view.copied==i:selected(o,i,hidden);
            int img=(i==HIDE_BTN&&!hotkey?(view.english?EN_NO_KEY:NO_KEY):(view.english?EN_BUTTONS:BUTTONS)+2*i)+active;
            if(i==START_BTN){
                if(view.startup==START_UNAVAILABLE)img=view.english?EN_START_ERROR:START_ERROR;
                else if(view.startup==START_MOVED)img=view.english?EN_START_OLD_PATH:START_OLD_PATH;
                else img+=view.startup==START_ON;
            }
            if(!unpack(&buttonImg,uiPixels,UI_CAP,img))continue;
            int x=scale(hits[i][0],dpi),y=scale(hits[i][1],dpi);
            int w=scale(hits[i][2],dpi),h=scale(hits[i][3],dpi);
            blit(dst,x,y,w,h,buttonImg,0,1);
            if((i==focus||i==hover)&&x+w<=dst.w&&y+h<=dst.h){
                for(int v=0;v<h;v++)for(int u=0;u<w;u++){
                    U32 *d=dst.bits+(y+v)*dst.w+x+u;
                    if(i==focus&&v>=h-scale(3,dpi)&&u>w/4&&u<3*w/4)*d=0xfff69d3d;
                    else if(i==hover&&u>2&&u<w-3&&v>2&&v<h-3)*d=lerp(*d,0xff6ab579,33);
                }
            }
        }
    }else{
        int x=scale(PREVIEW_X,dpi),w=scale(PREVIEW_D,dpi),h=w;
        /* Sample just the changing top-right area. */
        for(int j=0;j<h;j++){
            int gy=clamp(((j*2+1)*bg.h*128)/dst.h-128,0,(bg.h-1)*256);
            U32 *a=bg.bits+bg.w*(gy>>8),*b=a+bg.w;
            for(int i=x;i<x+w;i++){
                int gx=clamp(((i*2+1)*bg.w*128)/dst.w-128,0,(bg.w-1)*256);
                int l=gx>>8;
                dst.bits[j*dst.w+i]=lerp(lerp(a[l],a[l+1],gx&255),lerp(b[l],b[l+1],gx&255),gy&255);
            }
        }
    }
    int d=scale(PREVIEW_D,dpi),n=min(d,242);
    Surface spr={n,n,demoPixels};
    render(spr,o.coat,pose,0);
    blit(dst,scale(PREVIEW_X,dpi),0,d,d,spr,0,1);
}
