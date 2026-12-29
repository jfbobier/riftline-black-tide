// SPDX-License-Identifier: MIT
#pragma once
#include "coated.hpp"
#include "cast.hpp"
#include "foundry.hpp"
namespace places {
using namespace factory;
const M rose(0xff2167,Lamp,5),aqua(0x1be6ff,Lamp,4),mint(0x23ffbd,Lamp,3.5f),
        orchid(0xc54aff,Lamp,4),tangerine(0xff7239,Lamp,5),milk(0xcbdcfa,Lamp,3.8f);
void sign(Mesh&m,V p,const string&str,float h,M color,bool vertical=false){
    float w=(vertical?1.33f:str.size()*1.08f+.5f)*h;
    float v=(vertical?str.size()*1.35f+.48f:1.65f)*h;
    m.plate(p,{w+.12f,v+.125f,.251f},.12f,black,.032f);
    for(float s:{1.f,-1.f}){
        m.box(p+V{0,s*v*.5f,.14f},{w,.027f,.04f},color);
        m.box(p+V{s*w*.5f,0,.14f},{.026f,v,.04f},color);
    }
    if(vertical){
        for(int i=0;i<int(str.size());i++)
            m.text(p+V{0,v*.5f-h*(1.42f+1.35f*i),.145f},str.substr(i,1),h,color,.093f,true);
    }else m.text(p+V{0,-.5f*h,.145f},str,h,color,.099f,true);
}
void surface(Mesh&m,const Game&g,bool hull){
    Rng rng{uint32_t(392+g.index)};
    m.box({0,-.421f,-4},{12.5f,.71f,22},black);
    for(int i=-5;i<=5;i++)for(int j=-10;j<5;j++){
        V p={1.17f*i,-.047f,j*1.4f};
        m.box(p,{1.16f,.092f,1.39f},M(hull?0x727b83:0x555c68,Deck).scaled(rng.range(.74f,1.08f)));
        if(hull){
            m.box(p+V{0,.048f,.599f},{.83f,.008f,.088f},black);
            for(float k:{-1.f,1.f})m.box(p+V{k*.44f,.047f,-.58f},{.16f,.014f,.046f},zinc);
        }
    }
    for(float s:{-1.f,1.f}){
        m.box({s*3.8f,.008f,-4},{.258f,.018f,20},black);
        for(int j=-9;j<=3;j++){
            float z=j*1.4f;
            m.box({s*3.8f,.026f,z},{.077f,.019f,1.04f},j%3?iron:hull?arc:s>0?rose:aqua);
            m.box({s*3.52f,.013f,z},{.047f,.007f,1.36f},hull?yellow:ivory);
            if(hull)m.box({s*3.38f,.016f,z},{.041f,.009f,.37f},ivory);
        }
    }
    m.f={};
}
// Each tenement has its own lease, utility chase and street-facing light box.
// Keep a few open counters for the dishes, loose bottles, stools and terminals.
int storefront(int zone,int stop,int i,int s){
    static constexpr int tenants[5][8]={
        {4,1,0,5, 5,3,4,2}, {3,2,5,4, 0,4,1,2}, {0,5,4,2, 2,1,3,5},
        {1,2,5,0, 4,5,2,3}, {2,4,0,1, 3,2,5,4}
    };
    return tenants[zone][(s>0?4:0)+(i+stop+3)%4];
}
float threshold(int k){
    static const float edge[]={5.07f,5.03f,5.38f,5.53f,5.11f,5.45f};
    return edge[k];
}
// Bent-tube symbols on two standoffs. Keep the shop's original scanned
// lettering and artwork visible below the lights.
void beacon(Mesh&m,V p,int design,M lamp){
    m.f=Frame{p};
    float reach=p.x>0?1.82f:-1.82f;
    for(float y:{-.51f,.51f})m.beam({0,y,-.087f},{reach,y,-.087f},.064f,.063f,iron);
    m.plate({},{1.16f,1.36f,.143f},.26f,basalt,.033f);
    auto arcTube=[&](V centre,float rx,float ry,float first,float last,M color){
        auto point=[&](float t){return centre+V{cosf(t)*rx,sinf(t)*ry,.137f};};
        for(int j=0;j<22;j++){
            float a=first+(last-first)*j/22,b=first+(last-first)*(j+1)/22;
            m.beam(point(a),point(b),.031f,.025f,color);
        }
    };
    arcTube({},.508f,.507f,.13f,pi*1.84f,lamp);
    if(design==0){
        arcTube({0,.016f,0},.341f,.279f,pi,2*pi,milk);
        m.box({0,.017f,.14f},{.679f,.024f,.029f},lamp);
        for(int i=-1;i<=1;i++)for(int j=0;j<8;j++){
            auto curl=[&](int v){return V{i*.148f+.026f*sinf(v*.69f),.1f+v*.027f,.135f};};
            m.beam(curl(j),curl(j+1),.022f,.024f,tangerine);
        }
    }else if(design==1){
        arcTube({-.072f,0,0},.278f,.138f,0,2*pi,lamp);
        for(float k:{-1.f,1.f})m.beam({.206f,0,.137f},{.337f,.119f*k,.137f},.034f,.025f,lamp);
        m.box({-.23f,.025f,.137f},{.056f,.052f,.026f},milk);
    }else{
        for(int j=0;j<3;j++){
            float a=2*pi*j/3;
            arcTube({.154f*sinf(a),.154f*cosf(a),0},.172f,.171f,0,2*pi,j==0?milk:lamp);
        }
    }
    m.f={};
}

#include "citylife.hpp"
void front(Mesh&m,const Game&g,int i,int side){
    int zone=g.mission()%5;
    float s=float(side),z=2.66f-4.83f*i;
    bool occupied=g.tradingPost(i,side);
    int k=occupied?0:storefront(zone,g.slot(),i,side);
    if(occupied)counter(m,side,z);
    Frame a=Frame{{s*6.77f,0,z}}.rotateY(-s*pi*.5f);
    M hues[]={tangerine,aqua,rose,orchid,mint};
    M c=hues[(i+zone+(s>0?1:0))%5];
    m.f=a;
    m.box({0,6.73f,-3.02f},{4.84f,5,5.48f},dark);
    m.box({0,2,-3.84f},{4.83f,4.5f,.38f},black);
    // Closed edges conceal the cropped ends of the two one-sided scans.
    if(k==2||k==3){
        m.box({0,2.13f,k==2?-.58f:.57f},{4.82f,4.39f,.24f},basalt);
        if(k==2){
            for(int j=0;j<7;j++)m.box({0,3.04f+.179f*j,.271f},{4.64f,.129f,.74f},iron);
        }
    }
    float top=k==0?4.27f:k==3?4.16f:k==5?3.59f:3.36f;
    float out=k==2?2.31f:6.77f-threshold(k);
    for(int j:{-1,1}){
        m.box({2.36f*j,2.47f,-.04f},{.19f,5.05f,3.19f},iron);
        m.tube({2.28f*j,.03f,1.07f},{2.28f*j,7.4f,1.07f},.068f,basalt,7);
        for(int t=0;t<4;t++)m.box({2.28f*j,.31f+1.54f*t,1.07f},{.172f,.073f,.166f},zinc);
    }
    m.box({0,4.43f,.24f},{4.82f,.148f,1.45f},iron);
    m.box({0,4.8f,.963f},{4.8f,.083f,.066f},zinc);
    for(int j=-5;j<=5;j++)m.box({j*.43f,4.64f,.94f},{.034f,.38f,.026f},iron);
    // Different throw lengths and slightly broken fluorescent strips.
    for(int j=0;j<3;j++){
        float y=top-(k==3?.06f:.28f);
        float x=(j-1)*1.411f;
        m.box({x,y,out+.037f},{1.409f,.103f,.218f},black);
        m.box({x,y-.06f,out+.053f},{1.31f,.04f,.11f},M(0xffbf80,Lamp,2.56f));
        if((g.index+i+j)%7)m.tube({x-.667f,y,out+.159f},{x+.667f,y,out+.159f},.023f,c,7);
    }
    for(float t:{-1.f,1.f}){
        float x=t*1.83f;
        m.beam({x,4.43f,.04f},{x,top-.25f,out},.051f,.051f,iron);
        m.box({x,top-.25f,out*.5f},{.068f,.084f,out+.19f},zinc);
    }
    m.cable({-2.4f,5.83f,.625f},{2.36f,5.13f,1.08f},.59f,.034f,black);
    m.cable({-2.37f,5.91f,.63f},{1.71f,5.9f,.979f},.62f,.017f,black);
    if(k==1){
        m.box({0,.976f,2.1f},{2.99f,.101f,.626f},M(0x713724,Paint));
        m.box({0,1.033f,2.1f},{3.02f,.024f,.636f},zinc);
        for(float j:{-1.f,1.f})m.beam({j*1.21f,.18f,1.54f},{j*1.21f,.95f,2.24f},.056f,.053f,iron);
    }
    if(k==4){
        // The produce scan has only the front of its cardboard cartons.
        // Complete the pallet so its slatted side is visible down the street.
        for(int j=-2;j<=2;j++){
            float x=.594f*j;
            m.box({x,.264f,2.097f},{.583f,.498f,.741f},M(j%2?0x805330:0x79502d,Paint));
            m.box({x,.058f,2.11f},{.59f,.091f,.812f},basalt);
            for(float t:{-1.f,1.f}){
                for(int q=0;q<4;q++)
                    m.box({x+.293f*t,.142f+.122f*q,2.118f},{.021f,.087f,.798f},M(0x8e5933,Paint));
                m.box({x+.302f*t,.306f,2.405f},{.023f,.507f,.052f},iron);
                m.box({x+.302f*t,.306f,1.817f},{.023f,.507f,.052f},iron);
            }
        }
    }
    if(k==2||k==4||k==5){
        float lip=k==2?2.616f:2.44f;
        for(float dx:{-1.89f,1.89f}){
            m.beam({dx,2.72f,out-.31f},{dx,2.674f,lip},.074f,.071f,zinc);
            m.cable({dx,3.48f,out-.46f},{dx,2.669f,lip},.067f,.019f,black);
        }
        m.box({0,2.683f,lip},{3.97f,.093f,.085f},black);
        m.box({0,2.626f,lip},{3.81f,.029f,.074f},M(0xffd794,Lamp,3.3f));
    }
    m.f={};
    if(i==1||i==3)beacon(m,{s*4.42f,4.54f+.49f*((i+zone+side+2)%2),z+1.96f},
                            k==1?0:(i+zone+(side>0))%3,c);
}
void market(Mesh&m,const Game&g){
    int zone=g.mission()%5;
    surface(m,g,false);
    for(int s:{-1,1}){
        for(int i=0;i<4;i++)front(m,g,i,s);
        float x=6.75f*s;
        m.box({s*6.06f,-.192f,-5.33f},{3.35f,.369f,21.64f},basalt);
        for(int j=0;j<5;j++)m.cable({x,5.54f+j*.35f,-15},{s*19.f,8,-31},1.5f+j*.71f,.052f,black);
        for(int j=0;j<12;j++){
            float z=4.f-1.56f*j;
            m.box({s*4.18f,.009f,z},{.24f,.024f,1.53f},black);
            for(int k=-7;k<=7;k++)m.box({s*4.18f,.024f,z+k*.097f},{.234f,.017f,.029f},iron);
            m.box({s*4.34f,.024f,z},{.047f,.042f,1.535f},zinc);
        }
    }
    for(int j=0;j<2;j++){
        float s=j?1.f:-1.f,z=j?-5.22f:-.39f;
        M hue=zone==3?(j?mint:rose):zone==2?(j?orchid:aqua):zone==1?(j?tangerine:orchid):(j?rose:aqua);
        m.box({s*5.38f,3.64f,z},{2.05f,.084f,.112f},basalt);
        m.beam({s*5.96f,4.39f,z},{s*4.44f,3.6f,z},.049f,.046f,zinc);
        m.tube({s*4.44f,3.62f,z},{s*4.44f,3.45f,z},.051f,black,7);
        m.f=Frame{{s*4.44f,3.54f,z}}.rotateZ(-s*.789f);
        m.plate({},{.351f,.178f,.529f},.059f,basalt,.03f);
        m.box({0,-.091f,0},{.285f,.035f,.455f},hue);
        m.f={};
        // Upper walkways and pipes break up the apartment silhouettes.
        for(int h=0;h<3;h++){
            float y=7.23f+h*2.47f;
            m.box({s*6.38f,y,-5.54f},{2.07f,.128f,20.27f},iron);
            m.box({s*5.46f,y+.81f,-5.54f},{.05f,.058f,20.27f},basalt);
            for(int k=0;k<14;k++)m.box({s*5.46f,y+.434f,k*1.45f-15},{.04f,.828f,.041f},iron);
            for(int k=0;k<4;k++){
                float z0=-2.9f*k-3;
                m.box({s*5.48f,y-.104f,z0},{.114f,.075f,1.79f},(h+k+j)%4==0?hue:iron);
            }
        }
        m.tube({s*5.21f,.05f,-13.79f},{s*5.21f,12.5f,-13.79f},.108f,iron,8);
        m.box({s*4.66f,8.42f,-14.61f},{.162f,6.4f,.174f},basalt);
        for(int k=0;k<4;k++)m.cable({s*5.49f,9.66f+.341f*k,-3.76f},{s*5.19f,11,-13.79f},2.31f+.31f*k,.034f,black);
    }
    m.box({0,8.75f,-16},{20,.52f,3.5f},black);
    for(float s:{-1.f,1.f})for(int j=0;j<4;j++){
        m.beam({s*4.36f,7.64f+j*.31f,-14.27f},{s*6.29f,8.6f,-14.41f},.13f,.18f,iron);
    }
    m.box({0,8.45f,-14.231f},{12.28f,.062f,.081f},zone%2?mint:rose);
    for(int j=0;j<4;j++)m.cable({-6,8.36f+j*.26f,-8.f-j},{6,8.54f,-9.4f-j},.9f+j*.129f,.039f,black);
    m.cable({-6,6.25f,-9.5f},{6,6.13f,-9.5f},1.33f,.036f,black);
    for(int i=-7;i<=7;i++){
        V p={i*.74f,4.54f+.0302f*i*i,-9.5f};
        m.tube(p,p+Y*.323f,.123f,(i+zone)%3?M(0xff4819,Lamp,3.56f):M(0xffb650,Lamp,2.72f),9);
        m.tube(p-Y*.031f,p+Y*.012f,.099f,black,7);
        m.tube(p+Y*.309f,p+Y*.337f,.108f,black,7);
        for(int j=1;j<5;j++)m.tube(p+Y*(j*.06f),p+Y*(j*.06f+.006f),.125f,basalt,9);
    }
    // Distant canal platform. Its lights reflect across the road.
    for(int i:{-4,-3,3,4}){
        m.box({i*2.f,.21f,-13.45f},{1.88f,.49f,.41f},iron);
        m.box({i*2.f,.398f,-13.199f},{1.38f,.061f,.1f},i%2?rose:aqua);
    }
    if(!g.plan.sky){
    for(float s:{-1.f,1.f}){
        m.box({s*10.116f,3.89f,-24.42f},{.28f,14.2f,.38f},basalt);
        for(int j=0;j<4;j++)m.cable({s*10.116f,9.88f+j*.31f,-24.42f},{s*2.17f,10,-46},3.68f+j*.61f,.07f,black);
    }
    }
    for(int j=-2;j<=2;j++){
        m.box({j*2.27f,.37f,-86.49f},{2.25f,1.56f,2.23f},basalt);
        m.box({j*2.27f,1.2f,-85.35f},{1.47f,.064f,.25f},j%2?aqua:tangerine);
    }
}

void vessel(Mesh&m,const Game&g){
    int part=g.mission()%5;
    surface(m,g,true);
    Rng rnd{uint32_t(62981+g.index)};
    for(float k:{-1.f,1.f}){
        // Jagged longitudinal ribs with bulkhead lights and service trunks.
        for(int j=0;j<6;j++){
            float z=3.27f-j*3.04f,h=rnd.range(3.2f,7.49f);
            if(part==1||part==3)h+=1.4f;
            V top={k*4.09f,h,z};
            m.beam({k*5.6f,-.68f,z},top,.48f,.49f,basalt);
            m.beam({k*5.42f,.29f,z},top+V{-.29f*k,-.23f,.31f},.149f,.23f,zinc);
            m.beam(top,{k*rnd.range(1.7f,3.72f),h+1.38f,z},.39f,.43f,iron);
            m.plate({k*5.22f,.88f,z},{.981f,2.1f,.88f},.17f,iron,.091f);
            m.box({k*5.13f,1.48f,z+.477f},{.624f,.127f,.108f},j%3?red:skyLamp);
            for(float y:{.31f,.52f,.73f})m.box({k*5.22f,y,z+.441f},{.811f,.14f,.124f},black);
            m.cable(top,top+V{k*.71f,-.84f,2.88f},rnd.range(.51f,1.82f),.054f,black,10);
            m.beam({k*5.35f,1.91f,z},{k*4.69f,3.43f,z},.115f,.14f,j%3?skyLamp:red);
            if((j+part+g.slot())%3!=0){
                m.plate({k*5.99f,.78f,z+1.5f},{.37f,2.22f,2.74f},.15f,zinc);
                m.box({k*5.72f,1.36f,z+1.5f},{.2f,.18f,2.67f},rust);
            }
            if(part==1){
                m.plate({k*5.46f,2.86f,z+1.46f},{1.06f,4.98f,2.61f},.42f,iron,.091f);
                m.f=Frame{{k*4.714f,3.92f,z+1.46f}}.rotateY(-k*pi*.5f);
                m.plate({},{2.23f,.67f,.33f},.21f,black,.054f);
                m.box({.68f,-.02f,.184f},{.18f,.041f,.05f},red);
                m.f={};
            }
            if(part==3||part==4){
                m.tube({k*5.37f,.13f,z+1.47f},{k*5.37f,h,z+1.47f},.56f,black,12);
                for(int i=0;i<8;i++){
                    float y=.56f+i*.49f;
                    m.tube({k*5.37f,y,z+1.47f},{k*5.37f,y+.125f,z+1.47f},.604f,i%2?iron:part==4?red:aqua,12);
                }
            }
        }
        if(part!=1){
            // Service cradle. The scan is open at the back and needs a housing.
            m.box({k*4.94f,.14f,-4.33f},{1.49f,.287f,2.63f},iron);
            m.box({k*5.181f,1.13f,-4.33f},{.174f,2.04f,2.69f},basalt);
            m.box({k*4.887f,1.928f,-4.33f},{.874f,.142f,2.71f},iron);
            m.box({k*4.428f,1.839f,-4.33f},{.092f,.048f,1.798f},k>0?red:skyLamp);
            m.box({k*4.88f,.046f,-7.38f},{1.37f,.134f,1.56f},basalt);
            m.box({k*4.61f,.042f,-1.29f},{.59f,.1f,1.12f},iron);
            for(float t:{-1.f,1.f}){
                float z=-4.33f+t*1.21f;
                m.box({k*4.81f,1.085f,z},{.491f,1.852f,.119f},basalt);
                m.tube({k*4.46f,.189f,z},{k*4.46f,1.94f,z},.064f,zinc,9);
                m.cable({k*4.62f,1.71f,z},{k*4.51f,1.64f,z+t*.989f},.48f,.029f,black);
            }
            m.box({k*4.61f,.062f,-8.92f},{.86f,.151f,1.96f},iron);
            if(part==0||part==2){
                for(float y:{.38f,2.497f})
                    m.tube({k*5.21f,y,-10.33f},{k*5.21f,y+.106f,-10.33f},.745f,iron,22);
                m.cable({k*5.18f,3.17f,-10.33f},{k*4.54f,4.23f,-12.01f},.18f,.114f,black);
            }
        }
        m.tube({k*4.74f,.099f,-13.1f},{k*4.74f,.099f,3.55f},.106f,yellow,9);
        m.box({k*5.f,-.46f,-4},{1.35f,.78f,21},iron);
        for(int i=0;i<8;i++){
            V p={k*rnd.range(4.36f,5.1f),.11f,rnd.range(-12,4)};
            if(p.z<-.38f&&p.z> -9.98f)continue;
            m.f=Frame{p}.rotateY(rnd.range(-1.3f,1.3f)).rotateX(rnd.range(-.45f,.45f));
            m.plate({},{rnd.range(.27f,.79f),.19f,.85f},.071f,i%2?iron:zinc);
        }
        m.f={};
    }
    if(!g.slot())m.box({0,2.63f,5.73f},{14,6,.91f},iron);
    for(int i=0;i<5;i++)m.cable({-5,7.46f,1.5f-i*.24f},{5,7.58f,-3.f-i*.54f},1.41f+i*.44f,.061f,black);
    for(int i=-6;i<=6;i++){
        float x=i*.91f;if(abs(i)<5)continue;
        m.box({x,.027f,-13.5f},{.889f,.19f,.31f},iron);
        m.box({x,.135f,-13.39f},{.37f,.035f,.11f},i%2?red:skyLamp);
    }
    // The other half of the ship, drifting beyond the sheared deck.
    Frame a=Frame{{part==2?3.f:-13.f,6.4f,-91.f}}.rotateZ(-.37f+.042f*g.slot()).rotateY(-.29f);
    if(part!=2){
        m.f=a;
        m.plate({},{18,8,14},2.46f,iron,.71f);
        for(int j=-4;j<=4;j++){
            m.plate({j*1.97f,0,6.48f},{1.84f,6.31f,2.18f},.61f,j%2?dark:basalt,.18f);
            for(int i=0;i<5;i++)m.box({j*1.97f,-2.08f+i*1.01f,7.64f},{1.38f,.29f,.16f},(i+j)%3?black:arc);
        }
        m.box({0,2.06f,7.84f},{14,1.77f,.32f},basalt);
        m.text({0,1.58f,8.012f},"PEREGRINE",1.07f,ivory,.16f,true);
        for(int j=0;j<8;j++)m.tube({j*1.1f-4,3,1},{j*1.1f-4,rnd.range(6,19),1},.18f,iron,6);
    }
    m.f=a.at({0,0,-7}); 
    for(int i=0;i<3;i++)cast::ring(m,{0,0,i*1.95f},16,.64f,i==1?red:iron,48,-.82f,4.87f);
    for(int i=0;i<26;i++){
        m.f=a.at({0,0,-5}).rotateZ(i*.187f-.81f);
        m.plate({16,0,0},{2.21f,1.59f,6},.319f,basalt,.146f);
        m.box({15.74f,0,3.136f},{1.21f,.14f,.21f},i%3?skyLamp:red);
    }
    for(int i=0;i<105;i++){
        V p={rnd.range(-54,54),rnd.range(-23,38),rnd.range(-86,-19)};
        if(fabsf(p.x)<12&&p.z> -81&&p.y<12)p.y+=19;
        m.f=Frame{p}.rotateX(rnd.range(0,6)).rotateZ(rnd.range(-2,2));
        m.box({},{rnd.range(.22f,2.12f),.21f,rnd.range(.181f,1.36f)},i%2?iron:zinc);
    }
    m.f={};
}
void heights(Mesh&m,const Game&g){
    int zone=g.mission()%5;
    if(zone==0){factory::build(m,g.slot()==0);return;}
    horizon(m);surface(m,g,false);
    for(float k:{-1.f,1.f}){
        for(int i=0;i<6;i++){
            float z=2.71f-i*2.89f;
            m.plate({k*5.31f,.44f,z},{1.35f,1.2f,2.83f},.171f,concrete,.051f);
            m.box({k*4.61f,.749f,z},{.14f,.113f,1.33f},i%2?yellow:arc);
            m.box({k*4.83f,1.33f,z},{.17f,1.03f,.16f},basalt);
            if(zone==1){
                m.tube({7.f*k,.4f,z},{7.f*k,5.21f,z},1.244f,iron,12);
                for(float y:{1.24f,3.82f,4.45f})
                    m.tube({7.f*k,y,z},{7.f*k,y+.22f,z},1.35f,y<4?rust:skyLamp,12);
                m.tube({7.f*k,5.1f,z},{7.f*k,6.18f,z},1.36f,basalt,12,.84f);
            }else if(zone==2&&i%2==0){
                Frame a=Frame{{k*6.29f,0,z}};
                m.tube(a.p,a.p+Y*11,.21f,basalt,8);
                m.f=a.at({0,4.4f,0}).rotateY(-k*.96f).rotateX(-.42f);
                m.tube({0,0,-1.27f},{},.572f,zinc,18,1.859f);
                cast::ring(m,{},1.87f,.076f,skyLamp,19);
                m.tube({},{0,0,1.43f},.103f,black,8);m.f={};
                m.box({k*6.29f,11,z},{.17f,.27f,.21f},red);
            }else if(zone>=3){
                m.box({k*6.61f,4.5f,z},{1.95f,10,2.61f},zone==3?M(0x435663,Glass):dark);
                for(int j=0;j<7;j++)m.box({k*5.51f,1.1f+j*1.19f,z},{.19f,.129f,2.761f},j==2?arc:iron);
                m.beam({k*5.16f,.29f,z},{k*5.23f,9.32f,z+1.67f},.39f,.4f,zinc);
                if(i%2==0)m.box({0,8.1f,z},{13,.62f,.91f},basalt);
            }
        }
        m.tube({k*5.65f,1.83f,4},{k*5.65f,1.83f,-13},.063f,yellow,8);
        m.cable({k*6.1f,6.3f,1},{k*6.1f,7.9f,-15},3.3f,.07f,black);
        m.plate({k*5.87f,2,-13.617f},{3.05f,5.83f,1.45f},.25f,iron,.175f);
        m.box({k*5.87f,2.91f,-12.84f},{1.81f,.091f,.121f},k<0?arc:skyLamp);
    }
    if(zone==4){
        m.box({0,6.16f,-14.2f},{15,.58f,1.5f},iron);
    }
}
#include "passage.hpp"
#include "expansion.hpp"
void build(Mesh&m,const Game&g){
    if(g.smelter())expansion::ironworks(m,g);
    else if(g.orbital())expansion::observatory(m,g);
    else if(g.act()==0)heights(m,g);
    else if(g.act()==1)market(m,g);
    else vessel(m,g);
    passage(m,g);
}
void dynamic(Mesh&m,const Game&g){
    wayfinding(m,g);
    if(g.smelter())expansion::machinery(m,g);
    if(g.orbital())expansion::orbitalMotion(m,g);
    service(m,g);
    if(g.streetLife()&&g.act()==2)meteors(m,g);
    if(g.cityLife()&&g.act()==1)tradeGoods(m,g);
    if(g.trafficCount()){
        for(int j=0;j<g.trafficCount();j++){
            m.f=g.aircar(j,g.time);
            for(float s:{-1.f,1.f}){
                m.box({.71f*s,.58f,2.044f},{.375f,.1f,.172f},milk);
                m.box({s*.931f,.492f,.103f},{.173f,.257f,2.74f},black);
                m.box({s*.902f,.658f,.001f},{.113f,.043f,1.59f},j%2?yellow:zinc);
                m.box({s*.73f,.747f,-1.45f},{.39f,.14f,.42f},basalt);
                for(int i=0;i<4;i++)m.box({s*.952f,.573f,-1.371f+i*.125f},{.153f,.114f,.066f},iron);
                m.box({.67f*s,.604f,-2.01f},{.49f,.081f,.23f},rose);
                m.box({s*1.022f,.426f,0},{.04f,.062f,2.32f},j%2?rose:aqua);
            }
            if(j<2){
                float flare=.51f+.18f*sinf(g.time*7+j);
                for(float a:{-1.f,1.f}){
                    m.tube({a*.76f,.37f,-1.46f},{a*.76f,.37f,-1.72f},.132f,iron,8);
                    m.tube({a*.76f,.37f,-1.72f},{a*.76f,.37f,-1.73f},.093f,M(0x63bcff,Lamp,6*flare),8);
                }
            }
            m.plate({0,1.266f,-.294f} ,{.61f,.158f,.481f},.079f,j%2?milk:tangerine);
        }
        m.f={};
    }
    if(g.act()==2){
        Rng rng{5334};
        for(int i=0;i<64;i++){
            V p={rng.range(-16,16),rng.range(g.plan.sky?12.f:6.65f,18),rng.range(-60,-15)};
            p.y+=.57f*sinf(g.time*.191f+i);p.x+=1.16f*cosf(g.time*.16f+2*i);
            m.f=Frame{p}.rotateZ(g.time*.144f+i).rotateX(g.time*.283f+i);
            m.box({},{rng.range(.116f,.649f),.082f,.316f},i%5?zinc:rust);
        }
        m.f={};
    }
}
}
