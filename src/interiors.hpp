// SPDX-License-Identifier: MIT
#pragma once
// Included in namespace places. These details live on the matching physical
// floor, ceiling and doorway volumes in route::Plan.
// A recessed equipment bay on the actual face of a solid wall. Keep fixtures
// inside the player's clearance envelope and above the floor of this room.
void fitting(Mesh&m,const Game&g,Frame frame,int style,M light,M paint){
    m.f=frame;
    const int n=g.mission();
    const M darkGlass(0x12232a,Glass),iv(0xe9dabe,Paint),blueGlass(0x175672,Glass);
    M readout=g.act()==2?skyLamp:g.act()==0?arc:mint;
    m.plate({0,1.712f,.034f},{2.17f,2.59f,.119f},.16f,basalt,.03f);
    m.plate({0,1.74f,.11f},{1.97f,2.28f,.058f},.114f,darkGlass);
    m.box({0,2.817f,.156f},{1.71f,.047f,.041f},light);
    for(float k:{-1.f,1.f}){
        m.box({k*.99f,1.21f,.15f},{.048f,.847f,.037f},paint);
        m.box({k*.98f,2.42f,.149f},{.072f,.51f,.041f},zinc);
    }
    if(n==5||n==7){
        // Backlit restaurant menu or refrigerated dispensary.
        const char* menu[]={"SHIO","TONKOTSU","MISO","TANTAN"};
        const char* bins[]={"WATER","OXYGEN","PLASMA","ICE"};
        m.text({0,2.393f,.155f},n==5?"NORI   24":"COLD  /  07",.159f,light,.146f,true);
        for(int j=0;j<4;j++){
            float y=2.08f-.343f*j;
            m.box({0,y-.172f,.151f},{1.61f,.018f,.011f},zinc);
            m.text({-.69f,y-.06f,.153f},(n==5?menu:bins)[(style+j)%4],.095f,iv,.143f);
            m.text({.48f,y-.06f,.154f},two(10+(style+j)*2),.113f,readout,.134f);
        }
        m.box({0,.66f,.161f},{1.91f,.088f,.196f},iron);
        for(int j=-4;j<=4;j++){
            float x=j*.191f;
            m.tube({x,.711f,.186f},{x,.914f,.186f},.063f,(j+style)%3==0?paint:iv,7);
            m.tube({x,.776f,.186f},{x,.823f,.186f},.065f,style%2?darkGlass:rust,7);
        }
    }else if(n==8||n==11){
        // A diagnostic monitor and lines of berth indicators.
        m.text({0,2.327f,.152f},n==8?"TRIAGE":"CREW  "+two(style+1),.176f,light,.119f,true);
        for(int k=-1;k<=1;k++){
            float y=1.68f+.357f*k;
            if(n==8)for(int i=0;i<18;i++){
                auto pulse=[&](int j){int t=(j+style*2+k+15)%9;return V{-.81f+j*.09f,y+(t==4?.155f:t==5?-.092f:t==3?.051f:0),.159f};};
                m.beam(pulse(i),pulse(i+1),.015f,.017f,k==0?readout:light);
            }else for(int i=0;i<7;i++){
                m.plate({-.751f+i*.249f,y,.157f},{.22f,.276f,.049f},.031f,iron);
                m.box({-.751f+i*.249f,y-.064f,.192f},{.12f,.032f,.012f},(i+style+k)%3?red:readout);
            }
        }
        m.box({0,.987f,.145f},{1.71f,.047f,.041f},light);
    }else if(n==3||n==6||n==9||n==13){
        const char *name=n==3?"CIVIC":n==6?"SKYCAB":n==9?"ORBITAL":"BROADCAST";
        m.text({0,2.352f,.157f},name,.164f,light,.139f,true);
        for(int j=0;j<5;j++){
            float y=2.034f-j*.236f;
            m.box({-.207f,y,.16f},{1.21f,.136f,.026f},blueGlass);
            for(int h=0;h<3;h++)m.box({-.74f+.403f*h,y,.178f},{.107f+.071f*((j+h+style)%3),.034f,.012f},h?iv:light);
            m.text({.644f,y-.054f,.15f},two(style*6+j),.121f,j==1?light:readout,.12f,true);
        }
    }else{
        // Pressure gauges, machinery and a powered hub on the wreck.
        for(int j=-1;j<=1;j++){
            float x=j*.61f;
            m.tube({x,.652f,.168f},{x,1.532f,.168f},.091f,j?iron:paint,7);
            m.tube({x,.958f,.168f},{x,1.023f,.168f},.108f,zinc,7);
        }
        m.tube({0,1.889f,.143f},{0,1.889f,.214f},.65f,iron,19);
        cast::ring(m,{0,1.889f,.221f},.513f,.036f,light,20,.42f,4.91f);
        for(int i=0;i<12;i++){
            float v=i*.5236f;
            V k={sinf(v),cosf(v),0},p={0,1.889f,.228f};
            m.beam(p+k*.35f,p+k*.427f,.03f,.029f,iv);
        }
        m.text({0,1.793f,.223f},two(style+n+1),.191f,readout,.122f,true);
        m.box({0,.64f,.172f},{1.73f,.089f,.114f},black);
    }
    m.f={};
}
void approach(Mesh&m,const Game&g,M light,M paint){
    int mode=g.plan.approach;
    float s=g.plan.side;
    if(!mode)return;
    M lining(g.act()==1?0x45203c:0x46515c,Steel);
    m.f={};
    if(mode==1){
        // A pair of pedestrian crossings, one marked with the next waypoint.
        for(int j:{0,1}){
            float z=-3.8f-j*7.72f;
            m.box({0,4.16f,z},{9.74f,.27f,2.52f},basalt);
            for(int k=-9;k<=9;k++)m.box({k*.461f,4.84f,z+1.2f},{.056f,1.26f,.058f},iron);
            m.box({0,5.51f,z+1.2f},{9.28f,.117f,.117f},paint);
            for(int k:{-1,1})m.box({k*2.17f,3.987f,z},{3.81f,.061f,.212f},light);
            if(!j)sign(m,{0,4.85f,z+1.39f},g.plan.district,.312f,light);
        }
    }else if(mode==2){
        // Arcade with two solid shop walls along a covered approach.
        m.box({0,3.96f,-5.3f},{8.11f,.251f,16.58f},lining);
        for(int j=0;j<6;j++){
            float z=1.38f-j*2.57f;
            m.box({0,3.724f,z},{8.12f,.23f,.197f},iron);
            for(int k:{-1,1}){
                m.box({k*2.04f,3.573f,z},{2.44f,.054f,.177f},j%3?light:skyLamp);
                m.box({k*3.917f,1.921f,z},{.217f,3.871f,2.588f},lining);
                fitting(m,g,Frame{{k*3.797f,0,z}}.rotateY(-k*pi*.5f),j,light,paint);
            }
        }
        sign(m,{0,3.29f,-4.79f},g.plan.district,.271f,light);
    }else if(mode==3){
        // Pressure doors and rib collars over a partially enclosed gallery.
        for(int j=0;j<5;j++){
            float z=-1.61f-j*3.09f;
            m.box({0,4.823f,z},{8.36f,.53f,.61f},iron);
            for(float k:{-1.f,1.f}){
                m.beam({k*4.08f,2.61f,z},{k*2.63f,4.9f,z},.485f,.48f,basalt);
                m.beam({k*4.08f,2.64f,z+.25f},{k*2.63f,4.93f,z+.25f},.051f,.06f,light);
                m.box({k*3.95f,1.32f,z},{.32f,2.69f,.491f},paint);
            }
            if(j==1||j==3)sign(m,{0,4.53f,z+.47f},"BAY  "+two(g.index+j),.343f,light);
        }
    }else{
        for(int j=-2;j<=2;j++){
            float x=s*(1.66f+j*.74f);
            m.tube({x,3.91f,.91f},{x,3.91f,-14.35f},.274f,j==0?paint:iron,9);
            for(int k=0;k<5;k++){
                float z=-k*2.97f;
                m.tube({x,3.91f,z},{x,3.91f,z-.171f},.323f,k%2?light:basalt,9);
            }
        }
        for(int j=0;j<5;j++){
            float z=-.42f-j*3.11f;
            m.box({s*1.69f,3.49f,z},{4.28f,.181f,.213f},iron);
            m.beam({s*3.82f,2.16f,z},{s*2.84f,3.49f,z},.16f,.15f,paint);
        }
    }
}

void architecture(Mesh&m,const Game&g){
    const auto &plan=g.plan;
    const int n=g.mission(),act=g.act();
    const bool night=act==1,ship=act==2;
    const unsigned accent[]={0xffb64c,0xff6030,0x55eebb,0xffd697,0x82caff,
        0xff298a,0xff9828,0x42deff,0x39ffae,0xaf80ff,
        0xff5023,0x67bfff,0xff7730,0x1fd4d1,0xff2617};
    const M light(accent[n],Lamp,4.8f), enamel(accent[n],Paint),cool=night?aqua:skyLamp;
    const M tile(night?0x986c53:ship?0x4c545d:0x737779,Deck);
    const M wall(ship?0x4f5964:night?0x553648:0x99968c,ship?Steel:Cement);
    const M smoked(0x123349,Glass),warm(0xffae61,Lamp,3.7f);
    const char *brands[]={"CIVIC WATER","K 60","R F","TITLE CO","LIFT 04","NORI","CAB 24","ICE","MED 24","DEPART","BREACH","IN MEMORIAM","ROTARY","UPLINK","VOSS"};
    Rng r{831313u+g.index*71u};
    approach(m,g,light,enamel);
    int fixture=0;
    for(auto &a:plan.cells){
        V p=a.p;float w=a.w,d=a.d;
        m.f={};
        if(a.code=='#')continue;
        if(a.code=='o'){
            m.box(p-Y*8.4f,{w,.18f,d},smoked);
            for(int j=0;j<4;j++){
                V q=p-Y*(1.26f+j*1.83f);
                m.box(q,{w,.27f,.27f},iron);
                m.box(q+Z*.149f,{.87f,.047f,.023f},j==0?light:cool.scaled(.2f));
                m.tube(q-X*.85f,q-X*.85f-Y*1.86f,.14f,zinc,7);
            }
            continue;
        }
        if(a.stair()){
            // The eye follows a continuous pitch-free ramp through the tread
            // centres. Visible risers and projectile tests use the same 16 steps.
            m.f=facing(p,-a.uphill);
            float width=a.uphill.x?d:w,depth=a.run(),u=depth/16,dy=plan.rise/16;
            for(int i=0;i<16;i++){
                float z=(7.5f-i)*u,h=dy*(i+.5f);
                m.box({0,h*.5f,z},{width,h,u},basalt);
                m.box({0,h-.021f,z},{width-.05f,.041f,u-.012f},M(0x899299,Deck));
                m.box({0,h-.019f,z+u*.48f},{width-.092f,.047f,.024f},i%4==0?enamel:zinc);
                for(float s:{-1.f,1.f})m.box({s*(width*.5f-.24f),h-.038f,z+u*.519f},{.22f,.033f,.012f},i%2?ivory:cool);
            }
            for(float s:{-1.f,1.f}){
                float x=s*(width*.5f-.105f);
                V lo={x,.95f,depth*.5f},hi={x,.95f+plan.rise,-depth*.5f};
                m.beam(lo,hi,.068f,.075f,enamel);
                m.beam(lo-Y*.061f,hi-Y*.061f,.034f,.038f,light);
                for(int i=0;i<=4;i++){
                    V at=lerp(lo,hi,i*.25f);
                    m.box(at-Y*.49f,{.05f,1.08f,.082f},iron);
                }
            }
        }else{
            m.f=Frame{p+Y*a.base};
            m.box({0,-.198f,0},{w,.296f,d},iron);
            for(int i=0;i<4;i++)for(int j:{-1,1}){
                V t={j*w*.25f,-.039f,(i-1.5f)*d*.25f};
                m.box(t,{w*.5f-.009f,.078f,d*.25f-.012f},
                    (a.inside()?tile:M(night?0x384e5b:0x69707a,Deck)).scaled(r.range(.88f,1.1f)));
                if(j>0&&i%2==0)m.box(t+V{.437f,.041f,.5f},{.164f,.008f,.021f},black);
            }
            if(a.base>0&&!a.inside()){
                for(int k:{-1,1}){
                    m.box({k*1.18f,.003f,0},{.107f,.009f,4.79f},black);
                    m.box({k*1.18f,.009f,0},{.028f,.008f,4.62f},yellow);
                }
            }
        }
        // Dress exposed upper-storey firewall faces above the shop window band.
        if(a.base>0){
            for(V axis:{-Z,Z,X,-X}){
                V edge=p+axis*(axis.x?w*.5f:d*.5f);
                auto neighbor=plan.cell(edge+axis*.15f);
                if(!neighbor)continue;
                bool solid=neighbor->code=='#';
                if(!solid&&!(a.inside()&&(neighbor->stair()?fabsf(dot(neighbor->uphill,axis))<.1f:neighbor->base!=a.base)))continue;
                V base=edge-axis*(solid?.022f:.103f)+Y*a.base;
                fitting(m,g,facing(base,-axis),fixture++%6,light,enamel);
            }
        }
        if(!a.inside())continue;
        m.f=Frame{p+Y*(a.stair()?plan.rise:a.base)};
        m.box({0,3.58f,0},{w,.14f,d},basalt);
        for(int k:{-1,1}){
            m.box({0,3.485f,k*1.17f},{w-.06f,.081f,2.27f},wall);
            m.box({k*.96f,3.382f,0},{.115f,.154f,d},iron);
            m.box({k*.73f,3.391f,0},{.066f,.109f,d},zinc);
            m.box({k*.92f,3.284f,0},{.03f,.027f,3.74f},k>0?light:cool);
        }
        if(n==5||n==6){
            for(int j=-1;j<2;j++){
                V q={.46f,3.27f,j*1.17f};
                m.tube(q,q-Y*.43f,.024f,black,6);
                m.tube(q-Y*.32f,q-Y*.72f,.145f,j?warm:rose,9);
                for(int k=0;k<4;k++)m.tube(q-Y*(.317f+k*.13f),q-Y*(.34f+k*.13f),.151f,black,9);
            }
        }else{
            m.box({0,3.32f,0},{.57f,.153f,1.87f},black);
            for(int j=-1;j<2;j++)m.box({j*.144f,3.229f,0},{.082f,.063f,1.68f},j?cool:light);
            if(ship)m.cable({-.8f,3.43f,1.94f},{.18f,3.44f,.19f},.56f,.031f,rust);
        }
    }
    for(auto &door:plan.doors){
        m.f=facing(door.p,door.front);
        const float w=door.span;
        for(int k:{-1,1}){
            m.box({1.01f*k,1.31f,0},{.106f,2.62f,.37f},black);
            m.box({1.011f*k,1.37f,.203f},{.036f,2.38f,.044f},light);
            m.box({1.011f*k,1.37f,-.201f},{.036f,2.38f,.044f},cool);
            if(w>3){
                m.plate({1.72f*k,1.44f,.131f},{1.06f,1.73f,.06f},.076f,smoked);
                for(int j=0;j<8;j++)m.box({1.72f*k,.76f+.15f*j,.185f},{1.03f,.034f,.04f},j==0?light:zinc);
                m.box({1.72f*k,1.57f,-.129f},{1.06f,1.83f,.061f},enamel);
                m.box({1.72f*k,1.63f,-.181f},{.97f,1.53f,.04f},basalt);
                for(int j=0;j<7;j++)m.box({1.72f*k,1.12f+j*.146f,-.214f},{r.range(.19f,.69f),.038f,.03f},j==5?cool:ivory);
            }
        }
        m.box({0,3.054f,0},{1.96f,.889f,.23f},wall);
        m.box({0,2.592f,0},{2.13f,.128f,.411f},black);
        m.box({0,2.511f,0},{1.71f,.043f,.087f},cool);
        sign(m,{0,3.012f,.208f},brands[n],min(.279f,2.03f/float(string(brands[n]).size())),light);
        m.f=m.f.rotateY(pi);
        m.text({0,2.89f,.124f},"EXIT  /  "+two(g.index+1),.156f,ivory,.14f,true);
        m.box({0,.009f,0},{1.93f,.018f,.38f},zinc);
        m.box({0,.021f,0},{1.92f,.011f,.043f},light);
    }
    for(auto&b:plan.walls){
        m.f=Frame{b.p};
        if(b.type==route::Jamb||b.type==route::Building){
            m.box({0,b.h*.5f,0},{b.w,b.h,b.d},wall);
            if(b.type==route::Building){
                for(float y:{.18f,1.03f,b.h-.26f})
                    m.box({0,y,0},{b.w+.023f,.081f,b.d+.023f},y>1&&y<2?enamel:iron);
                float span=max(b.w,b.d);
                m.f=m.f.rotateY(b.d>b.w?pi*.5f:0);
                for(int face=0;face<2;face++){
                    m.f=m.f.rotateY(pi);
                    float z=min(b.w,b.d)*.5f;
                    m.plate({0,1.79f,z},{span*.81f,1.19f,.078f},.104f,basalt);
                    m.box({0,1.84f,z+.047f},{span*.74f,.857f,.041f},smoked);
                    for(int t=0;t<5;t++)m.box({0,1.58f+t*.12f,z+.074f},{span*r.range(.27f,.68f),.025f,.013f},t==1?light:zinc);
                }
            }
        }else if(b.type==route::Guard){
            float span=max(b.w,b.d);
            if(b.d>b.w)m.f=m.f.rotateY(pi*.5f);
            m.box({0,(b.h-.17f)*.5f,0},{span,b.h-.17f,.14f},iron);
            m.box({0,b.h-.034f,0},{span,.072f,.144f},enamel);
            m.box({0,b.h-.077f,0},{span-.16f,.029f,.145f},light);
            for(float k:{-.46f,0.f,.46f})m.box({k*span,b.h-.135f,0},{.086f,.276f,.15f},zinc);
        }else if(b.type==route::Counter){
            m.plate({0,.51f,0},{1.24f,1.02f,.814f},.07f,night?M(0x894530,Paint):basalt,.036f);
            m.box({0,1.019f,0},{1.28f,.067f,.847f},ivory);
            m.box({0,.885f,.411f},{1.16f,.053f,.014f},light);
            m.box({0,.53f,.412f},{1.12f,.487f,.019f},black);
            m.text({0,.46f,.43f},brands[n],min(.16f,.88f/float(string(brands[n]).size())),light,.129f,true);
            if(n==5){
                for(int j:{-1,0,1}){
                    V q={j*.34f,1.062f,.05f};
                    m.tube(q,q+Y*.098f,.064f,ivory,10,.131f);
                    m.tube(q+Y*.095f,q+Y*.102f,.113f,rust,10);
                    for(int k:{-1,1})m.tube(q+Y*.107f,q+V{.071f*k,.31f,-.141f},.009f,black,4);
                }
            }else{
                m.box({.23f,1.147f,0},{.56f,.177f,.33f},iron);
                m.plate({.23f,1.345f,0},{.61f,.347f,.081f},.046f,black);
                m.box({.23f,1.358f,.051f},{.538f,.287f,.024f},smoked);
                for(int t=0;t<6;t++)m.box({.23f,1.268f+.031f*t,.071f},{r.range(.13f,.44f),.01f,.014f},t==3?light:cool);
            }
        }else if(b.type==route::Duct){
            m.box({0,b.h*.5f,0},{b.w,b.h,b.d},basalt);
        }
    }
    for(auto &b:plan.shell)if(b.type==route::Guard){
        m.f={};m.box(b.p+Y*(b.h*.5f),{b.w,b.h,b.d},iron);
    }
    m.f={};
}

// Both local origins share this sealed walk-through link. All wall details
// use the link id so that the two sides are identical at the change of origin.
void linkHall(Mesh&m,float depth,int id,M strip){
    auto a=Frame{route::point(0,depth+3.5f)};
    m.f=a;
    m.box({0,3.311f,0},{4,.202f,7},iron);
    m.box({0,-.121f,0},{3.76f,.283f,7},basalt);
    for(int j=-3;j<=3;j++){
        float z=float(j);
        m.box({0,.006f,z},{3.56f,.045f,.985f},M(0x66717b,Deck));
        m.box({0,3.16f,z},{3.42f,.118f,.95f},black);
        for(float s:{-1.f,1.f}){
            m.box({s*1.769f,1.55f,z},{.126f,3.04f,.971f},j%2?iron:basalt);
            for(float y:{.22f,1.13f,2.62f})m.box({s*1.68f,y,z},{.079f,.066f,.97f},y>1&&y<2?strip:zinc);
            m.box({s*1.49f,.033f,z},{.085f,.018f,.979f},yellow);
            m.box({s*.68f,3.054f,z},{.106f,.065f,.93f},j%2?skyLamp:iron);
            m.box({s*1.29f,2.971f,z},{.171f,.256f,1},rust);
            m.beam({s*1.72f,2.46f,z+.408f},{s*1.24f,3.18f,z+.408f},.155f,.132f,zinc);
        }
    }
    for(float s:{-1.f,1.f}){
        m.f=a.at({s*1.647f,1.82f,0}).rotateY(-s*pi*.5f);
        m.plate({},{3.03f,.854f,.073f},.083f,black);
        m.text({0,-.129f,.046f},"LINK  "+two(id),.302f,ivory,.132f,true);
        m.box({s*1.182f,.007f,.046f},{.134f,.63f,.023f},strip);
    }
    m.f=a;
    m.box({0,3.66f,3.49f},{3.76f,.91f,.28f},basalt);
    sign(m,{0,3.712f,3.693f},"TRANSFER  "+two(id),.231f,strip);
    m.f={};
}
void shutter(Mesh&m,float d,float open,M ink){
    if(open>=1)return;
    float y=3.23f*open;
    m.f=Frame{{0,y,-d}};
    for(int j=-1;j<=1;j+=2){
        m.box({j*.948f,1.614f,0},{1.9f,3.23f,.159f},iron);
        m.box({j*.96f,1.62f,0},{1.76f,2.95f,.171f},basalt);
        for(int i=0;i<8;i++)m.box({j*.98f,.43f+.319f*i,0},{1.38f,.256f,.201f},i==4?black:iron);
        m.box({j*.131f,1.64f,0},{.088f,2.93f,.221f},ink);
    }
    m.box({0,.12f,0},{3.88f,.139f,.217f},yellow);
    m.f={};
}
