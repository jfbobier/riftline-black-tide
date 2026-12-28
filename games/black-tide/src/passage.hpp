// SPDX-License-Identifier: MIT
#pragma once
// Included inside namespace places. All solid foreground pieces use Plan
// dimensions so the collision and sight tests match the visible lane edges.
#include "interiors.hpp"
#include "skywalk.hpp"
void passage(Mesh &m,const Game &g){
    bool neon=g.act()==1,hull=g.act()==2;
    M strip=neon?(g.mission()%2?mint:aqua):hull?skyLamp:arc;
    M second=neon?rose:hull?red:tangerine;
    M wall=hull?iron:neon?basalt:concrete;
    M floor(neon?0x475265:hull?0x77818a:0x5e6671,Deck);
    M paint(neon?0xc33f64:hull?0x872925:0xc67825,Paint);
    Rng r{19355u+23u*g.index};
    m.f={};
    // Skybridge, two-way service yard and objective bay.
    auto deck=[&](float nearD,float farD,float span,int count){
        float mid=-(nearD+farD)*.5f;
        m.box({0,-.39f,mid},{span*2+.36f,.61f,farD-nearD},basalt);
        int rows=int((farD-nearD)/1.47f)+1;
        float dz=(farD-nearD)/rows,dx=span*2/count;
        for(int i=0;i<count;i++)for(int j=0;j<rows;j++){
            V p={dx*(i+.5f)-span,-.048f,-nearD-dz*(j+.5f)};
            m.box(p,{dx-.014f,.093f,dz-.014f},floor.scaled(r.range(.79f,1.12f)));
            if((i+j)%4==0)m.box(p+V{dx*.32f,.049f,dz*.43f},{.22f,.009f,.04f},black);
        }
        for(float s:{-1.f,1.f}){
            float x=(span-.48f)*s;
            m.box({x,.003f,mid},{.158f,.015f,farD-nearD},black);
            m.box({x-s*.24f,.008f,mid},{.042f,.009f,farD-nearD},ivory);
            for(int j=0;j<rows;j++){
                m.box({x,.016f,-nearD-dz*(j+.5f)},{.054f,.017f,dz*.61f},j%3?zinc:s<0?strip:second);
            }
        }
    };
    deck(14.68f,20.51f,3.89f,6);deck(20.51f,g.plan.first,9.03f,13);
    float bay=g.plan.bay,gate=g.plan.gate;
    deck(bay,bay+2.07f,9.03f,13);deck(bay+2.07f,gate+.06f,6.97f,10);
    architecture(m,g);
    if(g.plan.sky){
        deck(g.plan.first,bay,g.plan.half,14);
        skywalk(m,g);
    }
    if(g.slot()!=0)linkHall(m,-10,g.index+1,strip);
    if(g.slot()!=4)linkHall(m,gate,g.index+2,strip);
    // Bridge threshold overlaps the last row of the original deck slightly below grade.
    m.box({0,-.11f,-14.44f},{7.49f,.204f,.96f},iron);
    for(auto &b:g.plan.walls){
        if(b.type>=route::Building&&b.type!=route::Shutter)continue;
        V p=b.p;float x=p.x,z=p.z,w=b.w,h=b.h,d=b.d,s=x>0?1.f:-1.f;
        m.f=Frame{p};
        if(b.type==route::Shutter){
            shutter(m,-z,0,red);
        }else if(b.type==route::Freight){
            // Retain the footprint and sight barrier. Break up stacked cover
            // with an enamel rack and two straps around the scanned cargo.
            m.box({0,.072f,0},{w,.144f,d},basalt);
            if(!hull){
                if(g.act()==0&&z> -14.f&&h<1.5f)continue;
                for(float k:{-1.f,1.f}){
                    m.box({k*(w*.5f-.037f),h*.5f,0},{.072f,h,d},iron);
                    float strap=k*w*.263f;
                    for(float t:{1.f,-1.f})
                        m.box({strap,h*.5f,t*(d*.5f+.013f)},{.049f,h,.029f},k<0?black:paint);
                    m.box({strap,h+.027f,0},{.049f,.031f,d+.048f},black);
                }
                m.box({0,h-.037f,0},{w,.083f,d},basalt);
                m.box({0,h-.108f,d*.5f+.018f},{w*.232f,.037f,.041f},strip);
                continue;
            }
            for(int j=0;j<(h>1.5f?2:1);j++){
                float y=.55f+1.04f*j;
                for(float k:{-1.f,1.f}){
                    m.box({k*w*.432f,y,0},{.089f,1.01f,d+.018f},iron);
                    m.box({k*w*.432f,y+.191f,d*.51f},{.09f,.181f,.032f},paint);
                }
                m.box({0,y+.49f,0},{w,.091f,d},iron);
            }
        }else if(b.type==route::Rail){
            m.box({0,.33f,0},{w,.66f,d},iron);
            m.box({0,.96f,0},{.17f,.135f,d},paint);
            m.box({-s*.341f,.519f,0},{.045f,.045f,d-.14f},strip);
            for(int j=-2;j<=2;j++)m.box({0,.76f,j*1.46f},{.16f,.58f,.15f},zinc);
        }else if(b.type==route::Edge){
            if(z>-14.f)continue;
            m.f=Frame{p}.rotateY(-s*pi*.5f);
            if(neon){
                m.box({0,-.106f,-.22f},{8.69f,.21f,1.67f},iron);
                m.box({0,h*.5f,-.83f},{d,h,.24f},wall);
                m.box({0,h*.5f+1.48f,-.04f},{d,h-2.96f,w-.08f},wall);
                for(float t:{-1.f,1.f})m.box({t*(d+8.47f)*.25f,1.5f,-.04f},{(d-8.47f)*.5f,3,w-.08f},wall);
                m.box({0,.086f,-.17f},{8.56f,.175f,1.14f},basalt);
                m.box({0,2.94f,.24f},{8.67f,.18f,.6f},iron);
                m.box({0,2.848f,.5f},{7.94f,.029f,.082f},s<0?strip:second);
            }else m.box({0,h*.5f,-.04f},{d,h,w-.08f},wall);
            int count=max(3,int(d/3.98f));
            for(int i=0;i<count;i++){
                float u=(i+.5f)*d/count-d*.5f;
                if(neon&&fabsf(u)<4.28f+d/count*.5f)continue;
                if(hull&&(g.index+i+int(s>0))%2==0){
                    m.box({u,1.73f,.22f},{3.17f,1.68f,.204f},black);
                    for(float t:{-.83f,.83f})m.box({u,1.73f+t,.367f},{3.22f,.088f,.421f},iron);
                    m.box({u,2.49f,.599f},{2.14f,.045f,.054f},strip);
                    continue;
                }
                m.plate({u,1.88f,.343f},{d/count-.134f,3.38f,.104f},.17f,basalt,.041f);
                m.box({u,1.871f,.404f},{3.24f,2.65f,.042f},black);
                int theme=(i+g.index+int(s>0))%4;
                if(neon){
                    // Metallic rolling shutters and glass service windows.
                    M c=theme==0?tangerine:theme==1?mint:theme==2?rose:orchid;
                    m.box({u,1.72f,.444f},{3.19f,2.29f,.048f},theme%2?M(0x194767,Glass):zinc);
                    for(int j=0;j<14;j++)m.box({u,.72f+.154f*j,.48f},{3.18f,.036f,.046f},j==12?c:iron);
                    m.box({u,.557f,.487f},{3.29f,.12f,.23f},iron);
                    for(float k:{-1.f,1.f})m.box({u+k*1.64f,1.89f,.481f},{.046f,2.56f,.047f},c.scaled(.38f));
                }else{
                    m.plate({u,1.93f,.403f},{3.01f,2.04f,.15f},.23f,iron,.053f);
                    for(int j=0;j<5;j++)m.box({u-.59f,1.28f+j*.234f,.49f},{1.21f,.157f,.052f},black);
                    m.box({u+.79f,1.85f,.478f},{.93f,1.65f,.06f},paint);
                    m.box({u,3.07f,.46f},{2.63f,.073f,.063f},i%2?strip:skyLamp);
                }
                m.box({u-d/count*.5f,.99f,.42f},{.112f,2,.21f},iron);
                m.tube({u+1.83f,0,.31f},{u+1.83f,h+.72f,.44f},.098f,zinc,8);
                m.cable({u-1.91f,h+.29f,.51f},{u+1.91f,h+.23f,.43f},r.range(.26f,.75f),.026f,black);
            }
            m.box({0,h,.1f},{d,.181f,1.32f},iron);
            m.box({0,h+.86f,.41f},{d,.041f,.057f},zinc);
            for(int i=-7;i<=7;i++)m.box({i*d/15,h+.48f,.41f},{.041f,.83f,.041f},iron);
        }else if(b.type==route::Back&&z<0){
            m.box({0,2.42f,0},{w,4.84f,d},iron);
            for(float k:{-1.f,1.f}){
                m.plate({k*4.41f,2.11f,.41f},{4.54f,4.04f,.29f},.413f,wall,.07f);
                m.box({k*2.04f,2.2f,.59f},{.203f,4.46f,.41f},zinc);
                m.box({k*3.16f,1.5f,.61f},{1.23f,2.74f,.08f},paint);
            }
            m.box({0,1.91f,.43f},{3.94f,3.79f,.16f},black);
            for(int j=0;j<15;j++)m.box({0,.126f+j*.238f,.548f},{3.89f,.211f,.153f},basalt);
            sign(m,{0,4.19f,.581f},g.slot()==4?"EXTRACT":"ACCESS",.417f,strip);
        }else if(b.type==route::Back){
            m.box({0,1.27f,0},{w,2.54f,d},wall);
            m.f=Frame{p}.rotateY(pi);
            m.box({0,2.49f,.2f},{6.97f,.067f,.062f},second);
        }else{
            m.box({0,h*.5f,0},{w,h,d},wall);
            for(int j=0;j<4;j++){
                m.f=Frame{p}.rotateY(j*pi*.5f);
                float a=j%2?d:w,t=(j%2?w:d)*.5f;
                m.box({0,h*.118f,t},{a,.188f,.087f},iron);
                m.box({0,h-.13f,t},{a,.166f,.068f},paint);
                m.box({0,h-.127f,t+.04f},{min(1.49f,a*.67f),.041f,.031f},j%2?strip:second);
                if(h>2&&a>2.4f){
                    float width=min(3.44f,a-.32f);
                    m.plate({0,1.24f,t+.033f},{width,1.66f,.134f},.194f,basalt,.04f);
                    for(int k=0;k<5;k++)m.box({0,.73f+k*.22f,t+.119f},{width-.29f,.13f,.08f},iron);
                }
            }
            if(b.type==route::Room){
                m.f=Frame{p};
                m.box({0,h+.041f,0},{w+.16f,.147f,d+.16f},iron);
                m.box({0,h+.314f,0},{w*.74f,.51f,d*.67f},basalt);
                if(w>=2.4f){
                    m.tube({0,h,0},{0,h+2.91f,0},.059f,zinc,8);
                    m.box({0,h+2.93f,0},{.096f,.12f,.096f},red);
                }
            }
        }
        m.f={};
    }
    // The alarm has a physical control box just outside the bridge rail.
    float s=g.plan.side;
    V panel=g.alarmPoint()+X*(s*.54f);
    m.plate(panel+Y*1.22f,{.33f,1.76f,.67f},.096f,iron,.042f);
    m.f=Frame{panel+Y*1.63f-X*(s*.367f)}.rotateY(-s*.93f);
    m.plate({},{.85f,.72f,.126f},.083f,black,.042f);
    m.text({0,.056f,.081f},"ALARM",.118f,ivory,.121f,true);
    m.f={};
    for(float depth:{21.12f,bay+2.23f,gate-1.9f}){
        if(g.plan.sky&&depth<22)continue;
        float span=depth<22?3.74f:6.48f;
        for(float k:{-1.f,1.f}){
            m.beam({k*span,3.1f,-depth},{k*span*.74f,4.61f,-depth},.32f,.36f,iron);
            m.box({k*span*.63f,4.42f,-depth+.21f},{1.18f,.082f,.041f},strip);
        }
        m.box({0,4.68f,-depth},{span*2+.42f,.453f,.536f},iron);
        if(depth>22&&depth<gate-3&&g.job()==story::Duel)
            sign(m,{0,4.51f,-depth+.41f},"DANGER",.27f,second);
    }
    if(!g.plan.sky)for(int j=0;j<4;j++){
        float z=-26.f-j*6.13f;
        m.cable({-9,9.13f,z},{9,9.73f,z-4.16f},1.08f+.18f*j,.041f,black);
        if(hull||g.mission()==2)m.box({0,8.47f,z},{20,.33f,.48f},basalt);
        if(neon)m.tube({-9,8.17f,z},{9,8.17f,z},.137f,iron,9);
    }
    if(g.plan.gallery){
        for(int j=0;j<5;j++){
            float d=bay+3.51f+j*2.64f;
            m.box({0,5.9f,-d},{13.32f,.3f,2.59f},basalt);
            for(int k:{-1,1}){
                m.box({k*2.11f,5.59f,-d},{3.67f,.098f,.17f},j%2?strip:skyLamp);
                m.box({k*5.61f,5.53f,-d},{.46f,.49f,2.66f},iron);
            }
        }
    }
    if(g.job()==story::Hunt||g.stationJob()){
        V p=g.plan.terminal;
        for(float t:{-1.f,1.f}){
            m.box(p+V{2*t,.012f,0},{.045f,.013f,4.03f},paint);
            m.box(p+V{0,.012f,2*t},{4.03f,.013f,.045f},paint);
        }
    }
}
void wayfinding(Mesh &m,const Game&g){
    if(!g.fighting())return;
    m.f={};
    M cue=g.secured?mint:M(0xffbb49,Lamp,3.19f);
    V p=g.alarmPoint()+X*(g.plan.side*.173f)+Y*1.63f;
    m.f=Frame{p}.rotateY(-g.plan.side*.93f);
    m.box({0,-.132f,.083f},{.65f,.088f,.026f},g.jammed?mint:g.alarmed?red:tangerine);
    m.f={};
    if(g.slot()!=4)shutter(m,g.plan.gate,min(g.door,1-g.seal),g.entered||!g.secured?red:mint);
    if(g.slot()!=0)shutter(m,-3.f,g.entry,mint);
    for(float s:{-1.f,1.f})
        m.box({s*1.89f,1.83f,-g.plan.gate+.24f},{.064f,3.56f,.054f},g.secured?mint:red);
    if(g.remaining>1.26f){
        V base=g.body(),delta=g.bearing;
        V side=cross(delta,Y);
        float reach=min(5.8f,route::range(g.lead,base));
        float offset=fmodf(g.time*1.24f,1.36f);
        for(int i=0;i<4;i++){
            float d=1.34f+offset+i*1.36f;
            if(d>reach)break;
            V k=base+delta*d;
            if(g.plan.sky)k.y=std::lerp(base.y,g.lead.y,sat(d/max(.001f,route::range(g.lead,base))));
            k=g.plan.stand(k);
            k.y+=((g.plan.cell(k)&&g.plan.cell(k)->stair())||g.plan.sky.slope(k))?.195f:.061f;
            float bright=sat((d-1.34f)*2)*sat((reach-d)*1.7f);
            if(bright<.05f)continue;
            for(float s:{-1.f,1.f})
                m.beam(k+side*(.139f*s)-delta*.122f,k,.028f,.021f,cue.scaled(bright*.79f));
        }
    }
    if(!g.secured&&g.onSite&&g.job()!=story::Hunt&&!g.stationJob())return;
    V target=g.destination();
    if(route::range(g.body(),target)<16){
        V a=target+Y*.041f;
        float rad=g.job()==story::Hunt&&!g.secured?2.04f:.79f;
        for(int i=0;i<28;i++){
            float t=i*2*pi/28;
            m.beam(a+V{sinf(t),0,cosf(t)}*rad,a+V{sinf(t+.181f),0,cosf(t+.181f)}*rad,.036f,.023f,cue);
        }
        if(route::range(g.body(),target)>3.55f){
            a.y=g.plan.ground(a)+2.55f+.092f*sinf(g.time*3.5f);
            m.f=facing(a,g.player.head.p-a);
            for(float s:{-1.f,1.f})m.beam({s*.221f,.148f,0},{0,-.069f,0},.044f,.045f,cue);
            m.f={};
        }
    }
}
