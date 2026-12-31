#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include "core.h"
static U32 cache[9*PANEL_W*PANEL_H];
static void loadAssets(void){
    FILE *f=fopen("art.bin","rb");assert(f);
    fseek(f,0,SEEK_END);artSize=(U32)ftell(f);rewind(f);
    U8 *src=malloc(artSize);assert(src);
    assert(fread(src,1,artSize,f)==artSize);fclose(f);art=src;
    Surface view={0};
    for(int i=0;i<ART_COUNT;i++){
        assert(unpack(&view,cache,4*PANEL_W*PANEL_H,i));
        for(int j=0;j<view.w*view.h;j++){
            U32 pixel=view.bits[j],alpha=pixel>>24;
            for(int c=0;c<24;c+=8)assert(((pixel>>c)&255)<=alpha);
        }
    }
    assert(!unpack(&view,cache,100,0));
    assert(!unpack(&view,cache,100,-1));
    assert(!unpack(&view,cache,40000,ART_COUNT));
    U32 size=artSize;artSize=510;assert(!unpack(&view,cache,40000,0));artSize=size;
    printf("Decoded %d UI assets\n",ART_COUNT);
}
static void controls(void){
    for(int variant=0;variant<4;variant++){
        PanelView page={variant%2,variant/2,0,START_OFF};
        int at=-1,visited[HIT_COUNT]={0};
        for(int i=0;i<HIT_COUNT;i++){
            int next=keyboardStep(page,at,0);
            assert(next>=0&&enabledOnPage(page,next));
            if(at>=0)assert(keyboardStep(page,next,1)==at);
            visited[next]=1;at=next;
        }
        for(int i=0;i<HIT_COUNT;i++)assert(visited[i]==enabledOnPage(page,i));
        for(int i=0;i<20;i++){
            int dp=60+12*i;Surface ui={scale(PANEL_W,dp),scale(PANEL_H,dp),cache};
            Options o={i%COAT_COUNT,i%4,i%3,i%2};
            Pose pose={0};Action a={0};demoPose(&pose,&a,1000,.02f);
            page.startup=i%4;
            page.copied=i%2?WECHAT_BTN:REDNOTE_BTN;
            panelRender(ui,dp,o,i%2,(i/2)%2,&pose,i%HIT_COUNT,i%HIT_COUNT,1,page);
            panelRender(ui,dp,o,i%2,(i/2)%2,&pose,i%HIT_COUNT,i%HIT_COUNT,0,page);
            assert(bgId==(page.english?EN_BACKGROUND:BACKGROUND)+page.about);
            assert((ui.bits[ui.w*ui.h-1]>>24)==255);
            assert(selected(o,o.coat,0)&&selected(o,o.size+SIZE_BTN,0)&&selected(o,o.speed+SPEED_BTN,0));
        }
        Surface ui={PANEL_W*2,PANEL_H*2,cache};Options o={0,1,1,1};
        Pose pose={0};Action a={WAVE,0,0};
        for(int i=0;i<20;i++)demoPose(&pose,&a,i*16,.016f);
        assert(visited[START_BTN]==!page.about);
        page.copied=0;page.startup=START_OFF;
        panelRender(ui,192,o,0,1,&pose,-1,-1,1,page);
        const char *files[]={"build/settings.bgra","build/settings-en.bgra","build/about.bgra","build/about-en.bgra"};
        FILE *f=fopen(files[variant],"wb");assert(f);fwrite(cache,4,ui.w*ui.h,f);fclose(f);
        if(!page.about){
            int row=(hits[START_BTN][1]+19)*2,button=(hits[START_BTN][0]+389)*2;
            U32 off=cache[row*ui.w+button];
            page.startup=START_ON;
            panelRender(ui,192,o,0,1,&pose,-1,-1,1,page);
            assert(cache[row*ui.w+button]!=off);
            f=fopen(page.english?"build/startup-en.bgra":"build/startup.bgra","wb");assert(f);
            fwrite(cache,4,ui.w*ui.h,f);fclose(f);
        }
    }
    puts("Passed 80 page, language and DPI combinations plus keyboard navigation");
}
static void movement(void){
    Options cfg={0,1,1,1};Pet cat={0};Point mouse={600,270};
    Rect area={0,0,1920,1050};int dpi=96,box=boxSize(cfg.size,dpi);
    U64 time=20000;
    #define tick(dt) do{time+=(dt);advance(&cat,cfg,mouse,area,box,dpi,time);}while(0)
    tick(0);
    float x=cat.x;mouse.x+=3;tick(16);assert(cat.x==x);
    for(int i=0;i<120;i++){mouse.x+=6;tick(16);}
    assert(cat.x<mouse.x&&cat.x>mouse.x-box*2&&cat.pose.yaw>.95f);
    float maxTurn=0;
    for(int i=0;i<180;i++){
        float last=cat.pose.yaw;mouse.x-=5;tick(16);maxTurn=high(maxTurn,F(wrap(last-cat.pose.yaw)));
    }
    assert(cat.x>mouse.x&&cat.pose.yaw<-.90f&&maxTurn<.32f);
    for(int i=0;i<80;i++)tick(16);
    assert(cat.pose.stand<.02f&&cat.pose.walk<.02f);
    for(int i=0;i<200;i++)tick(16);
    assert(cat.pose.stand<.02f&&cat.pose.walk<.02f);
    press(&cat,mouse,time,0);for(int i=0;i<10;i++)tick(16);
    assert(cat.pose.raise>.86f);
    mouse.x+=44;for(int i=0;i<50;i++)tick(16);
    assert(cat.pose.grab>.95f);cat.left=0;
    press(&cat,mouse,time,1);cat.left=0;for(int i=0;i<22;i++)tick(16);assert(cat.pose.wave>.95f);
    react(&cat,HOP,time,0);for(int i=0;i<26;i++)tick(16);assert(cat.pose.jump>.91f);
    react(&cat,ROLL,time,0);assert(cat.action.pose==HOP);
    for(int i=0;i<33;i++)tick(16);
    react(&cat,ROLL,time,1);for(int i=0;i<63;i++)tick(16);assert(cat.pose.spin>PI);
    for(int i=0;i<64;i++)tick(16);
    for(int i=0;i<6;i++){mouse.x+=(i%2?-95:95);tick(95);}
    assert(cat.action.pose==LOVE);
    for(int i=0;i<770;i++)tick(16);
    assert(cat.pose.sleep>.99f&&F(cat.x-mouse.x)>box*.76f);
    mouse.x=1040;tick(16);assert(cat.pose.sleep>.6f);
    for(int i=0;i<60;i++)tick(16);assert(cat.pose.sleep<.05f);
    area=(Rect){-1920,-900,0,140};mouse=(Point){-1840,-850};
    for(int i=0;i<320;i++)tick(16);
    assert(cat.x<0&&cat.y<0&&cat.x>area.l&&cat.y>area.t);
    for(int k=0;k<3;k++)for(int sz=0;sz<4;sz++)for(int j=0;j<6;j++){
        cfg.speed=k;cfg.size=sz;dpi=96+48*j;box=boxSize(sz,dpi);
        for(int i=0;i<3000;i++){
            if(i%19==0){mouse.x=area.l+rand()%1920;mouse.y=area.t+rand()%1040;}
            tick(rand()%72);
            assert(nearest(cat.x)-box/2>=area.l&&nearest(cat.y)-box/2>=area.t);
            assert(nearest(cat.x)-box/2+box<=area.r&&nearest(cat.y)-box/2+box<=area.b);
            assert(F(cat.x)<5000&&F(cat.y)<5000&&cat.pose.cycle>=0&&cat.pose.cycle<1&&F(cat.pose.yaw)<=PI+.00001f&&F(wrap(cat.pose.headYaw-cat.pose.yaw))<=1.0901f);
        }
    }
    printf("Passed motion and input tests, max turn per 16 ms %.3f radians, 216000 stress samples\n",maxTurn);
}
static void artwork(void){
    int n=0,bad=0;
    for(int k=0;k<COAT_COUNT;k++)for(int action=0;action<TRICK_COUNT;action++){
        Pose p={0};Action a={action,k%2,0};
        for(int i=0;i<64;i++){
            demoPose(&p,&a,duration(action)*i/64,.015f);
            if(action==0){p.yaw=PI*cs(.1f*i);p.headYaw=p.yaw-.34f*sn(p.yaw);p.stand=p.walk=1;p.gallop=.5f-.5f*cs(.1f*i);p.cycle=i/15.f-(int)(i/15.f);}
            int side=72;
            render((Surface){side,side,cache},k,&p,0);n++;
            if(clipped){bad++;if(bad<5)printf("clipped coat %d act %d sample %d\n",k,action,i);}
            for(int j=0;j<side*side;j++){
                U32 c=cache[j],alpha=c>>24;
                for(int b=0;b<24;b+=8)assert(((c>>b)&255)<=alpha);
                if((j<side||j%side==0||j%side==side-1||j>=side*(side-1))&&alpha){
                    if(bad++<10)printf("edge coat %d act %d sample %d at %d %d alpha %u\n",k,action,i,j%side,j/side,alpha);
                }
            }
        }
    }
    printf("Rendered %d samples with %d edge contacts\n",n,bad);
    assert(!bad);
}
static U32 pix[420*420];
static void combined(void){
    Options cfg={0,1,1,1};Pet cat={0};Point mouse={600,270};
    Rect area={0,0,1920,1050};int dpi=96,box=boxSize(cfg.size,dpi);
    U64 time=20000;int count=0,per[TRICK_COUNT]={0},edges=0;
    for(int i=0;i<3000;i++){
        if(i%60==0)react(&cat,1+(i/60)%(TRICK_COUNT-1),time,i%120==0);
        if(i%80==0){mouse.x=rand()%1920;mouse.y=rand()%998;}
        if(i%260==0){press(&cat,mouse,time,0);}if(i%260==195)cat.left=0;
        time+=17;advance(&cat,cfg,mouse,area,box,dpi,time);
        render((Surface){48,48,pix},(i/13)%COAT_COUNT,&cat.pose,0);
        if(clipped){
            count++;per[cat.action.pose]++;
            if(count<7)printf("pose %d y%f heading%f g%f spin%f\n",cat.action.pose,cat.pose.yaw,cat.pose.headYaw,cat.pose.gallop,cat.pose.spin);
            for(int j=0;j<48;j++)if(pix[j]||pix[47*48+j]||pix[j*48]||pix[j*48+47]){edges++;break;}
        }
    }printf("%d contacts (%d edges) per pose",count,edges);for(int i=0;i<TRICK_COUNT;i++)printf(" %d",per[i]);puts("");assert(count==0&&edges==0);
}

static void directions(void){
    Options o={0,1,1,1};Rect region={0,0,1940,1900};
    for(int test=0;test<4;test++){
        Pet p={0};Point m={968,826};float lastStep=0;
        int runs=0;
        for(int i=0;i<987;i++){
            if(i>29&&i<244){
                float theta=(i-30)*TAU/215;
                if(test==0)m.y-=3;
                if(test==1)m.y+=3;
                if(test==2){m.x=nearest(960+466*sn(theta));m.y=nearest(860+368*cs(theta));}
                if(test==3)m.x+=i>140?-7:6;
            }
            float last=p.pose.yaw,head=p.pose.headYaw;
            int run=p.running;
            advance(&p,o,m,region,136,96,20000+16*i);
            if(p.running&&!run)runs++;
            if(i>0){
                assert(F(wrap(last-p.pose.yaw))<.216f);
                assert(F(wrap(head-p.pose.headYaw))<.295f);
                lastStep=high(lastStep,F(wrap(last-p.pose.yaw)));
            }
            if(i==154&&test==0)assert(cs(p.pose.yaw)<-.99f);
            if(i==154&&test==1)assert(cs(p.pose.yaw)>.99f);
            if(i==96&&test==2)assert(cs(p.pose.yaw)<-.92f);
            if(i==633)assert(p.pose.groom>.96f);
            if(i==982)assert(p.pose.sleep>.99f&&!p.running);
        }
        assert(runs<=3);
        printf("Track %d, max angular step = %.3f radians, %d starts\n",test,lastStep,runs);
    }
    Pet p={0};Point m={1160,888};
    for(int i=0;i<=260;i++){
        m.x=i<=100?1160-i:1060+(i-100)/2;
        advance(&p,o,m,region,136,96,20000+i*16);
        assert(p.pose.tailSide>.99f&&!p.running);
    }
    for(int j=0;j<4;j++)for(int dpi=72;dpi<=384;dpi+=24){
        int n=boxSize(j,dpi);
        drawKitten((Surface){n,n,pix},(j*14+dpi/24)%COAT_COUNT,&p.pose,0,-.75f,.36f);
        assert(!clipped);
        for(int i=0;i<n*n;i++){
            U32 a=pix[i]>>24;
            assert((pix[i]&255)<=a&&((pix[i]>>8)&255)<=a&&((pix[i]>>16)&255)<=a);
        }
    }
    puts("Passed vertical, circular, reversal, idle gaze and 56 scale/alpha checks");
}

static void rolling(void){
    Rect work={0,0,1600,1200};Options cfg={0,1,1,1};
    int n=0;
    for(int f=-1;f<=1;f+=2)for(int rev=0;rev<=1;rev++){
        Pet p={0};Point pt={800+f*300,500};
        U64 t=3000;
        advance(&p,cfg,pt,work,136,96,t);
        react(&p,ROLL,t,rev);
        float y=p.y,angle=0;
        for(int i=1;i<=125;i++){
            t+=16;
            advance(&p,cfg,pt,work,136,96,t);
            Pose *q=&p.pose;
            if(i<=124){
                assert(!p.running&&q->jump==0);
                assert(F(angle-q->spin)<.15f);
                angle=q->spin;
            }
            if(i==62){
                assert(F(F(angle)-PI)<.02f&&q->tuck>.99f);
                assert((p.y-y)*(rev?1:-1)>15);
            }
            if(i==123)assert(F(F(p.y-y)-136*.247f)<.2f);
            if(i%2)continue;
            render((Surface){72,72,pix},(i+rev)%COAT_COUNT,q,0);n++;
            assert(!clipped);
            if(i>24&&i<99){
                assert(groundRoll>.99f&&contactCount==3);
                for(int j=0;j<3;j++)assert(contacts[j].z>70);
            }
        }
        assert(!p.pose.tuck&&!p.pose.spin);
    }
    Action a={0};play(&a,ROLL,10000,0);
    for(int i=0;i<16;i++)play(&a,ROLL,10010+i*99,1);
    continueRoll(&a,11615);
    assert(a.start==11230&&a.reverse==1&&!a.pending);
    play(&a,ROLL,11640,1);continueRoll(&a,12845);
    assert(a.start==11230&&!a.pending);
    play(&a,ROLL,14000,0);play(&a,ROLL,14500,1);
    continueRoll(&a,15611);
    assert(a.start==15230&&a.reverse==1&&!a.pending);
    printf("Passed both headings and wheel signs, %d roll frames and continuation checks\n",n);
}
static void tricks(void){
    for(int k=STRETCH;k<TRICK_COUNT;k++){
        Pose p={0};Action a={k,0,0};float hi=0,lo=0;
        for(int t=0;t<duration(k);t+=16){
            demoPose(&p,&a,t,.016f);
            float x=k==KNEAD?p.pressL-p.pressR:k==YAWN?p.yawn:k==STRETCH?p.stretch:p.tilt;
            hi=high(hi,x);lo=low(lo,x);
        }
        assert(hi>(k==PEEK?.25f:.75f));
        if(k==KNEAD)assert(lo<-.75f);
    }
    puts("Passed stretch, alternate paw presses, yawn and head tilt checks");
}

int main(void){
    loadAssets();controls();movement();directions();rolling();tricks();artwork();combined();free((void*)art);return 0;
}
