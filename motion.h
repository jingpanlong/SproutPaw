#pragma once
#include "base.h"
/* Wheel input is coalesced to one continuation, never an unbounded queue. */
typedef struct {int pose,reverse;U64 start;int pending;U64 wheelTime;} Action;
typedef struct {
    float x,y,vx,vy,bodyRate,headRate,lookRate,restGap,moveYaw,throttle,alert,tailGoal;
    int facing,initialized,left,running,lastDir,reversals,pushed,makeRoom,wasIdle;
    unsigned idleIndex;
    Point mouse,press;
    U64 active,last,change,lastShake,pressed,rollStart;
    Action action;
    Pose pose;
} Pet;
static int boxSize(int size,int dpi){
    static const int pixels[]={90,136,172,212};
    return clamp((pixels[size]*dpi+48)/96,48,420);
}
static int duration(int kind){
    switch(kind){
        case TAP:return 482;case WAVE:return 1170;case HOP:return 880;
        case LOVE:return 1520;case ROLL:return 2000;
        case STRETCH:return 2180;case KNEAD:return 2470;
        case YAWN:return 1960;case PEEK:return 1820;default:return 0;
    }
}
static int performing(const Action *a,U64 now){return now-a->start<(U64)duration(a->pose);}
static void play(Action *a,int pose,U64 now,int reverse){
    if(a->pose==ROLL&&pose==ROLL&&performing(a,now)){
        if(now-a->start<1610){
            a->pending=reverse?-1:1;
            a->wheelTime=now;
        }
        return;
    }
    /* A takeoff or a roll must finish before another trick starts. */
    if(performing(a,now)&&(a->pose==ROLL||a->pose==HOP||(a->pose==pose&&now-a->start<200)))return;
    a->start=now;a->pose=pose;a->reverse=reverse;a->pending=0;
}
static void continueRoll(Action *a,U64 now){
    if(a->pose!=ROLL||!a->pending||now-a->start<1610)return;
    /* A deliberate reversal is remembered until the next prone pose.
       A burst of same-sign notches must still be recent to keep rolling. */
    int reverse=a->pending<0;
    if((now-a->wheelTime<470||reverse!=a->reverse)&&now-a->start<1850){
        a->start+=1230; /* enter the next turn at 380 ms while still prone */
        a->reverse=reverse;
    }
    a->pending=0;
}
/* A little dwell belly-up. Position and speed match at the middle knot. */
static float rollProgress(float t){
    float u=sat((t-.19f)/.615f);
    return .5f*(ease(2*u)+ease(2*u-1));
}
static void react(Pet *p,int pose,U64 now,int reverse){
    p->active=now;
    play(&p->action,pose,now,reverse);
}
static void press(Pet *p,Point pt,U64 now,int ctrl){
    p->left=1;p->pressed=now;p->press=pt;react(p,ctrl?WAVE:TAP,now,0);
}
static void observeShake(Pet *p,Point pt,U64 now,int dpi){
    int dx=pt.x-p->mouse.x;
    if(mag(dx)<max(3,dpi/20))return;
    int dir=dx>0?1:-1;
    if(p->lastDir!=dir){
        if(now-p->change>230)p->reversals=0;
        if(p->pushed>dpi/3&&now-p->change>35)p->reversals++;
        p->change=now;p->pushed=0;p->lastDir=dir;
        if(p->reversals>=4&&now-p->lastShake>1400&&!p->left){
            p->lastShake=now;p->reversals=0;react(p,LOVE,now,0);
        }
    }
    p->pushed=min(10000,p->pushed+mag(dx));
}
static float fade(float rate,float dt){
    float t=rate*dt;
    return 1-1/(1+t+.48f*t*t+.235f*t*t*t);
}
static float follow(float a,float target,float rate,float dt){return mix(a,target,fade(rate,dt));}
static float spring(float x,float target,float *velocity,float f,float dt){
    float decay=1-fade(f,dt),offset=x-target;
    float temp=(*velocity+offset*f)*dt;
    *velocity=(*velocity-f*temp)*decay;
    return target+(offset+temp)*decay;
}
static void animate(Pose *p,const Action *action,U64 now,float dt,int hold,float restless,float idle,unsigned idleIndex){
    p->time+=dt;if(p->time>=10*TAU)p->time-=10*TAU;
    float t=p->time;
    int act=performing(action,now)?action->pose:REST;
    float u=act?(float)(now-action->start)/duration(act):0;
    float hop=act==HOP?u:0,roll=act==ROLL?u:0;
    float love=act==LOVE?u:0,wave=act==WAVE?u:0,tap=act==TAP?u:0;
    int quiet=act==REST&&!hold;
    float playTime=(idle-2.56f)/2.42f;
    float napTime=(idle-7.57f)/2.04f;
    float knead=act==KNEAD?u:quiet&&idleIndex%3==0?playTime:0;
    float stretch=act==STRETCH?u:quiet&&idleIndex%3==1?playTime:0;
    float peek=act==PEEK?u:quiet&&idleIndex%3==2?playTime:0;
    float yawn=act==YAWN?u:quiet?napTime:0;
    p->knead=follow(p->knead,pulse(0,.17f,.81f,1,knead),17,dt);
    float tread=sn(knead*TAU*3.64f);
    p->pressL=follow(p->pressL,p->knead*(.5f+.5f*tread),31,dt);
    p->pressR=follow(p->pressR,p->knead*(.5f-.5f*tread),31,dt);
    p->stretch=follow(p->stretch,pulse(.01f,.35f,.64f,.98f,stretch),18,dt);
    p->peek=follow(p->peek,pulse(0,.24f,.71f,.99f,peek),20,dt);
    p->yawn=follow(p->yawn,pulse(.065f,.44f,.57f,.86f,yawn),21,dt);
    p->effect=u;
    p->wave=follow(p->wave,pulse(.02f,.225f,.73f,.96f,wave),38,dt);
    p->raise=follow(p->raise,pulse(.07f,.31f,.395f,.88f,tap),58,dt);
    p->grab=follow(p->grab,hold?1:0,17,dt);
    p->front=sn((wave-.22f)*TAU*3.14f)*pulse(.11f,.24f,.63f,.8f,wave);
    p->recoil=-pulse(0,.085f,.1f,.22f,tap)+.48f*pulse(.34f,.47f,.52f,.84f,tap);
    p->star=pulse(.19f,.39f,.47f,.88f,tap);
    p->heart=pulse(.005f,.175f,.74f,.99f,love);
    float flight=sat((hop-.21f)/.54f);
    p->jump=4*flight*(1-flight);
    p->crouch=pulse(0,.135f,.14f,.25f,hop)+.82f*pulse(.71f,.81f,.83f,1,hop);
    p->rollPhase=rollProgress(roll);
    p->spin=TAU*p->rollPhase*(action->reverse?1.f:-1.f);
    p->tuck=pulse(.0f,.19f,.805f,1,roll);
    p->paddle=sn(TAU*4.8f*(roll-.32f))*pulse(.30f,.42f,.59f,.71f,roll);
    p->breath=sn(t*2.5f)+.18f*sn(t*5);
    p->tail=.68f*sn(t*1.8f-.6f)+.30f*sn(t*3.1f+.4f)+.18f*sn(TAU*p->cycle-.9f)*p->walk;
    float phase1=t/3.84f;phase1=(phase1-(int)phase1)*3.84f;
    float phase2=t/6.1f;phase2=(phase2-(int)phase2)*6.1f;
    float blink=pulse(1.12f,1.198f,1.235f,1.35f,phase1)*(1-.93f*p->walk);
    float ear=pulse(2.1f,2.2f,2.24f,2.45f,phase2)-.36f*pulse(2.32f,2.46f,2.5f,2.7f,phase2);
    p->ear=-.26f*ear+.042f*sn(t*3.6f)+.09f*sn(p->cycle*TAU-1)*p->walk-.22f*p->crouch;
    float slow=high(ss(.05f,.76f,p->yawn),ss(.05f,.88f,p->stretch));
    slow=high(slow,p->knead*pulse(.23f,.44f,.69f,.96f,knead));
    float wink=pulse(.16f,.24f,.64f,.77f,roll);
    p->blink=high(slow,high(blink,high(wink,p->crouch*.94f)));
    p->smile=high(.71f*p->wave,high(.6f*p->jump,high(p->heart,.89f*p->tuck)));
    p->smile=high(p->smile,.49f*p->knead);
    p->ear+=.14f*p->peek-.25f*p->yawn-.23f*p->stretch;
    p->tail+=.2f*p->front+.3f*p->heart*sn(love*TAU*2);
    float lean=sn(t*2)*.014f+restless*.195f*p->side+p->lean*.07f*p->side;
    lean+=p->wave*.20f*p->side+p->heart*.16f*sn(love*TAU*1.6f)-.12f*p->raise*p->side;
    lean+=p->peek*.41f*sn(peek*TAU+.12f)+.073f*(p->pressR-p->pressL);
    lean+=.062f*p->front-.095f*p->yawn;
    p->tilt=follow(p->tilt,lean,12,dt);
}
/* Horizontal and vertical screen travel are the projection of x and z on
   a tilted ground plane. Always turn on the shorter arc, including at +/-pi. */

static float course(float x,float z){
    float u=F(x),v=F(z),m=low(u,v)/high(.00001f,high(u,v));
    float th=m*(PI*.25f+(1-m)*(.2447f+.0663f*m));
    if(u>v)th=PI*.5f-th;
    if(z<0)th=PI-th;
    return x<0?-th:th;
}
static float steer(float angle,float desired,float *rate,float response,float maxRate,float dt){
    float turn=wrap(desired-angle);
    if(F(turn)>3.01f&&*rate*turn<0&&F(*rate)>1)turn+=turn<0?TAU:-TAU;
    float change=spring(0,turn,rate,response,dt);
    *rate=limit(*rate,-maxRate,maxRate);
    return wrap(angle+limit(change,-dt*maxRate,dt*maxRate));
}
static float norm(float x,float y){return root(x*x+y*y);}
static JOB void advance(Pet *p,Options cfg,Point pt,Rect work,int box,int dpi,U64 now){
    Pose *q=&p->pose;
    int pad=box/2;
    if(!p->initialized){
        p->initialized=1;p->mouse=pt;p->last=p->active=now;
        p->facing=pt.x>=(work.l+work.r)/2?1:-1;
        p->x=(float)clamp(pt.x-p->facing*(int)(box*.45f),work.l+pad,work.r-pad);
        p->y=(float)clamp(pt.y+(int)(box*.16f),work.t+pad,work.b-pad);
        p->vx=p->vy=p->headRate=p->bodyRate=p->throttle=p->restGap=p->alert=0;p->running=p->makeRoom=0;
        q->walk=q->stand=q->gallop=q->sleep=q->groom=0;
        q->tailSide=p->tailGoal=(float)p->facing;q->yaw=.34f*p->facing;q->headYaw=.38f*p->facing;
        p->moveYaw=q->yaw;
    }
    /* Bound the actual viewport as well as its target, including odd widths.
       Covers a shrinking work area, DPI transitions and panel docking. */
    int other=box-pad;
    float left=(float)(work.l+pad),right=(float)(work.r-other);
    float top=(float)(work.t+pad),bottom=(float)(work.b-other);
    float safeX=limit(p->x,left,right),safeY=limit(p->y,top,bottom);
    if(safeX!=p->x){p->x=safeX;p->vx=0;}
    if(safeY!=p->y){p->y=safeY;p->vy=0;}
    U64 elapsed=now-p->last;p->last=now;
    float dt=low(65.f,(float)elapsed)*.001f;
    if(pt.x!=p->mouse.x||pt.y!=p->mouse.y){
        observeShake(p,pt,now,dpi);
        p->active=now;p->mouse=pt;
    }
    int held=p->left&&((now-p->pressed>125&&mag(pt.x-p->press.x)+mag(pt.y-p->press.y)>5)||now-p->pressed>395);
    if(held||(performing(&p->action,now)&&p->action.pose==ROLL))p->active=now;
    float idle=(float)(now-p->active)*.001f;
    if(idle<.2f&&p->wasIdle){p->wasIdle=0;p->idleIndex++;}
    if(idle>4.96f)p->wasIdle=1;
    continueRoll(&p->action,now);
    int rolling=p->action.pose==ROLL&&performing(&p->action,now);
    if(!rolling)q->rollDir=0;
    if(rolling){
        /* Move on the desktop ground plane. The rotation never lifts the
           window around a screen-space pivot. Keep clear of the work edges. */
        float age=(float)(now-p->action.start)*.0005f;
        float before=p->rollStart==p->action.start?q->rollPhase:0;
        float step=rollProgress(age)-before;
        p->rollStart=p->action.start;
        float direction=p->action.reverse?-1.f:1.f;
        if(!q->rollDir)q->rollDir=sn(q->yaw)<0?-1.f:1.f;
        p->x=limit(p->x+step*direction*q->rollDir*.089f*box,left,right);
        p->y=limit(p->y-step*direction*.247f*box,top,bottom);
        p->vx=p->vy=0;p->running=0;
    }
    float ux=pt.x-p->x,uy=pt.y-p->y,range=norm(ux,uy);
    int side=p->facing;
    if(F(ux)>.114f*box)side=ux<0?-1:1;
    if(pt.x-work.l<.97f*box)side=-1;
    if(work.r-pt.x<.97f*box)side=1;
    p->facing=side;
    if(q->raise<.05f&&q->wave<.05f&&q->groom<.05f)q->side=side;
    q->sleep=follow(q->sleep,ss(9.45f,10.94f,idle),idle<2?14:8,dt);
    q->groom=follow(q->groom,pulse(5.25f,5.62f,7.18f,7.63f,idle),12,dt);
    q->lick=q->groom*(.5f-.5f*cs(10.3f*(idle-5.48f)));
    float interest=pulse(.33f,.88f,1.35f,1.99f,idle)+.84f*pulse(3.43f,3.91f,4.29f,5.18f,idle);
    q->focus=follow(q->focus,1-ss(3,5.35f,idle),9,dt);
    q->lean=follow(q->lean,limit(.56f*interest+q->raise,0,1),11,dt);
    float rest=ss(1.57f,2.38f,idle);
    p->restGap=follow(p->restGap,rest,9,dt);
    float radius=box*mix(.356f,.265f,q->grab);
    float residual=high(0,range-radius)/high(range,.01f);
    float tx=p->x+residual*ux,ty=p->y+residual*uy;
    /* Make room for a resting pointer. No side switch when it passes across us. */
    if(idle<.3f)p->makeRoom=0;
    else if(range<box*.265f)p->makeRoom=1;
    float near=ss(.30f,.85f,idle)*p->makeRoom;
    float stepBack=high(rest,near);
    float standoff=(.44f+.395f*p->restGap)*box;
    float targetY=pt.y+box*(.16f-.39f*ss(work.b-.96f*box,work.b-.50f*box,(float)pt.y));
    tx=mix(tx,pt.x-side*standoff,stepBack);
    ty=mix(ty,targetY,stepBack);
    float dx=limit(tx,left,right)-p->x;
    float dy=limit(ty,top,bottom)-p->y;
    float dist=norm(dx,dy);
    if(dist>(held?.036f:stepBack>.01f?.038f:.167f)*box)p->running=1;
    if(dist<.8f&&norm(p->vx,p->vy)<box*.29f)p->running=0;
    if(rolling)p->running=0;
    if(!p->running){dx=dy=dist=0;}
    int reverse=stepBack>0&&dx*side<0;
    if(dist>high(1.5f,.019f*box)){
        float target=course(dx,dy/.5055f);
        if(reverse)target=side*1.07f;
        p->moveYaw=target;
    }
    float align=cs(wrap(p->moveYaw-q->yaw));
    float oldX=p->x,oldY=p->y;
    float track=cfg.speed==0?7.6f:cfg.speed==1?12.4f:17.9f;
    float vMax=(cfg.speed==0?3.3f:cfg.speed==1?6.5f:10.5f)*high((float)box,86*dpi/96.f);
    if(held){track*=1.25f;vMax*=1.31f;}
    float speed=low(track*dist*.88f,vMax);
    if(stepBack>.2f)speed=low(speed,box*1.47f);
    speed*=mix(.048f,1,ss(-.5f,.84f,align))*(1-.98f*q->sleep);
    float factor=dist>.001f?speed/dist:0;
    p->vx=follow(p->vx,dx*factor,track*2.1f,dt);
    p->vy=follow(p->vy,dy*factor,track*2.1f,dt);
    float sx=p->vx*dt,sy=p->vy*dt;
    if(!p->running||(sx*dx+sy*dy>dist*dist&&dist<box*.27f)){
        sx=dx;sy=dy;p->vx=p->vy=0;
    }
    p->x=limit(p->x+sx,left,right);p->y=limit(p->y+sy,top,bottom);
    if((p->x<=left&&p->vx<0)||(p->x>=right&&p->vx>0))p->vx=0;
    if((p->y<=top&&p->vy<0)||(p->y>=bottom&&p->vy>0))p->vy=0;
    float delta=norm(p->x-oldX,(p->y-oldY)/.5055f);
    float pace=dt>.0001f?delta*244/(box*dt):0;
    float weight=ss(5,66,pace);
    q->walk=follow(q->walk,weight,weight>q->walk?23:14,dt);
    p->alert=follow(p->alert,(float)p->running,p->running?18:8,dt);
    q->stand=follow(q->stand,high(p->alert,q->walk),p->running?16:8,dt);
    p->throttle=follow(p->throttle,ss(190,530,pace),10,dt);
    q->gallop=follow(q->gallop,p->throttle,15,dt);
    float stride=mix(73,158,q->gallop);
    float freq=low(pace/stride,4.65f);
    q->cycle+=(reverse?-1:1)*freq*dt;
    if(q->cycle<0)q->cycle+=1;
    if(q->cycle>=1)q->cycle-=1;
    float lookX=limit(ux/(.425f*box),-1,1),up=limit(-uy/(.36f*box),-1,1);
    float travel=ss(.12f,.88f,p->alert);
    float sit=.45f*lookX;
    float body=wrap(sit+wrap(p->moveYaw-sit)*travel);
    body=wrap(body+wrap(.09f-body)*q->sleep);
    /* A gaze shift precedes the neck, shoulders and finally the hips. */
    float face=lookX*mix(.10f,.57f,q->focus)+.065f*sn(q->time*2.2f)*(1-q->focus);
    float aim=wrap(p->moveYaw-.295f*sn(p->moveYaw));
    float head=wrap(face+wrap(aim-face)*ss(.02f,.69f,p->alert));
    head=wrap(head+wrap(-.08f-head)*q->sleep);
    head=mix(head,.42f*side,q->groom);
    if(rolling){
        float release=ss(1610,2000,(float)(now-p->action.start));
        float baseYaw=q->rollDir*1.25f;
        body=wrap(baseYaw+wrap(body-baseYaw)*release);
        head=mix(.66f*q->rollDir,head,release);
    }
    q->yaw=steer(q->yaw,body,&p->bodyRate,16,13.4f,dt);
    q->headYaw=steer(q->headYaw,head,&p->headRate,24,16.7f,dt);
    q->headYaw=wrap(q->yaw+limit(wrap(q->headYaw-q->yaw),-1.09f,1.09f));
    q->bank=follow(q->bank,limit(p->bodyRate*.14f,-1,1)*q->stand,11,dt);
    q->turn=follow(q->turn,q->bank,7,dt);
    q->pointerX=limit((pt.x-p->x)*244/box,-135,135);
    q->pointerY=limit(56.608f-(pt.y-p->y)*244/box,-18,144);
    q->gaze=follow(q->gaze,limit(lookX*q->focus*(1-.83f*travel)+p->headRate*.074f,-1,1),30,dt);
    q->look=spring(q->look,up*q->focus*(1-.94f*travel)-.09f*q->groom,&p->lookRate,19,dt);
    if(q->stand>.69f)p->tailGoal=(float)side;
    q->tailSide=follow(q->tailSide,p->tailGoal,8.2f,dt);
    animate(q,&p->action,now,dt,held&&!rolling,interest*(1-q->stand),idle,p->idleIndex);
}
static void demoPose(Pose *p,const Action *a,U64 now,float dt){
    p->side=1;p->tailSide=1;p->rollDir=1;p->pointerX=77;p->pointerY=59;
    animate(p,a,now,dt,0,.32f+.57f*sn(p->time*2),0,0);
    p->yaw=.17f+.13f*sn(p->time*1.6f);
    p->headYaw=.16f*sn(p->time*1.6f+.67f);

    p->gaze=.33f*sn(p->time*1.6f+.87f);
    p->look=.13f*cs(p->time*1.7f);
}
