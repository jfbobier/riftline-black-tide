// SPDX-License-Identifier: MIT
// Geometry in places::, with the same world clock as the game and sound.
void counter(Mesh& m,int side,float z){
    float s=float(side);
    V table={4.78f*s,.52f,z};
    m.f={};
    m.box(table,{1.52f,1.04f,.44f},iron);
    m.box(table+Y*.522f,{1.57f,.063f,.489f},zinc);
    m.box(table-X*(s*.77f),{.041f,.89f,.41f},black);
    for(int i=0;i<5;i++)m.box(table-X*(s*.798f)+Y*(.29f-.052f*i),{.022f,.013f,.336f},zinc);
    m.box(table-X*(s*.798f)-Y*.327f,{.018f,.04f,.34f},mint);
    for(int i:{-1,1}){
        V edge={s*3.99f,0,z+1.621f*i};
        m.box(edge+Y*.433f,{.091f,.866f,1.07f},basalt);
        m.box(edge+Y*.879f,{.128f,.048f,1.1f},zinc);
        for(int n=0;n<5;n++)m.box(edge+Y*(.13f+n*.145f),{.111f,.056f,1.013f},iron);
        m.box(edge+Y*1.46f+Z*(i*.49f),{.11f,2.92f,.085f},black);
    }
    m.box({s*4.85f,2.77f,z},{2.18f,.105f,4.22f},basalt);
    m.box({s*3.87f,2.68f,z},{.239f,.18f,4.13f},iron);
    m.box({s*4.32f,2.691f,z},{.124f,.061f,3.78f},M(0xffe0ac,Lamp,3.1f));
    m.box({s*3.733f,2.718f,z},{.041f,.045f,4.13f},side==1?aqua:rose);
    // Stock, paper cups, payment terminal.
    for(int j=0;j<3;j++){
        V cup={s*(5.21f+.112f*j),1.075f,z+.085f};
        m.tube(cup,cup+Y*(.14f+.04f*j),.039f,ivory,9,.062f);
        m.tube(cup+Y*.048f,cup+Y*.083f,.054f,rust,9);
    }
    m.f=Frame{{s*4.252f,1.175f,z}}.rotateX(-.38f);
    m.plate({},{.258f,.193f,.046f},.016f,black);
    m.box({0,.014f,.026f},{.21f,.106f,.014f},M(0x319aab,Lamp,1.69f));
    m.f={};
}
void tradeGoods(Mesh& m,const Game& g){
    namespace live=rift::sdk::ambient;
    for(int j=0;j<2;j++){
        float s=float(g.marketSide(j)),z=g.stallZ(j);
        if(fabsf(g.player.head.p.z-z)>27)continue;
        float u=g.trade(j),closing=g.life.shutter[j],h=2.48f*closing;
        if(h>.01f){
            m.box({s*3.932f,2.6f-.5f*h,z},{.088f,h,4.13f},iron);
            for(int k=0;k<int(h/.128f);k++)
                m.box({s*3.88f,2.54f-k*.128f,z},{.036f,.019f,4.07f},basalt);
            m.box({s*3.917f,2.59f-h,z},{.154f,.09f,4.15f},yellow);
        }
        // A wrapped parcel travels from the seller to the customer.
        if(!g.life.people.empty()&&(g.life.people[2*j].mind.state!=live::Activity::Work||
           g.life.people[2*j+1].mind.state!=live::Activity::Work))u=.48f;
        float hand=live::window(u,.13f,.38f,.56f,.81f);
        float side=live::smooth((u-.31f)/.31f);
        float lift=live::window(u,.16f,.29f,.69f,.82f);
        m.f=Frame{{s*(4.78f+.251f*(1-hand)),1.138f+.061f*lift,z+(side-.5f)*.282f}}.rotateY(u*.2f);
        m.plate({},{.199f,.126f,.138f},.023f,M(0xc68d55,Paint),.008f);
        m.box({},{.024f,.132f,.141f},black);
        m.f={};
    }
}
void service(Mesh& m,const Game& g){
    namespace live=rift::sdk::ambient;
    for(int j=0;j<g.robotCount();j++){
        V dock=g.servicePoint(j);
        if(length(dock-g.player.head.p)>(g.tuning.low?16:29))continue;
        float t=g.taskPhase(j,g.time),s=copysignf(1,dock.x);
        M enamel(0xc9ccbd,Paint),hazard(0xe68d28,Paint);
        if(!j&&!g.orbital()){
            float pass=cosf(2*pi*t);
            Frame f{dock+Z*(1.3f*pass)-X*(s*.11f)};
            m.f=f;
            m.tube({},Y*.071f,.236f,black,14);
            m.tube(Y*.065f,Y*.152f,.22f,enamel,14,.205f);
            m.tube(Y*.141f,Y*.169f,.144f,hazard,13);
            m.tube(Y*.163f,Y*.237f,.093f,black,11);
            for(float a:{-1.f,1.f}){
                m.f=f.at({-.135f*s,.038f,.192f*a}).rotateY(a*g.time*8);
                for(int i=0;i<3;i++){
                    m.box({},{.255f,.019f,.026f},i==0?yellow:zinc);m.f=m.f.rotateY(pi/3);
                }
                m.f=f;
                m.box({0,.118f,a*.22f},{.118f,.025f,.02f},mint);
            }
            m.f=f.rotateY(sinf(g.time*1.46f));
            m.box({0,.2f,.094f},{.072f,.014f,.016f},aqua);
            m.f={};continue;
        }
        float reach=live::window(t,.14f,.31f,.59f,.77f);
        float pulse=g.welding(j);
        V panel=dock+X*(s*.184f),driver=dock-X*(s*.48f)+Z*((1-reach)*sinf(2*pi*t)*.81f)
                     +Y*(.088f*cosf(t*2*pi));
        m.box(panel,{.14f,.66f,.58f},basalt);
        m.tube({panel.x,0,panel.z},panel,.071f,iron,10);
        m.tube({panel.x,0,panel.z},{panel.x,.143f,panel.z},.139f,basalt,10);
        m.box(panel-X*(s*.077f),{.046f,.516f,.47f},zinc);
        for(int k:{-1,1})m.tube(panel+Z*(.244f*k)-Y*.31f,panel+Z*(.244f*k)+Y*.32f,.026f,iron,6);
        m.f=Frame{driver}.rotateY(-s*pi*.5f);
        m.plate({},{.342f,.247f,.377f},.062f,hazard,.023f);
        m.plate({0,0,.177f},{.271f,.179f,.069f},.033f,black);
        m.box({0,.023f,.219f},{.148f,.031f,.017f},mint);
        for(int k=-2;k<=2;k++)m.box({k*.048f,.127f,0},{.024f,.017f,.181f},black);
        m.tube({-.078f,.097f,-.094f},{-.078f,.212f,-.094f},.013f,zinc,6);
        m.tube({-.078f,.203f,-.094f},{-.078f,.238f,-.094f},.018f,arc,6);
        for(float a:{-1.f,1.f}){
            m.tube({.216f*a,-.065f,0},{.216f*a,.063f,0},.085f,iron,9);
            m.tube({.216f*a,-.079f,0},{.216f*a,-.064f,0},.069f,aqua,9);
        }
        m.f={};
        V tip=lerp(driver+V{s*.216f,-.19f,.122f},panel-X*(s*.125f)+Z*((t-.43f)*1.12f),reach);
        V elbow=(tip+driver)*.5f-Y*.248f;
        m.beam(driver,elbow,.062f,.073f,iron);
        m.tube(elbow-Z*.062f,elbow+Z*.062f,.064f,black,8);
        m.beam(elbow,tip,.046f,.051f,enamel);
        m.tube(lerp(elbow,tip,.64f),tip,.039f,iron,7,.016f);
        m.cable(driver-Z*.09f,elbow-Z*.066f,.086f,.013f,black,6);
        if(pulse>0){
            m.tube(tip,tip+X*(s*.047f),.023f,M(0x86ddff,Lamp,5+9*pulse),7);
            for(int i=0;i<(g.tuning.low?4:9);i++){
                float a=live::phase(g.time,.24f,i*.313f);
                V vel={-s*(.052f+.015f*i),.126f*cosf(i*13.f),sinf(i*7.f)*.185f};
                V p=tip+vel*a-Y*(g.orbital()?0:.323f*a*a);
                m.beam(p,p+vel*.121f,.007f,.007f,arc);
            }
        }
    }
}
void meteors(Mesh& m,const Game& g){
    // Rock fragments on ballistic paths. No camera-relative quads.
    namespace live=rift::sdk::ambient;
    for(int j=0;j<(g.tuning.low?5:9);j++){
        float direction=j%3==1?-1.f:1.f;
        float depth=-29.f-j*4.8f,y=15.4f+j*2.95f;
        live::Lane track{{-direction*52,y+4,depth},{direction*52,y-5,depth+4},{},
                         j%3==0?7.8f:3.05f,10.7f+j*.89f,.17f+j*.319f+g.slot()*.048f};
        auto q=track.sample(g.time);if(q.weight<=0)continue;
        V v=norm(q.velocity),p=q.position;
        float radius=(j%3?.149f:.47f)*q.weight;
        m.f=Frame{p}.rotateX(j+g.time*1.04f).rotateZ(.64f*g.time+j);
        m.plate({},{radius*2.08f,radius*1.83f,radius*1.66f},radius*.67f,concrete,radius*.49f);
        m.f=m.f.rotateY(.68f).rotateX(.71f);
        m.plate({},{radius*1.63f,radius*2.32f,radius*1.61f},radius*.55f,basalt,radius*.24f);
        m.f={};
        if(j==0){
            V leading=lerp(p+X*6.3f,p+X*18.f,live::smooth(q.progress));
            leading.y+=1.75f-5.5f*q.progress;
            for(int i=0;i<3;i++){
                V r=leading-V{1.32f,-.028f,.035f}*float(i);
                m.tube(r,r-V{1.32f,-.028f,.035f},radius*(.16f-.041f*i),M(0xc1e3ff,Lamp,5.f-i*2),6,radius*(.11f-.041f*i));
            }
        }
        if(j%3==0){
            V shard=p-Y*(radius*.97f)+X*(radius*.7f);
            m.tube(shard,shard-v*(radius*.9f),radius*.24f,zinc,6,radius*.16f);
        }else for(int n=0;n<5;n++){
            V start=p-v*(n*.52f);
            m.tube(start,start-v*.53f,radius*(.41f-.07f*n),M(0x95bfff,Lamp,8.4f/(1+n)),5,radius*(.34f-.07f*n));
        }
    }
}
