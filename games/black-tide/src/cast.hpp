// SPDX-License-Identifier: MIT
#pragma once
#include "game.hpp"
#include "mesh.hpp"
namespace cast {
const M plate(0x465764,Alloy),dark(0x172028,Rubber),trim(0x8e9eab,Alloy),black(0x14171c,Alloy),
    blue(0x52d7ff,Lamp,4),iris(0xff390f,Lamp,10),core(0xffac34,Lamp,12),pink(0xfe4174,Lamp,6),
    brass(0xdf8c32,Alloy),stripe(0xffce62,Paint),light(0xd7e3ec,Paint);
void ring(Mesh&m,V c,float r,float w,M mat,int n=20,float start=0,float arc=2*pi){
    V p=c+V{r*cosf(start),r*sinf(start),0};
    for(int i=1;i<=n;i++){
        float a=start+arc*i/n;V q=c+V{r*cosf(a),r*sinf(a),0};
        m.beam(p,q,w,w,mat);p=q;
    }
}
void boss(Mesh&m,const Game&g,const Drone&d){
    bool voss=g.index==74;
    M shell=d.hurt?M(0xff8030,Lamp,2):M(voss?0x842c26:g.act()==2?0xe0dbcb:g.act()==1?0x683582:0xc67c32,Alloy);
    Frame rootFrame=facing(d.pos,g.player.head.p-d.pos);
    m.f=rootFrame;
    ring(m,{0,0,.721f},.628f,.032f,g.has(Lock)?blue:iris,40);
    m.tube({0,0,.41f},{0,0,.693f},.607f,black,24);
    m.tube({0,0,.688f},{0,0,.72f},.558f,M(0x223441,Glass),24);
    if(voss){
        m.plate({0,-.245f,.774f},{.83f,.545f,.24f},.107f,plate,.043f);
        m.plate({0,.169f,.804f},{.40f,.459f,.376f},.089f,brass,.052f);
        m.plate({0,.216f,.974f},{.405f,.141f,.081f},.039f,black,.012f);
        m.box({0,.21f,1.022f},{.33f,.047f,.02f},iris);
        m.plate({0,.048f,.99f},{.213f,.165f,.111f},.041f,plate);
        for(int k=-2;k<=2;k++)m.box({k*.032f,.04f,1.048f},{.019f,.103f,.029f},black);
        for(float k:{-1.f,1.f}){
            m.cable({.082f*k,.008f,1},{.38f*k,-.16f,.92f},.14f,.045f,black);
            m.beam({.125f*k,-.46f,.93f},{.35f*k,-.054f,.93f},.084f,.075f,brass);
        }
    }else{
        for(int j=0;j<3;j++)m.tube({0,0,.765f+j*.09f},{0,0,.86f+j*.09f},.49f-.14f*j,j==0?plate:j==1?iris:core,12);
    }
    for(float s:{-1.f,1.f}){
        m.f=rootFrame;
        m.beam({.7f*s,.66f,-.24f},{2.16f*s,1.53f,-1.1f},.29f,.54f,shell);
        m.beam({.82f*s,-.4f,0},{1.44f*s,-1.05f,.135f},.33f,.54f,plate);
        m.cable({.7f*s,-.46f,0},{1.36f*s,-.68f,.21f},.68f,.077f,black,8);
        m.f=rootFrame.at({1.44f*s,-.91f,.16f}).rotateZ(g.time*2.4f*s);
        m.tube({0,0,-.36f},{0,0,.32f},.405f,shell,10);
        for(int j=0;j<5;j++){
            m.f=m.f.rotateZ(2*pi/5);
            m.tube({.227f,0,.19f},{.227f,0,.94f},.108f,black,7);
            m.tube({.227f,0,.94f},{.227f,0,1.f},.058f,d.next<.68f?core:iris,6);
        }
    }
    m.f={};
    for(auto &u:g.drones)if(u.kind==Lock)m.beam(d.pos,u.pos,.17f,.19f,plate);
}
void car(Mesh&m,Frame pose,M shell,bool hero){
    m.f=pose;
    m.plate({},{1.87f,.59f,3.93f},.18f,shell,.115f);
    m.plate({0,-.22f,0},{1.74f,.36f,4.16f},.107f,black,.078f);
    m.plate({0,.36f,-.07f},{1.52f,.78f,2.44f},.24f,M(0x20354a,Glass),.17f);
    m.plate({0,.73f,-.14f},{1.28f,.10f,1.88f},.048f,shell);
    m.plate({0,.882f,-.13f},{.66f,.24f,.55f},.065f,black);
    m.box({0,.907f,-.13f},{.625f,.124f,.59f},hero?core:M(0xffcf56,Lamp,4));
    for(float s:{-1.f,1.f}){
        m.f=pose;
        m.box({s*.615f,.051f,1.967f},{.423f,.076f,.048f},M(0xd5f4ff,Lamp,13));
        m.box({s*.548f,.073f,-1.97f},{.625f,.081f,.044f},iris);
        m.box({s*.94f,.109f,0},{.037f,.043f,3.3f},hero?core:blue);
        m.box({s*.761f,.474f,.072f},{.05f,.41f,.14f},black);
        for(float z:{-1.24f,1.21f}){
            m.tube({.946f*s,.089f,z},{.946f*s,-.303f,z},.349f,plate,10);
            m.tube({.946f*s,-.234f,z},{.946f*s,-.415f,z},.313f,black,10,.236f);
            m.tube({.946f*s,-.385f,z},{.946f*s,-.529f,z},.215f,hero?core:blue,10,.097f);
        }
        if(hero){
            m.f=pose.at({s*.962f,.023f,0}).rotateY(s*pi*.5f);
            m.text({0,-.184f,0},"IVA  07",.143f,light,.134f,true);
        }
    }
    m.f={};
}
void object(Mesh&m,const Game&g,const Drone&d){
    Frame f=facing(d.pos,g.player.head.p-d.pos);m.f=f;
    if(d.kind==Panel){
        bool choice=g.phase==Phase::Choice;
        string key;
        if(choice)key=g.act()==2?(d.slot?"COLLECT":"EXPOSE"):(d.slot?"BOUNTY":"RESCUE");
        else if(g.job()==story::Trace)key=story::beacon(g.index,d.slot);
        else if(g.job()==story::Code)key=std::to_string(d.slot+1);
        else key="SCAN";
        float t;int target=g.aimed(t);bool over=target>=0 && &g.drones[target]==&d;
        M col=over?core:blue;
        m.plate({},{1.78f,1.28f,.179f},.221f,plate,.034f);
        m.plate({0,0,.085f},{1.67f,1.187f,.082f},.181f,col);
        m.plate({0,0,.118f},{1.58f,1.10f,.049f},.169f,black);
        float sz=min(.54f,1.29f/key.size());
        m.text({0,-.47f*sz,.15f},key,sz,col,.134f,true);
        if(!choice&&g.job()==story::Scan){
            m.box({-.633f+.636f*g.scan/5.2f,-.367f,.162f},{.007f+1.27f*g.scan/5.2f,.072f,.029f},blue);
        }
        m.box({0,.447f,.151f},{.322f,.04f,.041f},col);
    }else if(d.kind==Torpedo||d.kind==Mine||d.kind==Cargo){
        bool ok=d.kind==Cargo;M color=ok?blue:iris;
        m.f=f.rotateZ(g.time*2.25f+d.seed);
        m.plate({},{.682f,.675f,.68f},.197f,black,.075f);
        ring(m,{0,0,.342f},.282f,.065f,color,10);
        m.tube({0,0,.315f},{0,0,.41f},.151f,ok?blue:core,10);
        for(int i=0;i<4;i++){
            m.f=m.f.rotateZ(pi*.5f);
            m.plate({.377f,0,-.073f},{.179f,.137f,.7f},.04f,ok?trim:brass);
            m.box({.454f,0,.181f},{.052f,.149f,.16f},color);
        }
        m.f={};m.tube(d.pos,d.pos-d.velocity*.31f,.047f,color,5,.009f);
    }else{
        m.f=f.rotateZ(g.time*.77f);
        m.plate({},{1.045f,1.061f,.594f},.309f,d.hurt?core:plate,.07f);
        ring(m,{0,0,.31f},.433f,.081f,core,8);
        m.tube({0,0,.296f},{0,0,.389f},.249f,brass,9);
        m.tube({0,0,.389f},{0,0,.401f},.177f,core,9);
        if(d.kind==Fuse){m.f={};m.tube({d.pos.x,g.plan.ground(d.pos),d.pos.z},d.pos,.12f,plate,8);}
    }
    m.f={};
}
}
