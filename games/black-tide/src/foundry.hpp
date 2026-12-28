// SPDX-License-Identifier: MIT
#pragma once
#include "mesh.hpp"

namespace factory {
const M basalt(0x353e42), zinc(0x768184), iron(0x485356), black(0x161e23,Rubber),
    concrete(0x939089,Cement), dark(0x55585a,Cement), rust(0x94482b),
    yellow(0xe7a544,Paint), ivory(0xdcd9c9,Paint), skyLamp(0x9deaff,Lamp,6),
    arc(0xffcd82,Lamp,8), red(0xff3010,Lamp,8);
void crate(Mesh &m, Frame base,float s){
    m.f=base;
    m.plate({0,s*.5f,0},{1.52f*s,s,s},.085f,basalt,.04f);
    m.plate({0,s*.5f,.5f*s},{1.36f*s,.78f*s,.025f},.06f,black);
    m.plate({0,s*.5f,.52f*s},{1.23f*s,.69f*s,.021f},.06f,iron);
    for(int i:{-1,1}){
        m.box({.55f*i*s,.5f*s,0},{.10f*s,1.05f*s,1.12f*s},zinc);
        m.box({.55f*i*s,.77f*s,.57f*s},{.105f*s,.19f*s,.02f},yellow);
    }
    m.text({-.39f*s,.42f*s,.547f*s},"AC-4",s*.145f,ivory,.165f);
    for(int k=0;k<3;k++){
        m.box({0,s*(.18f+.052f*k),.545f*s},{.82f*s,.027f*s,.033f*s},black);
        m.box({0,s*(.198f+.052f*k),.555f*s},{.82f*s,.007f*s,.02f*s},zinc);
    }
    for(float k:{-1.f,1.f}){
        m.box({k*.765f*s,.51f*s,0},{.045f,.81f*s,.78f*s},black);
        for(int i=0;i<5;i++)m.box({k*.79f*s,.5f*s,(i-2)*.145f*s},{.046f,.72f*s,.106f*s},iron);
        for(float y:{.12f,.89f}){
            m.plate({k*.55f*s,y*s,.567f*s},{.172f*s,.19f*s,.043f},.024f,basalt,.012f);
            m.tube({k*.55f*s,y*s,.582f*s},{k*.55f*s,y*s,.61f*s},.049f,zinc,6);
        }
    }
    m.box({.23f*s,.73f*s,.55f*s},{.31f*s,.035f*s,.015f},skyLamp);
    m.f={};
}
void stack(Mesh &m,V p,float h,float r){
    m.tube(p,p+Y*h,r,concrete,16,r*.72f);
    for(int i=0;i<7;i++){
        V c=p+Y*(h*(.575f+i*.065f));
        m.tube(c,c+Y*(h*.04f),r*(.845f-i*.018f),i%2?rust:dark,16);
    }
    m.tube(p+Y*h,p+Y*(h+.53f),.8f*r,basalt,16);
    m.box(p+Y*(h+.72f),{.16f,.3f,.16f},red);
}
void horizon(Mesh &m){
    Rng rnd{13293};
    for(int i=0;i<80;i++){
        float angle=2*pi*i/80,dist=rnd.range(75,121);
        float x=cosf(angle)*dist,z=sinf(angle)*dist,h=rnd.range(4,29),w=rnd.range(4,11);
        m.box({x,h*.5f-5,z},{w,h+13,w},dark);
        m.box({x,h+2,z},{w*.64f,2.8f,w*.7f},basalt);
        if(i%3==0)m.tube({x,h,z},{x,h+10,z},.16f,black,5);
        if(z>0)continue;
        for(int j=0;j<9;j++){
            float y=h-j*2.3f;
            m.box({x,y,z+w*.5f},{w*.92f,.58f,.1f},black);
            if(rnd.unit()<.6f)m.box({x+rnd.range(-1,1),y,z+w*.5f+.1f},{w*.39f,.22f,.12f},arc);
        }
    }
    // The relay tower, the paired prongs and the suspended power bus.
    m.f={{-7,-8,-79}};
    m.plate({0,18,0},{8,42,7},.75f,dark,.59f);
    m.plate({0,22,3},{4,43,3},.53f,iron,.36f);
    for(float side:{-1.f,1.f}){
        m.beam({side*6,0,2},{side*2,38,2},1.5f,2.5f,basalt);
        m.box({side*1.65f,41,2},{1,16,1.6f},basalt);
        m.box({side*1.65f,49,2},{.29f,.28f,.27f},red);
        for(int j=0;j<7;j++){
            m.box({side*3.2f,10.f+j*4,3.1f},{3.4f,2.4f,3.9f},iron);
            m.box({side*3.65f,10.f+j*4,5.12f},{1.72f,.14f,.13f},j%3?arc:red);
        }
        m.box({side*.64f,27,4.6f},{.20f,30,.2f},arc);
        for(int j=0;j<3;j++)
            m.cable({side*4,26.f+j,0},{side*45,7.f+j,14},5.2f+j*.7f,.15f,black);
    }
    m.f={};
    for(int side:{-1,1}){
        float x=side*19.f;
        m.box({x,0,-31},{17,14,14},dark);
        for(int i=0;i<3;i++)stack(m,{x+side*(i*4.f-3),3,-30.f+i},13.f+i*4,1.42f);
        for(int j=0;j<4;j++){
            m.box({x,1.1f+j*1.6f,-24},{16,.94f,.22f},black);
            for(int k=-7;k<=7;k++)
                m.box({x+k,1.1f+j*1.6f,-23.86f},{.84f,.71f,.1f},rnd.unit()<.2f?arc:M(0x46535a,Glass));
        }
    }
    // Long-range aerials, cooling ducts and a suspended maintenance lane.
    for(float s:{-1.f,1.f}){
        m.box({s*7.22f,-1.39f,-16.49f},{3.31f,4.2f,3.67f},concrete);
        for(int j=0;j<2;j++){
            V a={s*(8.37f+j*.63f),.0f,-23.f-j*4};
            m.tube(a,a+Y*(10.f+2*j),.094f,basalt,8);
            m.box(a+Y*(10.f+2*j),{.126f,.19f,.126f},red);
            m.cable(a+Y*9,{s*18,15.f+j,-35},1.433f,.036f,basalt);
        }
    }
    // A trussed service bridge crosses the canal.
    for(float z:{-21.f,-19.6f}){
        for(int i:{0,1})m.box({0,3.3f+i*1.45f,z},{31,.20f,.20f},iron);
        for(int i=-9;i<10;i++){
            float x=i*1.5f;
            m.beam({x,3.3f,z},{x+1.5f,4.75f,z},.11f,.12f,basalt);
            m.box({x,4.1f,z},{.11f,1.7f,.14f},basalt);
        }
    }
    for(int i=0;i<4;i++){
        float y=3.02f-i*.127f;
        m.tube({-13,y,-19.77f},{13,y,-19.77f},.055f,i?iron:rust,7);
    }
    for(int i=-22;i<=22;i++)m.box({i*.58f,5.06f,-19.84f},{.031f,.649f,.038f},iron);
    m.box({0,5.39f,-19.84f},{27,.061f,.042f},iron);
    m.box({0,3.2f,-20.3f},{29,.28f,1.75f},basalt);
    for(int i=-4;i<=4;i++)m.box({3.f*i,3.13f,-19.36f},{.47f,.11f,.16f},arc);
    for(int i=0;i<4;i++)m.cable({-14.f,3,-20.f-i*.17f},{12.f,3,-20},1.f+i*.36f,.046f,black);
    m.box({0,-4,-23},{25,7,3},dark);
}
void stationSide(Mesh &m,int side){
    float s=float(side);
    m.box({9.15f*s,1,-4},{4.2f,9.2f,30},dark);
    for(int i=0;i<8;i++){
        float z=9.f-i*3.75f;
        float h=(i==5 && side==1)?5.f:8.2f;
        m.box({s*8.75f,h*.48f,z},{3.39f,h,3.68f},i%3?concrete:dark);
        m.box({s*7.06f,1.35f,z},{.17f,2.7f,3.72f},basalt);
        m.box({s*6.9f,2.94f,z},{.3f,.23f,3.72f},yellow);
        for(int j=0;j<5;j++)
            m.box({6.97f*s,3.35f+j*.28f,z},{.24f,.14f,3.42f},iron);
        m.box({6.93f*s,5.77f,z},{.22f,1.88f,3.46f},black);
        for(int j=0;j<6;j++)
            m.box({6.77f*s,5.74f,z+(j-2.5f)*.55f},{.14f,1.58f,.50f},
                  (i*7+j)%8==0?arc:M(0x58727b,Glass));
        m.box({6.92f*s,h,z},{.65f,.29f,3.75f},basalt);
        m.box({6.7f*s,3.75f,z-1.83f},{.68f,8.1f,.41f},basalt);
        m.box({6.28f*s,2.62f,z-1.83f},{.25f,5.9f,.2f},zinc);
        m.beam({6.55f*s,5,z-1.83f},{5.7f*s,0,z-1.83f},.42f,.34f,iron);
        m.box({5.94f*s,.63f,z-1.83f},{.87f,1.29f,.69f},dark);
        m.box({5.55f*s,.86f,z-1.83f},{.19f,.18f,.7f},yellow);
        m.box({6.26f*s,3.1f,z},{.51f,.25f,2.12f},black);
        m.box({5.99f*s,3.07f,z},{.06f,.112f,1.79f},i%3?skyLamp:arc);
        if(i%2==1)m.tube({7*s,6,z},{7*s,10.8f,z},.065f,black,6);
    }
    for(int j=0;j<3;j++){
        float x=s*(6.1f-.24f*j),y=6.6f+j*.52f;
        m.tube({x,y,-16},{x,y,8},.215f,j==1?rust:iron,14);
        for(int k=-4;k<3;k++)m.tube({x,y,k*3.75f},{x,y,k*3.75f+.14f},.28f,basalt,12);
    }
    m.box({s*6.57f,4.026f,-6.1f},{.95f,.093f,1.426f},basalt);
    for(float t:{-1.f,1.f}){
        m.beam({s*6.988f,3.47f,-6.1f+t*.433f},{s*6.13f,4.025f,-6.1f+t*.433f},.062f,.062f,iron);
        m.cable({s*6.22f,4.09f,-6.13f},{s*6.63f,4.43f,-3.53f+t*.41f},.594f,.029f,black);
    }
    float z=side<0?-9.9f:-12.15f;
    m.box({s*6,3.6f,z},{4.04f,8.7f,2.7f},dark);
    m.box({s*6.14f,3.55f,z+1.4f},{3.73f,8.4f,.25f},concrete);
    m.box({s*6.2f,3.35f,z+1.59f},{3.79f,2.91f,.12f},side<0?rust:basalt);
    m.text({s*6.14f,2.4f,z+1.661f},side<0?"07":"08",1.46f,ivory,.161f,true);
    m.text({s*6.14f,4.18f,z+1.664f},"SPILLWAY",.217f,ivory,.13f,true);
    for(int j=0;j<6;j++)m.box({s*6,5.23f+.28f*j,z+1.57f},{3.76f,.177f,.31f},iron);
    for(int j=0;j<2;j++){
        float x=s*(4.20f+j*3.67f);
        m.box({x,3.6f,z+1.7f},{.32f,8.7f,.55f},basalt);
        m.box({x,3.29f,z+2.003f},{.14f,2.8f,.076f},j?arc:skyLamp);
        m.tube({x,7.8f,z+1},{x,10.2f,z+1},.072f,zinc);
    }
    for(float k:{-1.f,1.f}){
        m.tube({s*6+k*1.81f,.1f,z+2.06f},{s*6+k*1.81f,7.75f,z+2.06f},.065f,iron);
        for(int q=0;q<12;q++){
            V bolt={s*6+k*1.6f,.55f+q*.59f,z+1.66f};
            m.tube(bolt,bolt+Z*.08f,.061f,black,6);
        }
        m.cable({s*4.22f,5.04f,z+2},{s*6.68f,5.26f,z+2.11f},.53f+k*.23f,.038f,black);
    }
    m.box({s*6,7.79f,z+1.2f},{4.4f,.32f,1.9f},basalt);
    m.box({s*6,1.01f,z+1.6f},{3.65f,1.98f,.38f},iron);
    m.box({s*5.45f,1.58f,z+1.81f},{1.44f,.094f,.065f},arc);
    for(int j=0;j<2;j++){
        float y=.46f+j*.68f;
        m.tube({s*5.3f,y,7},{s*5.3f,y,z+1.71f},.28f,j?rust:zinc,18);
        for(int i=-3;i<=3;i++)m.tube({s*5.3f,y,i*2.f},{s*5.3f,y,i*2.f+.14f},.34f,black,14);
    }
    for(int i=0;i<8;i++){
        float zz=3.f-i*2.3f;
        m.box({4.58f*s,.13f,zz},{.6f,.26f,2.26f},iron);
        m.box({4.55f*s,.79f,zz},{.08f,1.18f,.08f},zinc);
        m.box({4.55f*s,.39f,zz},{.14f,.59f,.14f},basalt);
        m.box({4.55f*s,.34f,zz},{.16f,.077f,.161f},arc);
    }
    for(float y:{.79f,1.37f})m.tube({4.55f*s,y,4},{4.55f*s,y,-13.2f},.048f,y>1?yellow:iron,8);
}
void build(Mesh &m,bool rear){
    horizon(m);
    m.box({0,-.41f,-3},{16,.76f,23},black);
    Rng rnd{178564};
    for(int i=-5;i<=5;i++)for(int j=-10;j<=4;j++){
        float x=i*1.2f,z=j*1.4f;
        m.box({x,-.052f,z},{1.189f,.1f,1.389f},M(0x596165,Deck).scaled(rnd.range(.88f,1.06f)));
        if(abs(i)<=3 && z<2){
            for(float s:{-1.f,1.f}){
                m.box({x+.49f*s,-.001f,z+.606f},{.102f,.006f,.042f},black);
                m.box({x+.49f*s,.003f,z+.606f},{.04f,.004f,.021f},zinc);
            }
        }
    }
    for(int s:{-1,1}){
        stationSide(m,s);
        m.box({s*2.98f,.002f,-4},{.36f,.006f,19},black);
        for(int k=0;k<145;k++)m.box({s*2.98f,.009f,5-k*.126f},{.31f,.016f,.036f},iron);
        for(float d:{2.74f,3.22f})m.box({d*s,.009f,-4},{.067f,.019f,19},zinc);
        for(int i=-9;i<=3;i++){
            float z=i*1.4f;
            m.box({s*2.56f,.003f,z},{.108f,.006f,1.36f},yellow);
            m.box({s*2.37f,.003f,z},{.049f,.008f,.33f},ivory);
            if(i%3==0){
                m.box({s*3.72f,.02f,z},{.39f,.058f,1.0f},black);
                m.box({s*3.72f,.058f,z},{.185f,.03f,.82f},skyLamp);
            }
        }
        for(int k=0;k<2;k++){
            auto base=Frame{{4.19f*s,.05f,s>0?-4.91f:-6.34f}}.rotateY(.08f*s);
            if(k && s>0)crate(m,base.at({.27f,0,-1.27f}).rotateY(-.24f),.78f);
            else if(!k)crate(m,base,.79f);
        }
    }
    for(int i:{-5,-4,-3,3,4,5}){
        m.box({i*1.76f,.61f,-13.38f},{1.7f,1.22f,.84f},dark);
        m.box({i*1.76f,1.24f,-13.38f},{1.7f,.12f,.91f},basalt);
        m.box({i*1.76f,1.06f,-12.93f},{.46f,.082f,.12f},arc);
        m.plate({i*1.76f,.53f,-12.94f},{1.42f,.72f,.09f},.18f,basalt,.026f);
        for(int k=0;k<4;k++)m.box({i*1.76f,.34f+k*.12f,-12.88f},{1.12f,.061f,.054f},black);
        for(float k:{-1.f,1.f})m.box({i*1.76f+k*.72f,.77f,-12.89f},{.086f,.65f,.15f},yellow);
    }
    m.f=Frame{{0,.008f,-4.6f}}.rotateX(-pi*.5f);
    m.text({},"KEEP CLEAR",.31f,ivory,.15f,true);m.f={};
    for(int i=0;i<6;i++)
        m.cable({-7,8.f+i*.25f,-8.f+i*.31f},{7,8.3f,-11.f+i*.57f},1.75f+i*.47f,.037f+(i%2)*.041f,black);
    for(int i=0;i<3;i++)m.cable({-6,7.f-i*.43f,3},{6,6.87f,-6.7f-i},1.32f+i*.21f,.047f,black);
    if(!rear)return;
    // The rear lock is visible when turning around in room scale.
    m.box({0,3,6.7f},{14,7,1.4f},dark);
    m.plate({0,2.4f,5.75f},{7,5.5f,.7f},.63f,iron,.11f);
    for(int i=0;i<13;i++)m.box({0,.18f+i*.35f,5.28f},{6.08f,.32f,.31f},basalt);
    m.box({0,4.72f,5.28f},{3.72f,.175f,.21f},skyLamp);
    m.f=Frame{{0,2.1f,5.08f}}.rotateY(pi);
    m.text({},"RIFTLINE",.47f,ivory,.14f,true);
    m.f={};
}
}
