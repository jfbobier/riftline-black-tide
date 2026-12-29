// SPDX-License-Identifier: MIT
#pragma once
#include "rigs.hpp"
#include "game.hpp"
#include "mesh.hpp"
#include "cast.hpp"
#include "places.hpp"
namespace models {
const M gunmetal(0x404a51,Alloy),carbon(0x1d252b,Rubber),silver(0x9aa2a0,Alloy),
    panel(0x657070,Alloy),hazard(0xf79127,Paint),paper(0xebebd8,Paint),
    ice(0x70ddff,Lamp,5),fire(0xff3409,Lamp,9),hot(0xffc25b,Lamp,14);
void sentry(Mesh &m,const Drone &d,const Game &g){
    V head=g.player.head.p;
    bool heavy=d.kind==Tank, primed=d.line&&d.next<.68f;
    float s=d.radius/.555f;
    Frame a=facing(d.pos,head-d.pos).rotateZ(sinf(g.time*1.82f+d.seed)*.112f);
    a.x=a.x*s; a.y=a.y*s; a.z=a.z*s;
    m.f=a;
    M shell=d.hurt>0?M(0xff9733,Lamp,1.9f):heavy?M(0xa34f26,Alloy):d.kind==Dart?M(0xe7a820,Alloy):d.kind==Sniper?M(0x884066,Alloy):M(0x6a7778,Alloy);
    m.plate({0,0,-.13f},{.95f,.56f,.68f},.19f,carbon,.05f);
    m.plate({0,.06f,.08f},{.77f,.56f,.46f},.16f,shell,.048f);
    m.plate({0,.032f,.28f},{.69f,.35f,.12f},.09f,carbon,.027f);
    m.plate({0,.05f,.34f},{.57f,.085f,.034f},.032f,fire);
    m.tube({0,.05f,.24f},{0,.05f,.4f},.171f,gunmetal,16,.149f);
    m.tube({0,.05f,.391f},{0,.05f,.422f},.129f,carbon,16);
    m.tube({0,.05f,.427f},{0,.05f,.44f},.094f,primed?hot:fire,16);
    m.tube({0,.05f,.435f},{0,.05f,.454f},primed?.079f:.038f,hot,12);
    m.plate({0,.288f,.15f},{.67f,.12f,.49f},.044f,shell,.024f);
    m.plate({0,.294f,.395f},{.55f,.076f,.039f},.014f,gunmetal,.005f);
    m.text({-.105f,.269f,.417f},heavy?"M-6":"M-2",.052f,paper,.174f);
    for(int j=0;j<8;j++){
        float angle=pi*.25f*(j+.5f);
        V q={.143f*cosf(angle),.05f+.143f*sinf(angle),.407f};
        m.tube(q,q+Z*.012f,.0105f,silver,6);
    }
    for(float k:{-1.f,1.f}){
        m.plate({k*.271f,-.088f,.337f},{.118f,.059f,.05f},.015f,gunmetal,.01f);
        m.box({k*.268f,-.079f,.365f},{.062f,.021f,.012f},hazard);
        m.plate({k*.385f,.09f,-.1f},{.092f,.46f,.52f},.044f,panel,.009f);
        m.tube({k*.353f,-.14f,.194f},{k*.353f,.145f,.194f},.041f,gunmetal,9);
        m.cable({k*.26f,-.17f,-.04f},{k*.53f,-.09f,.068f},.27f,.021f,carbon,8);
        m.cable({k*.26f,-.16f,0},{k*.53f,-.11f,.092f},.225f,.016f,hazard,8);
    }
    m.plate({0,-.245f,.05f},{.48f,.155f,.4f},.07f,gunmetal,.028f);
    for(float k:{-1.f,1.f}){
        m.f=a;
        m.beam({.29f*k,.15f,-.2f},{.53f*k,.51f,-.34f},.059f,.092f,gunmetal);
        m.box({.53f*k,.5f,-.34f},{.036f,.078f,.061f},fire);
        m.beam({.27f*k,0,0},{.63f*k,.04f,-.04f},.19f,.23f,gunmetal);
        m.f=a.at({.56f*k,0,-.034f}).rotateZ(-.33f*k);
        m.plate({0,.05f,0},{.27f,.49f,.6f},.069f,shell,.036f);
        m.plate({0,.07f,.298f},{.202f,.315f,.041f},.057f,carbon);
        for(int j=0;j<4;j++)m.box({0,.013f+j*.055f,.33f},{.137f,.018f,.04f},panel);
        m.box({0,-.113f,.32f},{.18f,.037f,.051f},primed?hot:fire);
        m.tube({0,-.137f,0},{0,-.256f,0},.132f,gunmetal,10,.117f);
        m.tube({0,-.254f,0},{0,-.314f,0},.093f,ice,10,.061f);
        m.beam({.067f*k,.224f,0},{.34f*k,.43f,-.41f},.087f,.14f,shell);
        m.tube({0,-.216f,0},{0,-.241f,0},.148f,silver,12);
        m.plate({.121f*k,.083f,.06f},{.069f,.315f,.47f},.032f,gunmetal,.01f);
        for(float j:{-.12f,.15f})m.box({.112f*k,.225f,j},{.104f,.056f,.052f},hazard);
        m.f=a;
        m.tube({.235f*k,-.22f,.08f},{.235f*k,-.22f,.405f},.076f,carbon,9);
        m.tube({.235f*k,-.22f,.33f},{.235f*k,-.22f,.395f},.083f,panel,9);
        m.tube({.235f*k,-.22f,.396f},{.235f*k,-.22f,.409f},.033f,primed?hot:fire,9);
        if(heavy)m.plate({.36f*k,.13f,.28f},{.205f,.46f,.23f},.066f,shell,.022f);
    }
    m.f={};
    if(primed){
        V to=head-Y*.16f;
        m.tube(d.pos,lerp(d.pos,to,.83f),.006f,M(0xff2408,Lamp,3),4);
    }
}
#include "gear.hpp"
void weapons(Mesh&m,const Game&g,const Pilot& display){
    gauntlet(m,g);
    Frame a=rigs::hand(g,display);
    float kick=rigs::cycle(g);
    M gold(0xe5a94c,Alloy),polymer(0x19232c,Rubber),bronze(0x94764b,Alloy);
    if(g.equipped==Warden){
        for(int j=0;j<4+min(2,g.mag);j++){
            m.f=a;
            m.box({-.032f,.04f,-.011f-.017f*j},{.004f,.023f,.011f},j<int(g.kit.rounds.size())?ice:carbon);
        }
        // Machined slide, recessed infinity indicator and luminous sight inserts.
        Frame slide=a.at({0,.056f,.018f*kick});
        m.f=slide;
        m.plate({0,.001f,.041f},{.060f,.062f,.024f},.012f,gunmetal,.003f);
        m.tube({0,.001f,.05f},{0,.001f,.057f},.023f,gold,24);
        m.tube({0,.001f,.057f},{0,.001f,.059f},.0197f,polymer,24);
        for(float s:{-1.f,1.f}){
            cast::ring(m,{s*.0074f,.001f,.0594f},.0073f,.0028f,ice,16);
            m.plate({s*.021f,.041f,.012f},{.013f,.023f,.026f},.003f,gunmetal,.001f);
            m.box({s*.021f,.046f,.025f},{.006f,.004f,.003f},ice);
            m.box({s*.030f,-.013f,-.051f},{.003f,.006f,.149f},gold);
            m.f=slide.at({s*.0307f,-.002f,-.074f}).rotateY(s*pi*.5f);
            m.plate({},{.123f,.019f,.002f},.003f,polymer);
            m.text({0,-.004f,.0014f},"F  /  WARDEN",.0072f,gold,.143f,true);
            for(int j=0;j<7;j++)m.box({.072f+j*.006f,.006f,.001f},{.003f,.027f,.003f},bronze);
            m.f=slide.at({s*.0305f,.015f,-.166f}).rotateY(s*pi*.5f);
            m.plate({},{.086f,.022f,.003f},.004f,panel,.001f);
            for(int k=-3;k<=3;k++)m.box({k*.008f,0,.002f},{.0042f,.014f,.002f},polymer);
            for(float z:{-.037f,.037f}){
                m.tube({z,0,.002f},{z,0,.004f},.0032f,gold,9);
                m.tube({z,0,.0038f},{z,0,.0043f},.0018f,carbon,6);
            }
            m.f=slide;
            for(int k=0;k<4;k++){
                float z=-.026f-k*.008f;
                m.plate({s*.019f,.039f,z},{.011f,.008f,.005f},.0015f,gunmetal,.001f);
            }
        }
        m.text({0,-.027f,.054f},"W-09",.006f,paper,.146f,true);
        m.box({0,.044f,-.198f},{.006f,.017f,.011f},bronze);
        m.box({0,.05f,-.192f},{.004f,.004f,.002f},hot);
    }else{
        bool beam=g.equipped==Prism;
        M trim=beam?cast::pink:ice;
        m.f=a;
        float y=beam?.023f:.018f;
        m.plate({0,y,.076f},{.077f,.082f,.048f},.012f,gunmetal,.005f);
        m.plate({0,y,.102f},{.069f,.068f,.009f},.01f,polymer,.002f);
        m.text({0,y-.002f,.107f},two(g.ammo),g.ammo>99?.016f:.024f,trim,.138f,true);
        m.text({0,y-.025f,.107f},beam?"PRISM":"RX-8",.0076f,paper,.147f,true);
        for(int j=0;j<10;j++)m.box({-.0243f+j*.0054f,y-.011f,.107f},{.004f,.0032f,.001f},
            g.ammo*10>=g.capacity(g.equipped)*(j+1)?trim:panel);
        for(float s:{-1.f,1.f}){
            m.plate({s*.032f,y,.012f},{.012f,.062f,.132f},.005f,beam?silver:panel,.003f);
            m.box({s*.038f,y+.018f,.008f},{.003f,.003f,.098f},trim);
            for(int j=0;j<8;j++)m.box({s*.038f,y-.009f,-.031f+j*.012f},{.004f,.023f,.006f},carbon);
            m.tube({s*.029f,y-.027f,.103f},{s*.029f,y-.027f,.108f},.003f,silver,7);
        }
        if(!beam){
            // RX-8 handguard and replaceable induction unit.
            m.plate({0,.024f,-.192f},{.078f,.087f,.175f},.016f,gunmetal,.005f);
            for(float s:{-1.f,1.f}){
                m.box({s*.04f,.046f,-.19f},{.004f,.006f,.166f},gold);
                for(int j=0;j<9;j++)m.box({s*.041f,.025f,-.12f-j*.017f},{.005f,.021f,.009f},carbon);
            }
            for(float s:{-1.f,1.f}){
                m.f=a.at({s*.042f,.007f,-.212f}).rotateY(s*pi*.5f);
                m.text({},"RX / 821",.0079f,paper,.147f,true);
                for(float u:{-.061f,.072f}){
                    m.tube({u,0,0},{u,0,.003f},.0048f,silver,10);
                    m.tube({u,0,.0027f},{u,0,.0034f},.0029f,carbon,6);
                }
                m.f=a;
            }
            for(int j=0;j<14;j++)m.box({0,.069f,-.123f-j*.011f},{.048f,.008f,.006f},panel);
            m.tube({0,.027f,-.366f},{0,.027f,-.499f},.025f,gunmetal,16);
            for(int j=0;j<5;j++)m.tube({0,.027f,-.456f-j*.009f},{0,.027f,-.46f-j*.009f},.027f,j==0?bronze:carbon,16);
        }
    }
    m.f=a;
    if(g.flash>0&&g.equipped!=Prism)
        m.tube({0,.027f,-g.barrel()},{0,.027f,-g.barrel()-.18f*kick},.034f,hot,10,.0018f);
    m.f={};
    if(display.vr&&!g.ended()&&g.phase!=Phase::Standby){
        float dist;int target=g.aimedFrom(display,dist);
        V origin=display.gun.p,ray=-display.gun.z;
        V q=origin+ray*min(dist,24.f);
        if(dist>.19f)m.tube(display.gun.pt({0,.027f,-g.barrel()}),q,.0026f,M(0x27bfff,Lamp,1.6f),5);
        m.tube(q-ray*.079f,q,.021f,target<0?ice:hot,7);
    }
}
void loot(Mesh&m,const Game&g){
    int which=g.selection();
    for(int i=0;i<int(g.drops.size());i++){
        auto &d=g.drops[i];V p=d.pos+Y*(.059f*sinf(g.time*2.45f+i));
        bool beam=d.weapon==Prism;
        M light=beam?cast::pink:ice;
        m.f=Frame{{p.x,g.plan.ground(p)+.092f,p.z}}.rotateX(-pi*.5f);
        cast::ring(m,{},.345f,.012f,light,14);
        m.f=facing(p,g.player.head.p-p).rotateY(.32f*sinf(g.time*1.67f));
        if(which==i)m.text({0,.145f,0},beam?"LASER":"MG",.087f,light,.121f,true);
    }
    m.f={};
}
void fixtures(Mesh& m,const Game& g){
    for(auto& item:g.items){
        if(!item.alive)continue;
        m.f=item.pose.pose;
        const V s=item.size;
        switch(item.type){
        case Game::GlassPane:
            m.box({},s,M(0x416570,Glass));
            for(float j:{-1.f,1.f}){
                m.box({j*.365f,0,0},{.04f,s.y,.08f},panel);
                m.box({0,j*.94f,0},{s.x,.039f,.087f},hazard);
            }
            break;
        case Game::Stamp:
            m.box({},s,gunmetal);
            m.box({0,-.134f,0},{1.48f,.091f,1.32f},M(0xeb4f13,Lamp,2.45f));
            for(int i=-3;i<=3;i++)m.box({.19f*i,.05f,.666f},{.104f,.193f,.033f},hazard);
            m.tube({0,.18f,0},{0,4.17f-m.f.p.y,0},.31f,silver,16);
            m.box({0,4.27f-m.f.p.y,0},{3.11f,.45f,1.52f},gunmetal);
            break;
        case Game::Cylinder:
            m.tube(-Y*.45f,Y*.38f,.174f,M(0xa33219,Paint),14);
            m.tube(Y*.37f,Y*.45f,.145f,carbon,12,.068f);
            for(float j:{-1.f,1.f}){
                m.tube(Y*(j*.29f-.04f),Y*(j*.29f+.04f),.19f,gunmetal,14);
                m.tube(Y*(j*.21f-.02f),Y*(j*.21f+.02f),.178f,hazard,14);
            }
            m.tube(Y*.09f,Y*.13f,.176f,hot,14);
            break;
        case Game::Case:
            m.box({},s,M(0x675a43,Paint));
            for(float j:{-1.f,1.f}){
                m.box(X*(j*.181f),{.042f,.47f,.437f},carbon);
                m.box(Z*(j*.215f),{.198f,.069f,.026f},gunmetal);
                m.box(Z*(j*.231f),{.063f,.024f,.008f},ice);
            }
            break;
        }
    }
    m.f={};
    for(auto& sheet:g.sheets){
        if(length(sheet.nodes.front().p-g.player.head.p)>28.f)continue;
        unsigned w=sheet.width;
        m.tube(sheet.nodes[0].p,sheet.nodes[w-1].p,.023f,gunmetal,8);
        for(unsigned j=1;j<sheet.height;j++)for(unsigned i=1;i<w;i++){
            auto tri=[&](int a,int b,int c){
                V p=sheet.nodes[a].p,q=sheet.nodes[b].p,r=sheet.nodes[c].p;
                V n=norm(cross(q-p,r-p));
                M mat(i==1||j+2==sheet.height?0xd2904c:g.orbital()?0xb4aca0:0x712c21,Rubber);
                mat.id=12;
                m.tri(p,q,r,n,mat);m.tri(p,r,q,-n,mat);
            };
            int a=j*w+i;
            tri(a-w-1,a-1,a);tri(a-w-1,a,a-w);
        }
    }
}
void actors(Mesh &m,const Game &g){
    m.f={};m.v.clear();
    places::dynamic(m,g);fixtures(m,g);loot(m,g);driveFX(m,g);
    for(auto &d:g.drones){
        if(d.kind==Merc||d.kind==Android)continue;
        else if(d.kind==Rig)cast::boss(m,g,d);
        else if(d.kind<=Sniper)sentry(m,d,g);
        else cast::object(m,g,d);
    }
    if(g.job()==story::Convoy&&g.fighting()&&g.onSite&&!g.secured)
        cast::car(m,Frame{g.escort}.rotateY(g.plan.side*pi*.5f),M(0xe6aa34,Alloy),true);
    m.f={};
    for(auto &s:g.sparks)if(!s.hot)
        m.beam(s.pos,s.pos-s.velocity*.031f,.038f,.038f,carbon);
    for(auto &b:g.bolts){
        m.tube(b.pos-b.velocity*.075f,b.pos,.044f,fire,6,.095f);
        m.tube(b.pos,b.pos+b.velocity*.019f,.08f,hot,6,.034f);
    }
    for(auto &b:g.beams){
        V start=b.weapon==Prism?g.player.gun.pt({0,.027f,-.395f}):b.start;
        m.tube(start,b.end,b.weapon==Prism?.022f:.008f,M(b.weapon==Prism?0xff39ae:b.weapon==Warden?0xffbc68:0x71dcff,Lamp,260*b.life),6);
    }
}
void interfaceMesh(Mesh &m,const Game &g,const Pilot& display,bool paused,float aspect,float tanY){
    m.v.clear();
    // At a common optical depth in both eyes. No per-eye 2D overlay in VR.
    bool vr=display.vr;
    float w=vr?.57f:aspect*tanY*.91f,h=vr?.37f:tanY*.88f;
    Frame base=display.head.at({0,0,-1.75f});
    base.x=base.x*1.75f;base.y=base.y*1.75f;base.z=base.z*1.75f;
    m.f=base;
    M white(0xf0fcff,Flat),blue(0x65e1ff,Flat),amber(0xffac50,Flat),
      shade(0x0a151b,Flat),red(0xff5034,Flat);
    auto label=[&](float x,float y,string s,float sz,M c,bool centered=false){
        m.text({x+.0015f,y-.0017f,0},s,sz,shade,.22f,centered);
        m.text({x,y,0},s,sz,c,.137f,centered);
    };
    auto rect=[&](float x,float y,float dx,float dy,M c){
        V a=base.pt({x,y,0}),u=base.x*dx,v=base.y*dy;
        m.quad(a,a+u,a+u+v,a+v,base.z,c);
    };

    auto textLines=[&](float x,float y,string s,float size,M color,int columns){
        std::istringstream stream(story::caps(s));string word,line;
        while(stream>>word){
            if(int(line.size()+word.size())>=columns){
                label(x,y,line,size,color);y-=size*1.71f;line.clear();
            }
            if(!line.empty())line+=' ';line+=word;
        }
        if(!line.empty())label(x,y,line,size,color);
    };
    string name=story::caps(g.chapter().name);
    string job=story::caps(g.scene().objective);
    if(g.drill>=0)job=g.drillName();
    string id=g.project?("CONTRACT  "+two(g.slot()+1)+" / 05"):"ACT "+two(g.act()+1)+" / "+two(g.mission()+1)+"."+std::to_string(g.slot()+1);
    auto plate=[&](float y,float half,float dy){
        rect(-half,y,half*2,dy,M(0x08141c,Flat));rect(-half,y,.005f,dy,amber);
        rect(-half+.005f,y+dy-.003f,half*2-.005f,.003f,M(0x465b68,Flat));
    };
    if(g.phase==Phase::Transit)return;
    if(g.cameraBlocked()){
        label(0,0,"STEP BACK FROM COVER",.022f,amber,true);m.f={};return;
    }
    bool brief=g.phase==Phase::Standby;
    bool choice=g.phase==Phase::Choice;
    string trigger=vr?"TRIGGER":"CLICK";
    if(paused||brief){
        float width=min(.548f,w);
        plate(-.317f,width,.663f);
        float x=-width+.041f;
        label(x,.284f,paused?"PAUSED  /  "+story::clockText(g.elapsed):"RIFTLINE  /  BLACK TIDE",.019f,amber);
        if(!g.musicTitle.empty())label(-.202f,.284f,"SCOTT BUCKLEY  /  "+g.musicTitle,.0105f,blue);
        label(x,.208f,name,min(.037f,.554f/name.size()),white);
        label(x,.153f,id+"    "+story::caps(g.chapter().view),.0155f,blue);
        rect(x,.118f,.594f,.002f,M(0x405566,Flat));
        label(x,.071f,story::caps(g.scene().speaker)+"  /  RADIO",.017f,amber);
        textLines(x,.026f,g.scene().line,.016f,white,35);
        label(x,-.119f,job,min(.019f,.554f/float(job.size())),blue);
        textLines(x,-.166f,story::rules[g.job()],.0142f,white,39);
        label(x,-.278f,paused?(vr?(g.orbital()?"MENU OR P   RESUME":"B OR P   RESUME"):"P OR CLICK   RESUME"):(trigger+"   ENGAGE"),.017f,amber);
        string stats=g.project?two(g.slot()+1)+" / 05":g.practice?"PRACTICE":two(g.index+1)+" / 75";
        label(-.088f,-.278f,stats,.015f,white);
        // Project a cross-section of the current route without disclosing the
        // squad. Magnify the middle floors so a doorway remains readable in VR.
        M lane(0x324c58,Flat),entryTile(0x4d7270,Flat),upper(0x22b1c0,Flat),
            riser(0xffac50,Flat),ink(0x061019,Flat);
        const auto &plan=g.plan;
        float centre=.326f;
        auto sx=[&](float x0){return centre+x0*.0172f;};
        auto sy=[&](float d){
            if(d<plan.first)return -.204f+(d+10)*.00256f;
            if(d<plan.bay)return -.11696f+(d-plan.first)*.244f/(plan.bay-plan.first);
            return .12704f+(d-plan.bay)*.00431f;
        };
        auto patch=[&](V p,float dx,float dz,M color){
            float y=sy(-p.z-dz*.5f),high=sy(-p.z+dz*.5f);
            rect(sx(p.x-dx*.5f),y,dx*.0172f,max(.0028f,high-y),color);
        };
        rect(.125f,-.237f,.399f,.546f,ink);
        label(centre,.269f,story::caps(plan.district),min(.0177f,.322f/float(string(plan.district).size())),white,true);
        auto band=[&](float start,float end,float dx){
            rect(sx(-dx),sy(start),dx*.0344f,sy(end)-sy(start),lane);
        };
        band(-10,-3,1.8f);band(-3,20.6f,3.83f);band(20.6f,plan.first,8.96f);
        band(plan.bay,plan.bay+2,8.96f);band(plan.bay+2,plan.gate,6.63f);
        if(g.slot()!=4)band(plan.gate,plan.gate+7,1.8f);
        if(auto &s=plan.sky;s){
            int floor=s.deck(g.body());
            label(centre,.229f,floor==0?"STREET":floor==1?"SKYBRIDGE":"ROOF",.0156f,white,true);
            if(!floor)band(plan.first,s.base+12.18f,s.inner);
            if(floor==1)patch(s.high,2*s.inner,s.width,upper);
            for(float side:{-1.f,1.f}){
                V mid=s.at(side*s.divider,(s.front+s.rear)*.5f);
                patch(mid,s.outer-s.inner,s.rear-s.front,floor?upper:entryTile);
            }
            for(auto &b:s.pieces)if(s.blocks(b,floor*s.h))patch(b.p,max(b.w,.18f),b.d,ink);
            for(auto &f:s.stairs){
                if(floor*s.h<f.start.y||floor*s.h>f.end.y)continue;
                patch((f.start+f.end)*.5f,f.width,fabsf(f.end.z-f.start.z),riser);
                for(int i=1;i<=5;i++)patch(f.start+(f.end-f.start)*(i/6.f),f.width*.82f,.148f,ink);
            }
        }
        for(auto &c:plan.cells){
            if(c.solid())continue;
            patch(c.p,c.w-.041f,c.d-.06f,c.base>0?upper:c.inside()?entryTile:lane);
            if(c.stair()){
                patch(c.p,c.w-.081f,c.d-.106f,riser);
                for(int k=-2;k<3;k++){
                    V at=c.p+c.uphill*(k*c.run()*.152f);
                    patch(at,c.uphill.x?.135f:1.91f,c.uphill.x?3.31f:.13f,ink);
                }
            }
        }
        for(auto &b:plan.walls){
            if(plan.sky&&b.p.y>1.82f)continue;
            if(b.type==route::Freight||b.type==route::Barrier||b.type==route::Building||
               b.type==route::Jamb||b.type==route::Counter||b.type==route::Guard||
               b.type==route::Curb||b.type==route::Pier)patch(b.p,max(b.w,.18f),b.d,ink);
        }
        V dest=g.destination();
        float gx=sx(dest.x),gy=sy(-dest.z);
        rect(gx-.012f,gy-.012f,.024f,.024f,g.secured?blue:amber);
        rect(gx-.006f,gy-.006f,.012f,.012f,ink);
        V at=g.body(),forward=norm(route::flat(-display.head.z));
        float px=sx(at.x),py=sy(-at.z);
        rect(px-.011f,py-.011f,.022f,.022f,ink);
        rect(px-.007f,py-.007f,.014f,.014f,white);
        for(int j=0;j<=4;j++)rect(px+forward.x*j*.0049f-.0021f,py-forward.z*j*.0049f-.0021f,.0049f,.0049f,white);
        for(int j=0;j<3;j++){
            float left=.144f+j*.128f;
            rect(left,-.262f,.014f,.014f,j==0?entryTile:j==1?upper:riser);
            label(left+.022f,-.262f,j==0?"ROOM":j==1?"UPPER":"STAIRS",.013f,white);
        }

        if(brief&&g.canMod()){
            plate(-.397f,width,.077f);
            for(int i=0;i<3;i++){
                float mid=(i-1)*width*.653f;
                bool active=i==g.choiceMod;
                if(active){
                    rect(mid-width*.317f,-.395f,width*.634f,.072f,M(0x173541,Flat));
                    rect(mid-width*.317f,-.395f,width*.634f,.005f,amber);
                }
                string head=(vr?(active?"Y   ":""):std::to_string(i+1)+"   ")+string(modName(i));
                label(mid,-.35f,head,.0148f,active?amber:blue,true);
                label(mid,-.378f,modText(i,g.rank(i)),.0148f,active?white:blue,true);
            }
        }else{
            plate(-.371f,width,.051f);
            string text=vr?"GRIPS   L PULL   R RECALL     CLICKS   L JET   R REFLEX":
                "R  RECALL    F  REFLEX    G  PULL    V  STRIKE    C  JET    SHIFT  DASH";
            if(g.orbital())text=vr?"Y / B  THRUST     L CLICK  BOOST     GRIP  HOLD":"Y / B  THRUST   SHIFT  BOOST   C  BRAKE   G / R  GRIP";
            label(0,-.355f,text,vr?.014f:.016f,blue,true);
        }
        if(g.warrant()>=0){
            auto &warrant=warrants[g.warrant()];
            plate(.349f,.416f,.059f);
            label(0,.374f,"WANTED   /   "+string(warrant.name)+"    ALIVE   "+std::to_string(warrant.price)+" CR",.017f,amber,true);
        }
    }else if(g.ended()){
        bool won=g.phase==Phase::Won,publicLog=(g.choices&4)!=0;
        float x=-.46f;
        plate(-.29f,.515f,.58f);
        label(x,.201f,won?(g.project?"CONTRACT CLOSED":"VOSS ELIMINATED"):"SIGNAL LOST",.042f,won?blue:red);
        label(x,.135f,won?(g.project?story::caps(g.project->title):(publicLog?"THE CITY HEARD HIM":"A CLEAN RECEIPT")):(g.hull?"ARMOR BREACHED":"SHUTTLE DESTROYED"),.021f,amber);
        string end=publicLog?
            "Nell plays the recorder over the market speakers. At dawn, the families of Pier Nine walk into the exchange carrying their deeds. No one asks for a receipt.":
            "Iron Civic pays in full and seals the recording. At dawn, Nell finds a new eviction notice under the door. The paper is perfectly dry.";
        if(won&&g.project)end=g.project->ending;
        if(!won)end="The last checkpoint is intact. Reloading restores your armor, shield and ammunition.";
        textLines(x,.063f,end,.018f,white,47);
        label(x,-.149f,story::clockText(g.elapsed)+"   /   "+std::to_string(g.kills)+" KILLS   /   "+std::to_string(g.credits)+" CR",.017f,blue);
        label(x,-.185f,"STYLE   "+std::to_string(g.stylePoints)+"   /   BEST   X"+std::to_string(g.bestCombo),.016f,amber);
        if(won){
            label(x,-.21f,g.project?"FIELD CONTRACT   /   END":"BLACK TIDE   /   END",.017f,amber);
            label(x,-.255f,"MATERIALS  POLY HAVEN    SOUND  KENNEY    CREDITS.MD",.0135f,white);
        }
        else if(!g.delay)label(x,-.239f,trigger+"   RETRY",.021f,amber);
    }else{
        if(g.fighting()||choice){
            if(!vr){
                for(int j=0;j<4;j++){
                    m.f=base.rotateZ(pi*.5f*j+pi*.25f*(g.hit>0));
                    m.box({.017f,0,0},{.011f,.0037f,.0001f},shade);
                    m.box({.017f,0,0},{.008f,.0018f,.0001f},g.hit>0?amber:white);
                }
                m.f=base;rect(-.0016f,-.0016f,.0032f,.0032f,white);
            }
            if(g.guarding){
                for(int j=0;j<44;j++){
                    m.f=base.rotateZ(j*pi/22);
                    m.box({.297f,0,0},{g.block?.009f:.003f,.031f,.001f},blue);
                }
                m.f=base;
            }
        }
        if(choice){
            label(0,h-.023f,g.act()==2?"THE RECORDING":"WHO GETS THE CARGO",.032f,amber,true);
            plate(-h-.016f,.51f,.128f);
            textLines(-.481f,-h+.069f,g.act()==2?
                "Expose Iron Civic and forfeit the fee. Or collect 80000 credits and let them bury the recording.":
                "Rescue civilians for 20 extra armor. Or deliver the cargo for 5000 credits and 12 extra rounds per pickup.",.016f,white,53);
            label(0,-h-.004f,"AIM AND "+trigger+"   /   CHOOSE ONE",.014f,amber,true);
        }else{
            float sz=vr?.021f:.018f;
            string heading=g.drill>=0?("KITE   /   DRILL   "+two(g.drill+1)+" OF 06"):
                (g.body().z<-18.f?story::caps(g.location()):story::caps(g.chapter().view));
            float panelWidth=.025f+max(heading.size()*.016f,job.size()*sz*1.067f);
            rect(-w-.012f,h-.061f,panelWidth,.083f,shade);
            rect(-w-.012f,h-.061f,.004f,.083f,amber);
            label(-w,h-.004f,heading,.015f,amber);
            label(-w,h-.047f,job,sz,white);
            // Heading relative arrow to the next visible turn, with the full
            // walkable distance instead of the straight distance through walls.
            M ink=g.secured?blue:amber;
            V f=norm(route::flat(-display.head.z)),side=cross(f,Y);
            float angle=atan2f(dot(g.bearing,side),dot(g.bearing,f));
            string action=g.actionText();
            bool forward=g.drill<0&&action=="ADVANCE";
            float cx=w-(forward?.124f:.256f),cy=h-.018f;
            rect(cx-.045f,h-.061f,forward?.186f:.319f,.083f,shade);
            m.f=base.at({cx,cy,0}).rotateZ(-angle);
            m.beam({0,-.018f,0},{0,.021f,0},.004f,.004f,ink);
            for(float s:{-1.f,1.f})m.beam({.016f*s,.003f,0},{0,.022f,0},.004f,.004f,ink);
            m.f=base;
            string metres=std::to_string(int(ceilf(g.remaining)))+" M";
            if(g.drill>=0){
                label(cx+.041f,cy+.006f,g.wonDrill?"PASSED":"PRACTICE",.017f,ink);
                metres=vr?"A RESET   Y NEXT":"E RESET   Q NEXT";
            }else if(!forward)label(cx+.041f,cy+.006f,action,.017f,ink);
            label(cx+.041f,cy-(forward?.008f:.026f),metres,g.drill>=0?.012f:.018f,white);
            // Warn only on imminent, unobstructed attacks outside the
            // forward view. The HUD never reveals someone through cover.
            for(int s:{-1,1}){
                float risk=1.1f;bool rear=false;int heightCue=0;
                for(auto &d:g.drones)if(d.enemy()&&d.line&&d.next<risk){
                    V q=norm(route::flat(d.pos-display.head.p));
                    if(dot(q,f)>.62f||(dot(q,side)>0?1:-1)!=s)continue;
                    risk=d.next;rear=dot(q,f)<-.46f;
                    float rise=d.pos.y-display.head.p.y;
                    if(g.plan.sky)heightCue=rise>2?1:rise<-2?-1:0;
                }
                if(risk<1.1f){
                    float x=s*(w-.072f);
                    if(heightCue)label(x,.052f,heightCue>0?"ABOVE":"BELOW",.016f,red,true);
                    label(x,-.061f,rear?"BEHIND":s<0?"LEFT":"RIGHT",.016f,red,true);
                    for(float k:{-1.f,1.f}){
                        m.beam({x-.017f*s,.024f*k,0},{x+.014f*s,0,0},.007f,.007f,red);
                    }
                }
            }
            label(-w,-h+.042f,"ARMOR  "+std::to_string(g.health),sz,g.health<30?red:white);
            label(-w,-h-.009f,g.guarding?"SHIELD ON":g.drained?"VENTING":"SHIELD",sz*.85f,blue);
            for(int j=0;j<10;j++){
                float x=-w+.022f*j;
                rect(x,-h+.018f,.019f,.012f,shade);
                rect(x,-h+.018f,.019f*sat(g.health*10.f/g.maxArmor()-j),.012f,g.health>30?white:red);
                rect(x,-h-.03f,.019f,.008f,shade);
                rect(x,-h-.03f,.019f*sat(g.energy*10-j),.008f,blue);
            }
            if(g.secured){
                label(0,h-.111f,g.slot()==4?"REACH EXTRACTION":"MOVE TO THE CYAN GATE",.0165f,blue,true);
            }else if(g.radio>0){
                plate(-.275f,.482f,.126f);
                textLines(-.462f,-.187f,string(g.scene().speaker)+"   /   "+g.scene().line,.0158f,white,54);
            }else if(g.nearAlarm()){
                label(0,-.195f,vr?"A   CUT ALARM":"E   CUT ALARM",.021f,amber,true);
            }else if(!g.alarmed&&!g.jammed&&g.body().z< -9.4f){
                label(0,-.206f,g.plan.side>0?"OPTIONAL   ALARM ON RIGHT":"OPTIONAL   ALARM ON LEFT",.016f,amber,true);
            }else if(g.onSite&&g.job()==story::Hunt){
                label(0,-.187f,"HOLD ZONE   "+two(int(g.scan*100/2.6f))+" PCT",.018f,blue,true);
                rect(-.131f,-.214f,.262f,.009f,shade);rect(-.131f,-.214f,.262f*g.scan/2.6f,.009f,amber);
            }else if(g.job()==story::Code&&g.has(Panel)){
                float x=-.037f*float(g.sequence.size()-1);
                for(int i=0;i<int(g.sequence.size());i++){
                    label(x,h-.113f,string(1,g.sequence[i]),.038f,i<g.chain?blue:i==g.chain?amber:white,true);
                    if(i==g.chain)rect(x-.018f,h-.128f,.036f,.005f,amber);x+=.074f;
                }
                label(0,-.214f,g.inRange()?"TAP EACH DIGIT":"MOVE TO LINK ZONE",.017f,white,true);
            }else if(g.job()==story::Trace&&g.has(Panel)){
                plate(-.268f,.485f,.131f);
                textLines(-.461f,-.182f,g.scene().line,.016f,white,51);
            }else if(g.job()==story::Scan&&g.has(Panel)){
                label(0,-.207f,"TRACK CORE   "+two(int(g.scan*100/5.2f))+" PCT",.018f,blue,true);
            }else if(g.job()==story::Convoy&&g.onSite){
                label(0,h-.101f,"SHUTTLE   "+two(g.hull),.021f,g.hull<=3?red:amber,true);
            }else if(g.job()==story::Duel&&g.onSite){
                for(auto &d:g.drones)if(d.kind==Rig){
                    label(0,h-.093f,g.has(Lock)?"BREAK GOLD LOCKS":g.scene().key,.019f,amber,true);
                    rect(-.20f,h-.12f,.4f,.011f,shade);rect(-.20f,h-.12f,.4f*d.hp/d.maxHP,.011f,g.has(Lock)?blue:red);
                }
            }

        }
        if(!choice){
            int index=g.selection();
            if(index>=0&&!g.nearAlarm()){
                string drop=(vr?"A  TAKE ":"E  TAKE ")+weaponName(g.drops[index].weapon);
                label(0,-h+.076f,drop,.0155f,amber,true);
            }
            string active=weaponName(g.equipped)+"  "+(g.equipped?two(g.ammo):"INF");
            float wx=w-.246f;
            label(wx,-h+.021f,active,.014f,white);
            if(g.carried)label(wx,-h-.009f,(vr?"Y  ":"Q  ")+weaponName(g.equipped?0:g.carried),.0124f,blue);
        }
        if(g.fighting()){
            auto &k=g.kit;
            M mint(0x79ffba,Flat);
            float row=-h+.088f;
            for(int j=0;j<2;j++){
                float y=row+.029f*j;
                float amount=j?k.reflex:g.orbital()?sat(1-g.drift.cooldown/(g.comfort==Mode::Comfort?1.6f:1.25f)):k.fuel;
                M color=j?(k.slow?mint:amount>=.5f?amber:white):blue;
                label(-w,y,j?(k.slow?"SLOW":"REFLEX"):g.orbital()?"BOOST":"JET",.012f,color);
                rect(-w+.097f,y,.119f,.009f,shade);
                rect(-w+.097f,y,.119f*sat(j&&k.slow?k.slow/(3.86f+g.nerve*.42f):amount),.009f,color);
            }
            if(g.orbital()){
                auto speed=int(length(g.drift.velocity)*10+.5f);
                string state=g.drift.held()?"GRIPPED":std::to_string(speed/10)+"."+std::to_string(speed%10)+" M/S";
                label(w-.186f,row,state,.013f,g.drift.held()?mint:blue);
            }else if(!g.equipped||!k.rounds.empty()){
                float left=w-.231f;
                label(left,row,"RECALL",.012f,blue);
                for(int i=0;i<4+min(2,g.mag);i++)rect(left+.103f+i*.021f,row,.014f,.013f,i<int(k.rounds.size())?amber:shade);
            }
            if(k.style.show>0){
                string text=std::to_string(k.style.chain)+"X   "+k.style.label;
                label(w-.149f,h-.109f,text,min(.016f,.311f/text.size()),k.style.chain>=3?mint:amber,true);
            }
            if(k.caption>0&&k.spoke>=0){
                auto &line=phrases[k.spoke];
                string who=line.role==3?"FINCH":line.role==4?"SYNTH":line.role==5?"VOSS":"CREW";
                string caption=who+"   /   "+story::caps(line.text);
                float size=min(vr?.0148f:.017f,(vr?.54f:.768f)/caption.size());
                float span=caption.size()*size*.546f+.014f;
                rect(-span,-h+.007f,2*span,.043f,shade);
                label(0,-h+.019f,caption,size,line.role==3?blue:white,true);
            }
            string call;
            if(k.carriedCell>=0)call="RELEASE   /   THROW";
            else if(k.catchPower)call=vr?"RELEASE LEFT TRIGGER   /   RETURN":"RELEASE RMB   /   RETURN";
            else if(display.recall&&!k.rounds.empty())call="RELEASE   /   RECALL";
            else if(g.plan.sky&&g.comfort!=Mode::Comfort&&!k.flight&&k.fuel>=.52f&&!k.lift){
                auto &s=g.plan.sky;V foot=g.body();
                if(foot.y<.1f&&fabsf(foot.x)<1.45f&&s.v(foot)>-10.65f&&s.v(foot)<-s.width*.5f-.72f)
                    call=vr?"L CLICK   /   BRIDGE":"C   /   BRIDGE";
                if(foot.y>1&&s.bridge(foot)&&fabsf(foot.x)<2.39f)
                    call=vr?"L CLICK   /   ROOF":"C   /   ROOF";
            }
            if(g.drill>=0)call=g.lesson(vr);
            if(!call.empty())label(0,-.125f,call,min(.016f,.81f/call.size()),mint,true);
            if(k.mark>=0)label(-w,h-.096f,"WARRANT   /   "+string(warrants[k.mark].name),.013f,amber);
            if(k.slow)label(0,.285f,"REFLEX   "+std::to_string(int(k.slow))+"."+std::to_string(int(k.slow*10)%10)+" S",.015f,mint,true);
        }
        if(g.feedback>0)label(0,.143f,g.notice,min(.02f,.85f/max(1.f,float(g.notice.size()))),amber,true);
    }
    if(g.savingFailed)label(0,.365f,"SAVE FAILED   CHECK FOLDER",.018f,red,true);
    if(vr&&!display.tracked)label(0,-.36f,"CHECK RIGHT CONTROLLER",.018f,amber,true);
    m.f={};
}
}
