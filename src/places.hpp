// SPDX-License-Identifier: MIT
#pragma once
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
    m.f=Frame{{0,.014f,-4.25f}}.rotateX(-pi*.5f);
    m.text({},hull?"P-"+two(g.mission()+1):(g.act()==1?"TAXI  /  ":"ROOF  /  ")+two(g.slot()+1),.34f,ivory,.136f,true);
    m.f={};
}
void stall(Mesh&m,Frame a,int id,int side,int zone){
    static const char* shops[]={"KITE","NOODLES","GYOZA","HOT TEA","TAXI","RADIO","ORBIT","PARTS","ICE","SUSHI","FISH","SNOW","CLINIC","MED 24","PHARMA","OXYGEN","TRANSIT","SKYPORT","FUEL","LAUNCH"};
    M light[]={rose,aqua,tangerine,orchid,mint};
    int pick=zone*4+(id+(side>0?1:0))%4;
    M lamp=light[(id+zone+(side>0?0:2))%5];
    int type=pick%4;
    Rng rng{uint32_t(731*pick+side*77+193)};
    M copper(0xb96037,Alloy),enamel(0xbecec8,Paint),lattice(0x424f58,Alloy);
    m.f=a;
    m.box({0,6,-1.8f},{4.82f,15,3.46f},dark);
    m.box({0,2,.005f},{4.55f,4.09f,.217f},black);
    m.box({0,1.85f,.14f},{4.17f,2.79f,.17f},M(0x264768,Glass));
    for(int j=0;j<3;j++){
        m.box({0,1.118f+.52f*j,.29f},{4.09f,.064f,.22f},iron);
        m.box({0,1.106f+.52f*j,.414f},{4.03f,.024f,.045f},M(0xffac54,Lamp,2.4f));
        for(int k=0;k<10;k++){
            if(rng.unit()<.19f)continue;
            float x=(k-4.5f)*.371f+rng.range(-.034f,.034f);
            float h=rng.range(.137f,.327f);
            V p={x,1.153f+.52f*j,.322f};
            M bottle=k%3==1?M(0x1d604e,Glass):k%3?copper:zinc;
            if((type+j)%2&&zone<3){
                m.tube(p,p+Y*h,.079f,bottle,7);
                m.tube(p+Y*h,p+Y*(h+.053f),.079f,bottle,7,.031f);
                m.tube(p+Y*(h+.053f),p+Y*(h+.111f),.034f,black,7);
                m.tube(p+Y*h*.28f,p+Y*h*.66f,.081f,k%2?enamel:yellow,7);
            }else{
                m.box(p+Y*h*.5f,{rng.range(.18f,.305f),h,.153f},bottle);
                m.box(p+V{0,h*.6f,.078f},{.14f,h*.29f,.014f},k%4?ivory:lamp.scaled(.55f));
            }
        }
    }
    m.box({0,.49f,.412f},{4.48f,1,.95f},iron);
    m.box({0,.995f,.532f},{4.51f,.095f,1.15f},zinc);
    m.box({0,.874f,1.025f},{4.52f,.035f,.06f},lamp);
    for(int i=-2;i<=2;i++){
        float x=i*.858f;
        m.box({x,.48f,.912f},{.71f,.68f,.105f},basalt);
        if(type==2||i%2)m.box({x,1.83f,.449f},{.054f,1.72f,.047f},zinc);
    }
    for(int s:{-1,1}){
        m.box({2.32f*s,3.26f,.267f},{.201f,6.65f,.65f},iron);
        m.box({2.32f*s,2.1f,.619f},{.046f,3.77f,.05f},lamp);
        m.tube({s*2.11f,4,.347f},{s*2.11f,11,.347f},.084f,basalt,7);
    }
    if(type==2){
        // Partly closed rolling shutter with a lock and a service hatch.
        for(int j=0;j<13;j++){
            float h=1.23f+j*.13f;
            m.box({-.47f,h,.63f},{3.32f,.123f,.155f},j==0?rust:lattice);
            m.box({-.47f,h-.049f,.707f},{3.32f,.012f,.03f},black);
        }
        m.plate({-.45f,1.99f,.711f},{1.86f,.62f,.057f},.06f,black);
        m.text({-.45f,1.88f,.75f},"CLOSED",.224f,ivory,.144f,true);
        m.box({-.45f,1.26f,.78f},{.46f,.055f,.093f},iron);
    }else if((type==1||type==3)&&zone<3){
        for(int j=0;j<4;j++){
            float x=-1.63f+j*1.061f;
            V p={x,.047f,1.51f};
            m.tube(p,p+Y*.077f,.191f,iron,9,.093f);
            m.tube(p,p+Y*.609f,.043f,zinc,8);
            m.tube(p+Y*.58f,p+Y*.676f,.196f,rust,12,.184f);
            m.tube(p+Y*.556f,p+Y*.584f,.193f,black,12);
            V q={x+rng.range(-.19f,.19f),1.048f,.829f};
            m.tube(q,q+Y*.108f,.063f,enamel,10,.132f);
            m.tube(q+Y*.101f,q+Y*.109f,.117f,copper,10);
            for(float s:{-1.f,1.f})m.tube(q+Y*.082f,q+V{.17f,.183f+.021f*s,.065f*s},.007f,yellow,5);
        }
        for(int j=0;j<2;j++){
            V p={-.37f+j*.47f,1.05f,.682f};
            m.tube(p,p+Y*.27f,.18f,iron,11);
            m.tube(p+Y*.265f,p+Y*.315f,.19f,zinc,11,.11f);
            m.box(p+Y*.339f,{.095f,.052f,.057f},black);
        }
    }else{
        for(int j=0;j<2;j++){
            float x=j?1.32f:-1.32f;
            m.box({x,1.151f,.84f},{.137f,.233f,.228f},iron);
            m.f=a.at({x,1.338f,.826f}).rotateX(-.36f);
            m.plate({},{.617f,.39f,.125f},.042f,black,.026f);
            for(int k=0;k<5;k++)m.box({0,k*.057f-.11f,.064f},{rng.range(.16f,.44f),.018f,.012f},k==4?arc:lamp);
            m.f=a;
        }
    }
    m.f=a.at({0,type==2?3.13f:2.98f,.75f}).rotateX(type==2?.041f:.16f);
    for(int i=-5;i<=5;i++){
        m.box({i*.416f,0,0},{.404f,.119f,1.55f},type==3?(i%2?M(0x9b2836):M(0xe2d3ae)):type==1?M(0x762e2b):lattice);
        m.box({i*.416f,-.124f,.732f},{.399f,.23f,.062f},type==3&&i%2?rust:dark);
    }
    m.f=a;sign(m,{0,3.65f,.52f},shops[pick],.476f,lamp);
    for(int j=0;j<3;j++){
        m.box({0,4.57f+j*2.43f,.25f},{4.82f,.166f,.93f},iron);
        for(int k=0;k<4;k++){
            m.box({(k-1.5f)*1.11f,5.44f+j*2.43f,.14f},{.911f,1.38f,.257f},(k+j+id)%4?M(0x24394e,Glass):M(0xffb868,Lamp,1.57f));
        }
    }
    // Air conditioning units, drain pipes, louvers and hanging signs.
    float ux=side*(type%2?1.31f:-1.27f);
    m.plate({ux,5.18f,.658f},{1.37f,.812f,.684f},.09f,lattice,.039f);
    m.tube({ux-.219f,5.18f,.991f},{ux-.219f,5.18f,1.066f},.331f,black,14);
    for(int j=-3;j<=3;j++){
        m.box({ux-.219f,5.18f+j*.078f,1.077f},{.647f,.025f,.038f},zinc);
        m.box({ux+.404f,5.18f+j*.078f,1.011f},{.32f,.032f,.021f},black);
    }
    m.cable({ux,4.89f,.733f},{2.18f*side,4.84f,.63f},.28f,.035f,black);
    m.box({0,2.605f,.719f},{3.92f,.044f,.061f},type==2?iron:milk);
    if(zone<3&&type!=2)for(int j=-1;j<=1;j++){
        float x=j*1.412f;
        m.tube({x,2.66f,1.172f},{x,2.19f,1.172f},.16f,id%2?rose:tangerine,10);
        for(float h:{2.18f,2.67f})m.tube({x,h-.027f,1.172f},{x,h+.028f,1.172f},.144f,black,8);
        m.tube({x,2.64f,1.172f},{x,3.02f,1.172f},.023f,iron,6);
    }
    if((id+(side>0))%3==1){m.f={};return;}
    m.f=Frame{a.pt({side*1.54f,5.943f+.491f*type,1.246f})};
    static const char*blades[]={"BAR","EAT","ICE","MED","JET"};
    sign(m,{},blades[(zone+id)%5],.63f,light[(id+zone+1)%5],true);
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
// Hand-bent tube strokes on a ten by ten grid. Ra / long vowel / me / n,
// then the signs for tea, fish and the city market.
void ideogram(Mesh&m,V p,int id,float h,M color){
    static const char* glyphs[]={
        "2171 1383755629","5059","71644729 2387","1233 1838688693",
        "0191 3032 7072 536405 536485 2676 5459 3728 7789",
        "302215 317153 2316768323 254575 4356 1827 3849 6879 8799",
        "5052 0292 18148488 5259"};
    const char *s=glyphs[id];
    V prev{};bool start=true;
    while(*s){
        if(*s==' '){start=true;++s;continue;}
        V q=p+V{float(s[0]-'0')-4.5f,4.5f-float(s[1]-'0'),0}*(h*.1f);
        if(!start)m.beam(prev,q,.053f*h,.053f*h,color);
        start=false;prev=q;s+=2;
    }
}
void blade(Mesh&m,V p,int type,M c){
    m.f=Frame{p};
    float h=type==1?3.19f:1.23f;
    m.plate({},{1.01f,h,.185f},.12f,black,.033f);
    for(float s:{-1.f,1.f}){
        m.box({s*.452f,0,.099f},{.021f,h-.205f,.03f},c);
        m.box({0,s*(h*.5f-.082f),.099f},{.834f,.023f,.03f},c);
        m.beam({0,h*s*.34f,-.077f},{p.x>0?1.98f:-1.98f,h*s*.34f,-.077f},.078f,.083f,iron);
    }
    if(type==1)for(int j=0;j<4;j++)ideogram(m,{0,1.056f-.716f*j,.12f},j,.626f,c);
    else ideogram(m,{0,0,.13f},type==0?4:type==3?5:6,.77f,c);
    m.f={};
}
void front(Mesh&m,const Game&g,int i,int side){
    int zone=g.mission()%5;
    float s=float(side),z=2.66f-4.83f*i;
    int k=storefront(zone,g.slot(),i,side);
    Frame a=Frame{{s*6.77f,0,z}}.rotateY(-s*pi*.5f);
    static const char* brand[]={"TEA","RAMEN","KITE","GYOZA","NORI","FOODS"};
    static const char* services[]={"NIGHT","CAB  24","ICE","CLINIC","FUEL"};
    M hues[]={tangerine,aqua,rose,orchid,mint};
    M c=hues[(i+zone+(s>0?1:0))%5];
    if(k==2)stall(m,a,(i+g.slot())%4,side,zone);
    else{
        m.f=a;
        m.box({0,6.73f,-3.02f},{4.84f,5,5.48f},dark);
        m.box({0,2,-3.84f},{4.83f,4.5f,.38f},black);
        float top=k==0?4.27f:k==3?4.16f:k==5?3.59f:3.36f;
        float out=6.77f-threshold(k);
        for(int j:{-1,1}){
            m.box({2.363f*j,2.47f,-.24f},{.17f,5.05f,2.48f},iron);
            m.tube({2.28f*j,.03f,1.07f},{2.28f*j,7.4f,1.07f},.068f,basalt,7);
            for(int t=0;t<4;t++)m.box({2.28f*j,.31f+1.54f*t,1.07f},{.172f,.073f,.166f},zinc);
        }
        m.box({0,4.43f,.24f},{4.82f,.148f,1.45f},iron);
        m.box({0,4.8f,.963f},{4.8f,.083f,.066f},zinc);
        for(int j=-5;j<=5;j++)m.box({j*.43f,4.64f,.94f},{.034f,.38f,.026f},iron);
        m.box({0,top-.54f,out+.018f},{3.9f,.026f,.042f},c.scaled(.6f));
        m.box({0,top-.59f,out},{4.14f,.096f,.181f},black);
        m.box({0,top-.65f,out-.051f},{3.65f,.027f,.034f},M(0xffbc71,Lamp,3.3f));
        sign(m,{-.18f*s,top-.13f,out+.062f},(zone>1&&i==1)?services[zone]:brand[k],k==0?.38f:.455f,c);
        m.cable({-2.4f,5.83f,.625f},{2.36f,5.13f,1.08f},.59f,.034f,black);
        m.cable({-2.37f,5.91f,.63f},{1.71f,5.9f,.979f},.62f,.017f,black);
        if(k==1||k==4){
            for(int j=0;j<5;j++){
                float x=-1.48f+j*.716f;
                m.box({x,2.41f,out-.07f},{.68f,.39f,.08f},black);
                m.text({x,2.363f,out-.019f},two(11+3*j),.135f,tangerine,.119f,true);
                m.box({x,2.281f,out-.019f},{.316f,.013f,.016f},milk);
            }
        }
        if(k==1||k==4){
            // Narrow steam trays along the counter and two sets of chopsticks.
            float y=k==1?1.22f:1.16f;
            float h=k==1?.794f:.93f;
            m.box({0,y-.051f,h},{2.46f,.097f,.459f},M(0x47201b,Paint));
            m.box({0,y,h},{2.41f,.026f,.428f},zinc);
            for(int j=0;j<3;j++){
                V q={-.93f+j*.33f,y+.016f,h-.057f};
                m.tube(q,q+Y*.121f,.065f,ivory,12,.143f);
                m.tube(q+Y*.115f,q+Y*.126f,.127f,rust,12);
                m.tube(q+Y*.116f,q+Y*.131f,.047f,yellow,12);
                for(float t:{-1.f,1.f})m.tube(q+Y*.115f,q+V{.149f,.273f,.056f*t},.006f,ivory,5);
            }
            for(int j=0;j<4;j++){
                V q={.47f+j*.147f,y+.021f,h+.049f};
                m.tube(q,q+Y*.203f,.053f,j%2?rust:basalt,9);
                m.tube(q+Y*.05f,q+Y*.155f,.054f,ivory,9);
                m.tube(q+Y*.203f,q+Y*.243f,.034f,black,9);
            }
        }
        m.f={};
        if(i>0)blade(m,{s*(i==2?4.23f:4.59f),k==1?4.72f:4.68f+.49f*(i%2),z+1.96f},k,s<0?(i%2?rose:aqua):(i%2?aqua:tangerine));
    }
    // Fascia hardware, light housings and folded sidewalk menus.
    m.f=a;
    if(k!=2){
        float edge=6.77f-threshold(k);
        for(float t:{-1.f,1.f}){
            float x=t*1.83f;
            m.box({x,3.74f,edge*.5f},{.068f,.085f,edge+.67f},zinc);
            m.beam({x,4.43f,.04f},{x,3.74f,edge},.051f,.051f,iron);
        }
        if(i>0){
            m.f=a.at({s*(k==1?-1.71f:1.73f),.67f,edge+.32f}).rotateY(s*.41f).rotateX(-.105f);
            M accent=k==0||k==3?M(0xff5a27,Lamp,1.98f):M(0x3ad8ff,Lamp,1.68f);
            m.plate({},{.542f,1.11f,.066f},.047f,zinc,.017f);
            m.box({0,0,.041f},{.493f,1.052f,.026f},black);
            m.text({0,.318f,.063f},k==0?"TEA":"MENU",.093f,accent,.101f,true);
            for(int j=0;j<5;j++){
                static const char* items[]={"MISO","SOBA","NORI","UDON","YUZU"};
                float y=.136f-j*.127f;
                m.text({-.196f,y,.063f},items[j],.043f,ivory,.14f);
                m.text({.104f,y,.064f},two(j*3+6),.054f,accent,.106f);
                m.box({0,y-.035f,.059f},{.415f,.006f,.009f},iron);
            }
            for(float j:{-.19f,.19f})m.box({j,-.587f,0},{.042f,.139f,.039f},basalt);
        }
    }
    m.f={};
}
Frame traffic(const Game&g,int j){
    float x=fmodf(g.time*(4.26f+j*.7f)+j*13.573f+g.index*1.72f,41.f)-20.5f;
    float y=(g.plan.sky?12.63f:7.63f)+(j%3)*1.42f+.27f*sinf(g.time+j);
    float z=-18.32f-j*2.71f;
    if(!j){x=fmodf(g.time*5.1f+g.slot()*6.5f+4,25)-12.5f;y=6.21f+.18f*sinf(g.time);z=-11.82f;}
    return Frame{{j%2?-x:x,y,z}}.rotateY(j%2?-1.323f:1.326f).rotateZ(.081f*sinf(g.time+j));
}
void market(Mesh&m,const Game&g){
    int zone=g.mission()%5;
    surface(m,g,false);
    for(int s:{-1,1}){
        for(int i=0;i<4;i++)front(m,g,i,s);
        float x=6.75f*s;
        m.box({s*6.06f,-.192f,-5.33f},{3.35f,.369f,21.64f},basalt);
        sign(m,{s*5.43f,3.86f,-13.76f},s<0?"NIGHT":"OPEN",.372f,s<0?rose:aqua);
        sign(m,{s*4.61f,6.58f,-14.16f},s<0?"BAR":"JET",.61f,s<0?aqua:orchid,true);
        for(int j=0;j<5;j++)m.cable({x,5.54f+j*.35f,-15},{s*19.f,8,-31},1.5f+j*.71f,.052f,black);
        for(int j=0;j<12;j++){
            float z=4.f-1.56f*j;
            m.box({s*4.18f,.009f,z},{.24f,.024f,1.53f},black);
            for(int k=-7;k<=7;k++)m.box({s*4.18f,.024f,z+k*.097f},{.234f,.017f,.029f},iron);
            m.box({s*4.34f,.024f,z},{.047f,.042f,1.535f},zinc);
        }
    }
    static const char* quarter[]={"KITE MARKET","CAB  24","ICE HOUSE","LAST LIGHT","SKY DOCK"};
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
    sign(m,{0,8.19f,-14.12f},quarter[zone],.72f,zone%2?mint:rose);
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
    m.f=Frame{{0,4.33f,2.84f}}.rotateY(pi);sign(m,{},"LAST TRAIN",.574f,orchid);m.f={};
    if(!g.plan.sky){
    // Deep sky lane. Tall, illuminated names are legible between the moving cabs.
    for(int j=0;j<3;j++){
        m.box({-5.45f,8.01f+j*2.51f,-31.07f},{4.21f,.13f,.19f},basalt);
        m.box({-3.71f,8.01f+j*2.51f,-30.75f},{.19f,.13f,.82f},iron);
    }
    sign(m,{-3.71f,10.42f,-30.28f},zone==3?"MED":"RIVA",1.116f,aqua,true);
    sign(m,{5.24f,11.05f,-37.76f},"NOVA",1.13f,orchid,true);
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
                m.text({-.83f,-.084f,.183f},"POD "+two(j+1),.232f,milk,.102f);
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
        m.tube({k*4.74f,.099f,-13.1f},{k*4.74f,.099f,3.55f},.106f,yellow,9);
        m.box({k*5.f,-.46f,-4},{1.35f,.78f,21},iron);
        for(int i=0;i<14;i++){
            V p={k*rnd.range(4.36f,5.1f),.11f,rnd.range(-12,4)};
            m.f=Frame{p}.rotateY(rnd.range(-1.3f,1.3f)).rotateX(rnd.range(-.45f,.45f));
            m.plate({},{rnd.range(.27f,.79f),.19f,.85f},.071f,i%2?iron:zinc);
        }
        m.f={};
    }
    if(!g.slot())m.box({0,2.63f,5.73f},{14,6,.91f},iron);
    m.f=Frame{{0,4.76f,4.54f}}.rotateY(pi);sign(m,{},"PEREGRINE",.53f,milk);m.f={};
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
        m.tube({k*4.83f,1.83f,4},{k*4.83f,1.83f,-13},.063f,yellow,8);
        m.cable({k*6.1f,6.3f,1},{k*6.1f,7.9f,-15},3.3f,.07f,black);
        m.plate({k*5.87f,2,-13.617f},{3.05f,5.83f,1.45f},.25f,iron,.175f);
        sign(m,{k*5.87f,2.91f,-12.84f},two(10*g.mission()+g.slot()+1),.85f,k<0?arc:skyLamp);
    }
    if(zone==4){
        m.box({0,6.16f,-14.2f},{15,.58f,1.5f},iron);
        sign(m,{0,6.3f,-13.37f},"LOWER CITY",.54f,arc);
    }
}
#include "passage.hpp"
void build(Mesh&m,const Game&g){
    if(g.act()==0)heights(m,g);
    else if(g.act()==1)market(m,g);
    else vessel(m,g);
    passage(m,g);
}
void dynamic(Mesh&m,const Game&g){
    wayfinding(m,g);
    if(g.act()==1){
        for(int j=0;j<5;j++){
            m.f=traffic(g,j);
            for(float s:{-1.f,1.f}){
                m.box({.71f*s,.58f,2.044f},{.375f,.1f,.172f},milk);
                m.box({s*.931f,.492f,.103f},{.173f,.257f,2.74f},black);
                m.box({s*.902f,.658f,.001f},{.113f,.043f,1.59f},j%2?yellow:zinc);
                m.box({s*.73f,.747f,-1.45f},{.39f,.14f,.42f},basalt);
                for(int i=0;i<4;i++)m.box({s*.952f,.573f,-1.371f+i*.125f},{.153f,.114f,.066f},iron);
                m.box({.67f*s,.604f,-2.01f},{.49f,.081f,.23f},rose);
                m.box({s*1.022f,.426f,0},{.04f,.062f,2.32f},j%2?rose:aqua);
            }
            m.plate({0,1.266f,-.294f},{.61f,.158f,.481f},.079f,j%2?milk:tangerine);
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
