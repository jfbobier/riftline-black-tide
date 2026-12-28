// SPDX-License-Identifier: MIT
#pragma once
// Included in namespace places. Window openings, the bridge soffit, all
// landings and each individual stair tread come from the simulation.
void skywalk(Mesh&m,const Game&g){
    const auto &t=g.plan.sky;
    if(!t)return;
    int n=g.mission();
    bool neon=g.act()==1,hull=g.act()==2;
    const float h=t.h,c=t.inner,side=t.hand;
    const M metal(hull?0x495562:0x56626b,Alloy),stripe(hull?0x933620:neon?0xbc3a62:0xf59927,Paint);
    const M cement(neon?0x584652:hull?0x445058:0xb2aaa0,hull?Steel:Cement);
    const M blackened(0x212630,Rubber),pane(0x1c4856,Glass);
    M hot=neon?(n%2?rose:orchid):hull?red:arc;
    M cool=neon?aqua:hull?skyLamp:mint;
    const char* name[]={"SPILLWAY","TURBINE","RELAY","CIVIC","ELEVATOR","KITE   28","TAXI","POLAR","SURGERY","CARGO",
        "HULL","BLACK BOX","RING","UPLINK","COMMAND"};
    Rng rng{18942u+g.index};
    m.f={};
    for(const auto&b:t.pieces){
        V p=b.p;
        bool cap=b.type==route::Slab,stair=b.type==route::Step;
        if(cap||stair){
            m.box(p+Y*(b.h*.5f-.018f),{b.w,b.h-.036f,b.d},basalt);
            M material(p.y+b.h>1.5f*h?0x737c84:neon?0x485869:0x7e8687,Deck);
            int rows=stair?1:int(ceilf(b.d/1.63f)),cols=stair?1:max(2,int(b.w/1.31f));
            float dx=b.w/cols,dz=b.d/rows;
            for(int i=0;i<rows;i++)for(int j=0;j<cols;j++){
                V a=p+V{(j+.5f)*dx-b.w*.5f,b.h-.019f,(i+.5f)*dz-b.d*.5f};
                m.box(a,{dx-.01f,.038f,dz-.009f},material.scaled(rng.range(.8f,1.13f)));
                if(!stair&&(i+j)%3==0)m.box(a+V{dx*.37f,.021f,dz*.31f},{.092f,.006f,.04f},black);
            }
            continue;
        }
        if(b.type==route::Casework){
            m.f=Frame{p};
            float w=b.w,d=b.d,y=b.h;
            m.plate({0,y*.5f,0},{w,y,d},.082f,metal,.031f);
            for(int i=0;i<4;i++){
                m.f=Frame{p}.rotateY(i*pi*.5f);
                float span=i%2?d:w,a=(i%2?w:d)*.5f;
                m.plate({0,y*.48f,a},{span*.83f,y*.66f,.05f},.064f,blackened);
                for(int j=0;j<6;j++)m.box({0,y*(.26f+j*.086f),a+.03f},{span*.69f,.043f,.041f},j==5?cool:metal);
                m.box({0,y*.89f,a},{span,.064f,.064f},stripe);
            }
            m.f={};continue;
        }
        bool rim=b.type==route::Parapet||b.type==route::Sill;
        bool bulk=b.type==route::Bulkhead;
        M skin=rim?metal:b.type==route::Pier||bulk?basalt:cement;
        m.box(p+Y*(b.h*.5f),{b.w,b.h,b.d},skin);
        float len=max(b.w,b.d),thick=min(b.w,b.d);
        m.f=Frame{p}.rotateY(b.w>b.d?0:pi*.5f);
        if(rim){
            m.box({0,b.h-.051f,0},{len,.113f,thick+.112f},blackened);
            m.box({0,b.h-.112f,0},{len-.029f,.034f,thick+.117f},b.type==route::Sill?cool:hot);
            int panels=max(1,int(len/1.21f));
            for(int i=0;i<panels;i++){
                float x=len*((i+.5f)/panels-.5f);
                m.box({x,b.h*.43f,0},{len/panels-.073f,b.h*.62f,thick+.021f},iron);
                m.box({x,b.h*.44f,0},{len/panels*.64f,.061f,thick+.029f},stripe);
            }
        }else{
            m.box({0,.105f,0},{len,.142f,thick+.052f},iron);
            m.box({0,b.h-.11f,0},{len,.171f,thick+.046f},metal);
            if(b.type==route::Lintel)m.box({0,.026f,0},{len*.85f,.044f,thick+.045f},cool);
            if(len>1&&b.h>1.76f){
                float y=min(b.h-.42f,2.33f);
                m.box({0,y,0},{len,.154f,thick+.028f},stripe);
                int panels=int(len/1.27f);
                for(int i=0;i<panels;i++){
                    float x=len*((i+.5f)/panels-.5f);
                    m.box({x,b.h*.5f,0},{.05f,b.h-.22f,thick+.076f},iron);
                    m.box({x,y-.23f,0},{.059f,.108f,thick+.079f},i%3?ivory:cool);
                }
            }
        }
        m.f={};
    }
    // A continuous beam and its inspection stripes identify the span from
    // its underside and both ends. Leave the middle open to see the street.
    for(int k:{-1,1}){
        m.f=Frame{t.at(0,k*t.width*.5f,h)}.rotateY(k>0?pi:0);
        m.box({0,-.224f,0},{2*c+.23f,.46f,.33f},blackened);
        m.box({0,-.431f,0},{2*c+.17f,.094f,.36f},metal);
        m.box({0,-.39f,.188f},{2*c-.12f,.039f,.028f},hot);
        for(int j=-7;j<=7;j++){
            m.beam({j*.402f-.135f,-.352f,.171f},{j*.402f+.103f,-.042f,.171f},.076f,.064f,j%2?stripe:metal);
        }
        sign(m,{0,.291f,.199f},name[n],.321f,k<0?hot:cool);
        for(float s:{-1.f,1.f}){
            m.box({s*(c-.19f),.696f,.04f},{.16f,1.88f,.27f},iron);
            m.box({s*(c-.19f),.94f,.186f},{.076f,.93f,.039f},cool);
        }
    }
    m.f={};
    for(int j=-3;j<=3;j++){
        V p=t.at(j*.913f,0,h-.353f);
        m.box(p,{.184f,.132f,t.width},iron);
        m.box(p-Y*.076f,{.081f,.039f,t.width*.81f},j%2?cool:skyLamp);
    }
    for(float z:{-.73f,.73f}){
        float v=z*t.width*.5f;
        m.box(t.at(0,v,h+.009f),{6.412f,.012f,.053f},ivory);
        for(int j=-6;j<=6;j++)m.box(t.at(.48f*j,v,h+.016f),{.243f,.015f,.069f},j%2?stripe:cool);
    }
    // Floor labels are attached to the physical building, not the viewer.
    for(int b:{1,-1}){
        float signX=b*side;
        float x=signX*t.divider;
        M lamp=b==1?hot:cool;
        auto tower=Frame{{x,0,-t.base-t.front+.114f}};
        m.f=tower;
        m.plate({0,h*.5f,.033f},{5.38f,h-.22f,.144f},.19f,metal,.034f);
        m.box({0,h*.46f,.126f},{4.92f,h*.72f,.051f},blackened);
        for(int j=0;j<13;j++)m.box({0,.521f+j*.181f,.156f},{4.52f,.14f,.073f},j==10?stripe:iron);
        m.text({0,1.07f,.21f},b>0?"A":"B",1.25f,ivory,.127f,true);
        m.box({0,h-.084f,.031f},{5.79f,.21f,.368f},black);
        m.box({0,h-.124f,.215f},{5.48f,.051f,.034f},lamp);
        for(int j=-1;j<2;j++){
            float xx=2.68f*j;
            m.box({xx,h*1.53f,.04f},{.19f,h*.93f,.147f},blackened);
            m.box({xx,h*1.53f,.137f},{.065f,h*.78f,.063f},lamp);
        }
        sign(m,{0,h*2-.415f,.154f},b>0?(neon?"NIGHT OFFICE":"OBSERVATION"):"ROOF ACCESS",.277f,lamp);
        m.box({0,h*2,.11f},{5.69f,.135f,.152f},metal);
        m.f={};
        // Tall rooftop masts and collector dishes are on the outside wall.
        V post=t.at(b*(t.outer+.06f),t.front+1.84f,h*2);
        m.tube(post,post+Y*5.62f,.073f,iron,9);
        for(float y:{2.8f,4.22f,5.42f}){
            m.beam(post+Y*y,post+Y*y-X*signX*.87f,.069f,.071f,zinc);
            m.box(post+Y*y,{.125f,.19f,.125f},red);
        }
        m.cable(post+Y*4.27f,t.at(b*t.outer,10.4f,h*2+2.53f),.96f,.029f,black);
        // Window jambs, floor bands, interior crossbeams and service wall.
        for(float v:{-5.63f,-1.07f,3.57f,8.37f,13.26f}){
            if(fabsf(v)>t.width*.5f){
                for(float y:{h,2*h}){
                    m.box(t.at(b*c,v,y-.114f),{.44f,.231f,4.53f},iron);
                    m.box(t.at(b*(c-.23f),v,y-.139f),{.041f,.043f,4.42f},lamp);
                }
            }
            for(int j=0;j<2;j++){
                // Skip open stairwells when putting fittings on the ceiling.
                float level=(j+1)*h;
                for(int k=0;k<2;k++){
                    V q=t.at(b*(4.67f+2.86f*k),v,level);
                    bool open=false;
                    for(auto &flight:t.stairs)if(fabsf(level-flight.end.y)<.1f&&flight.contains(q,1.18f))open=true;
                    if(open)continue;
                    m.box(q-Y*.321f,{1.74f,.159f,.612f},basalt);
                    for(float d:{-.18f,.18f})m.box(q+V{0,-.416f,d},{1.49f,.032f,.074f},d>0?skyLamp:lamp);
                }
            }
        }
        for(int j=0;j<9;j++){
            float v=t.front+1.53f+j*2.67f;
            for(int deck=0;deck<2;deck++){
                V p=t.at(b*(t.outer-.148f),v,deck*h);
                if(j%3==0)fitting(m,g,facing(p,-X*signX),j+deck,lamp,stripe);
                else{
                    m.f=facing(p,-X*signX);
                    m.plate({0,1.71f,.038f},{2.32f,2.63f,.135f},.122f,iron);
                    m.box({0,1.71f,.126f},{2.08f,2.24f,.039f},pane);
                    for(int k=0;k<8;k++)m.box({0,.814f+k*.241f,.164f},{1.94f,.133f,.053f},k==6?lamp:metal);
                }
            }
        }
        m.f={};
        // Lit roof edges and air-conditioning covers.
        for(int j=0;j<9;j++){
            V q=t.at(b*(t.outer-.179f),t.front+1.48f+j*2.721f,h*2+.57f);
            m.box(q,{.131f,.917f,2.61f},metal);
            m.box(q-X*signX*.083f,{.048f,.048f,2.41f},j%2?lamp:ivory);
        }
        for(float v:{-2.11f,2.11f,5.8f}){
            if(fabsf(v)<t.width*.5f)continue;
            m.box(t.at(b*c,v,1.09f*h),{.19f,.38f,.16f},stripe);
            if(neon){
                V q=t.at(b*(c-.34f),v,h*1.6f);
                m.tube(q,q+Y*.74f,.143f,hot,10);
                for(int j=0;j<4;j++)m.tube(q+Y*(j*.23f),q+Y*(j*.23f+.035f),.151f,metal,10);
            }
        }
    }
    m.f={};
    // The battered checkpoint at the far end directs traffic to the open
    // entrance. The opening is visible both from below and above the bridge.
    sign(m,t.at(0,11.96f,2.68f),"USE  BLOCK  A",.294f,hot);
    for(int j=0;j<19;j++){
        float x=(j-9)*.32f;
        m.beam(t.at(x,12.03f,.37f),t.at(x+.241f,12.03f,.85f),.151f,.098f,j%2?yellow:iron);
    }
    for(int k:{-1,1})m.beam(t.at(side*1.12f,12.03f,1.6f+k*.37f),t.at(side*1.63f,12.03f,1.6f),.101f,.106f,cool);
    m.f=Frame{t.at(c-.133f,t.entrance,0)}.rotateY(-side*pi*.5f);
    sign(m,{0,3.07f,.085f},"A   LOBBY",.217f,cool);
    for(float x:{-1.19f,1.19f}){
        m.box({x,1.319f,0},{.098f,2.676f,.157f},blackened);
        m.box({x,1.317f,.091f},{.051f,2.51f,.046f},cool);
    }
    m.f=Frame{t.endDoor};
    sign(m,{0,3.04f,.23f},"EXIT",.289f,cool);
    m.f=Frame{t.at(-6.11f,4.15f,h)};
    sign(m,{0,2.19f,.101f},"B   /   ROOF",.283f,cool);
    for(auto &s:t.stairs){
        float len=route::range(s.end,s.start);
        V up=norm(route::flat(s.end-s.start));
        m.f=facing(s.start,-up);
        for(int k=0;k<t.steps;k++){
            V q={0,h*(k+.5f)/t.steps,-len*k/t.steps};
            m.box(q-Y*.024f,{s.width-.077f,.048f,.055f},k%4?zinc:stripe);
            for(float x:{-1.11f,1.11f})m.box(q+V{x,-.049f,.03f},{.305f,.04f,.028f},k%2?cool:ivory);
        }
        for(float x:{-1.28f,1.28f}){
            V low={x,.89f,0},high=low+V{0,h,-len};
            m.beam(low,high,.079f,.076f,stripe);
            m.beam(low-Y*.072f,high-Y*.072f,.035f,.042f,hot);
            for(int i=0;i<=5;i++)m.box(lerp(low,high,i*.2f)-Y*.45f,{.068f,.92f,.061f},iron);
        }
        m.f=Frame{s.start}.rotateY(up.z>0?pi:0).rotateX(-pi*.5f);
        m.text({0,.414f,.015f},s.start.y<.1f?"UPPER":"ROOF",.223f,ivory,.136f,true);
    }
    m.f={};
}
