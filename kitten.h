#pragma once
#include "paint.h"
static JOB void earModel(Space h,int side,float twitch){
    float s=(float)side;
    Space e=ry(rz(shift(h,v(24*skin.breadth*s,18,-3)),s*(-skin.flare+twitch)),s*.23f);
    U32 edge=earColor(side),seed=129;
    float rise=32*skin.ear,w=18.1f*(1-.15f*(skin.ear-1));
    for(int i=0;i<=25;i++){
        float u=i/25.f,tip=u*u;
        float x=1.7f*s*tip,wide=w*(1-.86f*u),deep0=11.4f-9.1f*u;
        V shade=blend(rgb(edge),deep,.23f+.57f*u);
        U32 col=pixel(shade);
        ell(e,v(x,rise*u,-4*tip),v(wide,7-4.45f*u,deep0),FUR,col);
        if(i>2&&i<23){
            V red=blend(rgb(0xffc7b8),rgb(0xc86d74),.15f+.80f*u);
            ell(e,v(x-s*1.2f,rise*.96f*u,deep0*.73f-4*tip),v(wide*.70f,4.f-2.26f*u,5.3f-4.29f*u),EAR,pixel(red));
        }
        for(int j=0;j<4;j++){
            float sign=j%2?1.f:-1.f,r=noise(&seed),v0=noise(&seed);
            V a=v(x+sign*wide*.92f,rise*u,deep0*.2f-4*tip);
            hair(pos(e,a),pos(e,add(a,v(sign*(.5f+r),1+v0*3,0))),.63f,col);
            if(i>4&&i<19){
                a=v(x+sign*wide*.67f,rise*.96f*u,deep0*.88f-4*tip+2);
                V b=add(a,v(-sign*(2+r*4),1+v0*5*skin.ruff,1+r*2));
                hair(pos(e,a),pos(e,b),.69f,pixel(blend(rgb(edge),rgb(0xfff1d8),r*.81f)));
            }
        }
    }
    if(coatIndex==MAINE)for(int j=0;j<31;j++){
        float f=noise(&seed),l=noise(&seed);
        hair(pos(e,v(1*s+f*3-1,rise-2,-3)),pos(e,v((1+7*f)*s,rise+2+7*l,-3)),.91f,skin.deep);
    }
}
static JOB void eye(Space h,int s,float closed,float happy,float gaze,float up,float focus){
    float x=16.42f*skin.breadth;
    Space e=rx(ry(shift(h,v(s*x,-3.38f,32.25f)),s*.335f),.078f);
    float k=1-closed,m=skin.eyeScale;
    if(k>.103f){
        irisX=.201f*gaze-s*.065f;
        irisY=.164f*up+.022f;
        aperture=.094f*focus;
        ell(e,v(.14f*s,.48f,.53f),v(10.66f*m,10.78f*k*m,4.08f),INK,0x2b1820);
        ell(e,v(0,-.19f,.95f),v(9.91f*m,9.86f*k*m,4.84f),GLASS,0);
        if(k>.24f){
            float spark=ss(.24f,.86f,k);
            ball(e,v(-3.52f,3.23f*k,5.24f),1.94f*spark,SHINE,0xfffffc);
            ball(e,v(-.72f,4.91f*k,5.13f),.82f*spark,SHINE,0xffffff);
            ball(e,v(3.82f,-3.71f*k,5.13f),.90f*spark,SHINE,0xfffaff);
            ell(e,v(1.3f,-7.22f*k,4.14f),v(2.34f,.45f*k,.49f),SHINE,pixel(blend(rgb(skin.eye),v(255,255,255),.64f)));
        }
    }
    if(closed>.38f){
        float curve=4.3f*(happy*2-1);
        cord(e,v(-8.2f,0,3.26f),v(-5,curve,5),v(4,curve,5),v(8.2f,.69f,3.35f),1.21f*ss(.38f,.88f,closed),10,INK,0x341f26);
    }
}
static JOB void whiskers(Space h,float s,float flutter){
    for(int j=0;j<3;j++){
        V a=v(s*10,-13-j*2,39.25f);
        V b=v(s*22,-10-j*.3f,42.5f);
        V c=v(s*42,-7-j*4,40);
        V d=v(s*(57-2*j),-11-9*j+2*flutter,33-5*j);
        V last=pos(h,a);
        for(int k=1;k<=10;k++){
            V tip=pos(h,bezier(a,b,c,d,k/10.f));
            hair(last,tip,.49f-.027f*k,j==1?0xfffaeb:0xead6c9);
            last=tip;
        }
        ball(h,v(s*(7.41f+1.6f*j),-12.6f-1.42f*j,40.26f-.31f*j),.58f,INK,0xbd8577);
    }
}
static JOB void face(Space h,Pose *p){
    for(int s=-1;s<=1;s+=2)earModel(h,s,p->ear*(s==1?.94f:.36f)-.22f*p->sleep-.13f*p->gallop-.27f*p->tuck);
    V dim=v(43.32f*skin.breadth,36.14f,36*skin.depth);
    ell(h,v(0,0,0),dim,FACE,skin.base);
    groom(h,v(0,0,0),dim,3761,FACE,skin.base,2.71f+1.96f*skin.ruff);
    h=shift(h,v(0,0,32*(skin.depth-1)));
    float happy=high(p->smile,p->groom);
    float open=high(happy*.72f,p->yawn);
    ell(h,v(0,-21,29.8f),v(13.4f,8.9f+2*p->yawn,8.1f),CHEEK,skin.white);
    if(open>.04f){
        ell(h,v(0,-19.45f-1.53f*p->yawn,37.34f),v(4.75f*open,5.5f*open+2.08f*p->yawn,1.61f),INK,0x582435);
        ell(h,v(0,-21+5*p->lick-3.25f*p->yawn,38.77f+p->lick*3),v(3.68f*open,2.62f*open+p->lick*2,1.47f),PINK,0xff8993);
    }
    for(int s=-1;s<=1;s+=2){
        float blink=high(p->blink,high(p->groom*.96f,high(p->sleep,p->heart*.99f)));
        eye(h,s,sat(blink),happy,p->gaze,p->look,p->focus);
        ell(h,v(6*s,-14.2f,34.08f),v(9.75f,7.4f,6.36f),CHEEK,skin.white);
        cord(h,v(0,-16.9f,39.8f),v(1.7f*s,-20.24f,40.2f),v(5*s,-20.13f,39.7f),v(7.8f*s,-18.53f,39.3f),.70f,6,INK,0x583039);
        whiskers(h,s,p->breath+.48f*p->smile);
    }
    bone(h,v(0,-13.7f,40.32f),v(0,-16.95f,39.78f),.69f,.4f,INK,0x532732);
    ell(h,v(0,-12.32f,40.14f),v(3.75f,2.10f,2.28f),PINK,skin.nose);
    ball(h,v(0,-13.68f,40.63f),1.66f,PINK,skin.nose);
    ell(h,v(-.74f,-11.82f,42.16f),v(1.38f,.49f,.46f),SHINE,0xffcabc);
}
static JOB void paw(Space body,V at,float angle,float s,float size){
    Space a=rz(rx(shift(body,at),-angle),s*.11f);
    if(groundRoll<=.001f&&at.y<23&&contactCount<4){
        V g=pos(body,v(at.x,0,at.z));
        contacts[contactCount++]=v(g.x,g.y,88*ss(23,8,at.y)*ss(22,2,g.y+at.z*bearingZ*viewSin-at.x*bearingX*viewSin));
    }
    ell(a,v(0,0,0),v(10.1f*size,8.2f*size,11.6f*size),FUR,toeColor());
    for(int j=-1;j<=1;j++){
        ell(a,v(j*5.1f*size,-.4f,(7.4f-j*j*1.7f)*size),v(4.69f*size,6.92f*size,6.06f*size),FUR,toeColor());
        if(angle>.25f)ball(a,v(j*5.28f,-7.42f,8.1f-1.8f*j*j),2.32f,PINK,skin.pad);
    }
    if(angle>.25f)ell(a,v(0,-8.11f,-1.46f),v(5.12f,1.94f,4.14f),PINK,skin.pad);
}
static JOB void tailModel(Space a,Pose *p,V rump){
    float run=p->stand,sway=p->tail,curl=p->sleep;
    float side=-p->tailSide;
    V start=add(rump,v(0,2,-12));
    V b=v(side*51,3,-54),c=v(side*98,7,6+14*sway),d=v(side*(64+10*sway),16+7*(1+sn(p->time*2.3f)),40+8*sway);
    b=blend(b,add(rump,v(-4*sway,4+6*run,-48)),run);
    c=blend(c,add(rump,v(10*sway-25*p->turn,63-53*p->gallop,-86-8*p->gallop)),run);
    d=blend(d,add(rump,v(25*sway-24*p->turn+17*side,66-36*p->gallop+13*sn(p->time*2.3f)-6*p->turn,-53-22*p->gallop+6*sway)),run);
    b=blend(b,v(side*78,-2,-12),curl);c=blend(c,v(side*66,14,70),curl);d=blend(d,v(side*8,13+p->breath,55),curl);
    float roll=p->tuck,spin=p->spin*(p->rollDir<0?-1:1);
    /* The attached tail trails on the ground. Convert its guide points
       back to local coordinates so the spine cannot wind it up like a fan. */
    Space inv=rz(identity(),-spin);
    float trail=sn(spin-.4f)*14+7*sway;
    b=blend(b,tangent(inv,v(trail-2,-14,-82)),roll);
    c=blend(c,tangent(inv,v(52+trail,-15,-97)),roll);
    d=blend(d,tangent(inv,v(62+trail,-16+4*cs(spin),-57+9*sway)),roll);
    b=blend(b,add(rump,v(0,16,-42)),p->stretch);
    c=blend(c,add(rump,v(15*sway,66,-49)),p->stretch);
    d=blend(d,add(rump,v(15*sway,73,-23)),p->stretch);
    V last=start;
    U32 seed=451;
    for(int i=1;i<=32;i++){
        float u=i/32.f;
        V q=bezier(start,b,c,d,u);
        float width=(8.7f+4.06f*sn(u*PI*.92f)-1.32f*ss(.85f,1,u))*skin.plume;
        float band=barred()?.07f+.72f*ss(-.23f,.61f,sn(u*TAU*4)):.16f+.52f*u;
        if(coatIndex==SIAM)band=.52f+.44f*u;
        if(coatIndex==CALICO)band=ss(.43f,.67f,u);
        V col=blend(blend(base,deep,band),rgb(skin.tip),ss(.84f,1,u)*(coatIndex==DOLL?.17f:coatIndex==SIAM||coatIndex==BENGAL?0:.54f));
        if(coatIndex==CALICO)col=blend(rgb(skin.tip),deep,band);
        V dir=unit(sub(q,last));
        tailTangent=tangent(a,dir);
        tailTaper=i==32?0:.97f;
        ball(a,q,width,TAIL,pixel(col));
        V right=unit(cross(dir,F(dir.y)>.92f?v(0,0,1):v(0,1,0)));
        V normal=cross(right,dir);
        for(int j=0;j<31;j++){
            float k=noise(&seed),n=noise(&seed),theta=k*TAU;
            V r=add(mul(right,cs(theta)),mul(normal,sn(theta)));
            V at=add(blend(last,q,n),mul(r,width-.9f));
            V end=add(add(at,mul(r,(1+k+2*n)*(1-.7f*u*u))),mul(dir,(2+6*k)*skin.plume));
            V c0=material(FUR,tangent(a,r),r,col,at.y);
            hair(pos(a,at),pos(a,end),.89f,pixel(mul(c0,.89f+.24f*noise(&seed))));
        }
        last=q;
    }
}
#include "feet.h"
/* Upright poses and belly rolls share the same skeleton. At full tuck the
   local Z axis runs along the spine, with Y from belly to back. */
static JOB void model(Pose *p,int avatar){
    if(avatar){Space h=rz(identity(),.055f);face(h,p);return;}
    float curl=p->tuck,walk=p->walk,run=p->stand,g=p->gallop,sleep=p->sleep*(1-curl);
    float st=p->stretch*(1-curl),km=p->knead,peek=p->peek;
    float step=p->cycle*TAU,dir=p->rollDir<0?-1.f:1.f;
    float spin=p->spin*dir;
    walk*=(1-sleep)*(1-curl);run*=(1-sleep)*(1-curl);
    float bounce=walk*mix(-2.15f*cs(2*step-.91f),-4.1f*cs(2*step-1.71f),g);
    float spine=walk*g*sn(step+.53f);
    float lowBody=-12*p->crouch-3*p->raise-3*p->lean+3*p->recoil-5*km+3*peek;
    float bodyTurn=p->yaw+wrap(dir*1.25f-p->yaw)*curl;
    bodyTurn+=wrap(.68f*p->side-bodyTurn)*st;
    const float angle=.53f;
    viewSin=sn(angle);bearingX=sn(bodyTurn);bearingZ=cs(bodyTurn);spread=run+curl;
    groundRoll=curl;
    Space world=rx(identity(),angle);
    float support=29.9f*skin.bulk+1.24f*sq(sn(spin));
    Space b=ry(world,bodyTurn);
    b=shift(b,v(0,curl*support+22*p->jump,run*(6+5*g)-7*curl));
    b=rz(b,spin);
    V rump=v(-21*sleep*p->tailSide+walk*2*cs(step-.4f),mix(29,59,run)+bounce*.72f+4*spine+lowBody*.72f-3*sleep,-17-14*run-4*spine);
    V neck=v(9*p->raise*p->side+4*p->bank+walk*2*sn(step),65-3*run+p->breath+bounce-3*spine+lowBody-35*sleep,9+17*run+4*spine+5*p->lean+7*p->raise);
    V center=v(0,103+p->breath*1.3f-19*run+bounce*.58f-2.2f*spine+lowBody-64*sleep,13+30*run+3*spine+8*sleep+10*p->lean);
    center.x+=14*sleep*p->tailSide+p->tilt*9+p->raise*p->side*8+walk*sn(step+.4f)*1.46f+p->bank*7;
    center.y-=p->groom*(13+4*p->lick)+km*(5+2*cs(14*p->time));
    center.z+=km*6+peek*4;
    rump=blend(rump,v(0,51,-32),st);
    neck=blend(neck,v(0,25,14),st);
    center=blend(center,v(0,43+p->breath,46),st);
    rump=blend(rump,v(1.8f*sn(spin),0,-34),curl);
    neck=blend(neck,v(-1.6f*sn(spin),1+p->breath,13),curl);
    center=blend(center,v(-4*sn(spin),5,53+2*cs(spin)),curl);
    /* At the side and on the back, rest the cheek on the floor and let
       the ears fold. Up is the floor normal expressed in the spine frame. */
    V up=v(sn(spin),cs(spin),0);
    float target=40+3*sq(sn(spin))+6*high(0,-cs(spin));
    center=add(center,mul(up,curl*(target-support-5*up.y+4*sq(up.x))));
    float pitch=-angle-.25f*p->look+.27f*run+.043f*walk*cs(step)+sleep*.49f+p->groom*.77f+.07f*p->lean;
    pitch+=.29f*km-.33f*p->yawn+.13f*p->crouch-.16f*peek-.085f*p->jump;
    pitch=mix(pitch,-.17f,st);
    float headTurn=wrap(p->headYaw-bodyTurn);
    headTurn=mix(headTurn,-.25f*p->side,st);
    float yawRig=limit(1.18f*b.x.z,-1.06f,1.06f);
    headTurn=mix(headTurn,yawRig,curl);
    pitch=mix(pitch,-1.04f*b.y.z+.035f*p->paddle,curl);
    float tilt=mix(p->tilt+.16f*sleep*p->tailSide-p->bank*.09f,-.21f*sn(spin)+.053f*p->paddle,curl);
    Space h=rz(rx(ry(shift(b,center),headTurn),pitch),tilt);
    if(curl>.001f){
        V pts[3]={pos(b,rump),pos(b,neck),h.o};
        for(int i=0;i<3;i++){
            V f=sub(pts[i],mul(world.y,dot(pts[i],world.y)));
            contacts[contactCount++]=v(f.x,f.y,curl*(i==2?75:88));
        }
    }
    /* Render the nearest large opaque feature first, for early depth rejection. */
    face(h,p);
    V haunch=v(29.5f*skin.bulk,27.4f*skin.bulk,30.5f);
    ell(b,rump,haunch,PELT,skin.body);
    groom(b,rump,haunch,977,PELT,skin.body,3.7f);
    float back=mix(-.93f,-.03f,run)+sleep*.80f;
    back=mix(back,.51f,st);
    Space trunk=rx(shift(b,blend(rump,neck,.5f)),back*(1-curl));
    V girth=v(27.3f*skin.bulk,24.8f*skin.bulk+2*curl,45+run*9+4*st);
    ell(trunk,v(0,0,0),girth,PELT,skin.body);
    groom(trunk,v(0,0,0),girth,1461,PELT,skin.body,3.9f);
    ell(b,neck,v(26*skin.bulk,24,26),FUR,skin.body);
    feet(b,p,rump,neck,-1);feet(b,p,rump,neck,1);
    V bib=add(neck,v(0,-10+sleep*6-6*curl,13-15*curl));
    V dims=v(21.8f*skin.bulk+skin.ruff,24-10*sleep-10*curl+skin.ruff,17.6f+11*curl);
    ell(b,bib,dims,FUR,chestColor());
    groom(b,bib,dims,1345,FUR,chestColor(),4.2f+skin.ruff);
    tailModel(b,p,rump);confetti(p);
    if(sleep>.14f){
        for(int i=0;i<2;i++){
            float u=phase(.5f*i+p->time*.42f);
            float z=ss(.14f,.96f,sleep)*pulse(0,.23f,.72f,1,u)*(.64f+.36f*u);
            if(z<.06f)continue;
            Space icon=rz(shift(identity(),v(-47-18*u,83+52*u,80)),-.23f+.16f*u);
            V a=v(-6*z,7*z,0),bb=v(6*z,7*z,0),c=v(-6*z,-7*z,0),d=v(7*z,-7*z,0);
            for(int j=0;j<2;j++){
                float radius=(j==0?3.05f:1.75f)*z;
                U32 tint=j==0?0xfffaff:0x504463;
                Space piece=shift(icon,v(0,0,3.f*j));
                bone(piece,a,bb,radius,radius,PAINT,tint);
                bone(piece,bb,c,radius,radius,PAINT,tint);
                bone(piece,c,d,radius,radius,PAINT,tint);
            }
        }
    }
}
/* Cap supersampling cost at high DPI. Resample premultiplied pixels, never straight
   colour, so a moving silhouette stays clean over both black and white surfaces. */
static U32 workPixels[GRID*GRID];
static U32 shadeMix(U32 a,U32 b,U32 k){
    const U32 mask=0x00ff00ff;
    U32 rb=(((a&mask)*(256-k)+(b&mask)*k+0x800080)>>8)&mask;
    return rb|((((a>>8)&mask)*(256-k)+((b>>8)&mask)*k+0x800080)&0xff00ff00);
}
static void finish(Surface dst,int n,float lift){
    if(n==dst.w*2||n==dst.w){resolve(dst,n/dst.w,lift);return;}
    Surface full={n,n,workPixels};
    resolve(full,1,lift);
    int scale=(n<<16)/dst.w;
    for(int y=0;y<dst.h;y++){
        int sy=clamp((y*scale+scale/2-32768)>>8,0,256*(n-1)-1);
        U32 *a=workPixels+(sy>>8)*n,*b=a+n;
        for(int x=0;x<dst.w;x++){
            int sx=clamp((x*scale+scale/2-32768)>>8,0,256*(n-1)-1);
            int j=sx>>8;
            dst.bits[y*dst.w+x]=shadeMix(shadeMix(a[j],a[j+1],sx&255),shadeMix(b[j],b[j+1],sx&255),sy&255);
        }
    }
}
static void drawKitten(Surface dst,int coat,Pose *p,int avatar,float x,float y){
    /* Reserve full 2x2 coverage for the four standard sizes. At high
       DPI reduce the oversampling ratio without upscaling the output. */
    int n=avatar?dst.w*2:min(2*dst.w,424+max(0,dst.w-212)*3/8);
    startView(n,avatar?144:244,avatar?.607f:.732f,coat);
    originX+=x*n/dst.w;ground+=y*n/dst.w;
    model(p,avatar);finish(dst,n,avatar?1:p->jump);
}
static void render(Surface dst,int coat,Pose *p,int avatar){
    drawKitten(dst,coat,p,avatar,0,0);
}
