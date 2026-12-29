// SPDX-License-Identifier: MIT
// Included in namespace places. World units are metres. The moving parts stay
// beyond the playable walls or above the clearance envelope.
namespace expansion {
struct Model:rift::CoatedMesh {
    explicit Model(const char* name):CoatedMesh(root/"assets"/"expansion"/(string(name)+".rmesh")){}
};
const M heat(0xff5010,Lamp,4.7f),whiteHeat(0xffb540,Lamp,6.4f),hull(0xb7c3c8,Paint),
    blueSteel(0x2a3949,Steel),amber(0xf7ab21,Paint),signal(0x9dfaff,Lamp,2.8f);
inline float piston(float time,int i){return .5f+.5f*cosf(time*1.65f+i*2.4f);}
inline V trolley(const Game& g){return {3.18f*sinf(.38f*g.time+g.slot()),6.95f,-10.f};}
inline float pour(float t){return sat((sinf(t*.84f)-.21f)*2.f);}
void ironworks(Mesh& m,const Game& g){
    static const Model crane("gantry"),press("press");
    surface(m,g,false);
    crane.draw(m,Frame{{0,6.95f,-10}});
    float depth=g.plan.gate;
    for(float side:{-1.f,1.f}){
        for(int i=0;i<10;i++){
            float z=2-i*7.7f,span=i<3?7.5f:12.1f;
            V foot{side*span,-3.f,z};
            m.box(foot+Y*8,{.63f,16,.69f},iron);
            for(float dx:{-.41f,.41f})m.box(foot+V{dx,8,0},{.13f,16,.97f},rust);
            m.beam(foot+Y*12,foot+Y*16-X*(side*3.1f),.31f,.34f,zinc);
            m.box({side*span*.5f,13.38f,z},{span,.67f,.81f},iron);
            for(int j=0;j<4;j++){
                V p{side*(span+1.4f),3.8f+j*1.25f,z};
                m.tube(p+Z*3.86f,p-Z*3.86f,.35f,j%2?rust:iron,12);
                m.tube(p,p-Z*.17f,.44f,zinc,12);
            }
            if(i%2==0)m.box({side*(span-1.5f),8.25f,z},{2.32f,.082f,.18f},milk);
            if(i<3){
                V base{side*5.57f,.04f,z-2};
                m.box(base-Y*.91f,{2.81f,1.14f,7.65f},heat);
                m.box(base+Y*6.72f,{1.62f,2.39f,2.17f},basalt);
                m.box(base+Y*.32f,{1.71f,1.83f,1.72f},basalt);
                for(float dz:{-.75f,.75f}){
                    m.box(base+V{-.81f*side,.34f,dz},{.19f,1.86f,.19f},iron);
                    m.box(base+V{-.91f*side,.74f,dz},{.03f,.12f,.18f},yellow);
                }
                m.box(base+Y*1.97f,{1.78f,1.78f,1.89f},iron);
                for(float a:{-.73f,.73f})m.tube(base+Z*a+Y*2.3f,base+Z*a+Y*6,.091f,zinc,9);
                m.box(base+Y*2.87f,{1.53f,.15f,1.52f},whiteHeat);
            }else{
                V p{side*10.71f,0,z};
                m.tube(p-Y*3,p+Y*(9.f+i%3),1.56f,rust,16);
                for(int j=1;j<8;++j)m.tube(p+Y*float(j),p+Y*(j+.14f),1.68f,j%3?iron:heat,16);
            }
        }
        for(float z:{-5.f,-16.f,-40.f,-depth+7}){
            float x=z> -18?5.f:9.78f;
            m.box({side*x,8.54f,z},{.22f,.48f,21},yellow);
            m.cable({side*x,8.51f,z+5},{side*x,8.51f,z-5},1.92f,.054f,black,14);
        }
        // Cast-steel bench and a return pipe below the workshop tool.
        m.box({side*5.22f,1.51f,-5.6f},{1.63f,3.12f,1.86f},iron);
        m.box({side*5.22f,3.06f,-5.6f},{1.78f,.14f,2.13f},yellow);
        m.tube({side*5.1f,.64f,2},{side*5.1f,.64f,-17.6f},.27f,rust,12);
        press.draw(m,Frame{{side*5.22f,3.835f,-5.6f}}.rotateY(-side*1.18f),1.58f);
        V wall{side*14,5.4f,-depth*.5f};
        m.box(wall,{.95f,18,depth+18},basalt);
        for(int i=0;i<8;i++)m.box({side*(.84f+i*1.71f),14.36f,-depth*.5f},{1.44f,.18f,depth+18},iron);
    }
    m.box({0,5.6f,-depth-8},{32,18,1},iron);
    // Luminous casting hearths frame the last objective.
    for(float side:{-1.f,1.f}){
        V well{side*5.19f,3.46f,-depth+1.1f};
        m.tube(well,well+Y*4.88f,1.02f,rust,12);
        m.tube(well+Y*.18f,well+Y*.61f,1.05f,heat,12);
    }
}
void machinery(Mesh& m,const Game& g){
    static const Model winch("hoist");
    float t=g.time;
    V p=trolley(g);
    winch.draw(m,Frame{p});
    V cup=p-Y*(2.51f+.18f*cosf(t*.76f));
    m.tube(cup+Y*.3f,cup+Y*1.36f,.035f,black,7);
    m.tube(cup-Y*.4f,cup+Y*.26f,.54f,rust,18,.71f);
    m.tube(cup-Y*.27f,cup-Y*.19f,.61f,whiteHeat,18);
    m.tube(cup+Y*.27f,cup+Y*.28f,.64f,heat,18);
    for(float side:{-1.f,1.f}){
        for(int i=0;i<3;i++){
            V q{side*5.57f,.04f,-i*7.7f};
            float lift=piston(t,i+(side>0?1:0));
            V bottom=q+Y*(2.99f+lift*1.83f);
            m.tube(bottom,q+Y*6.45f,.36f,zinc,12);
            m.box(bottom,{1.48f,.27f,1.35f},yellow);
            for(int k=-2;k<=2;k++)m.box(bottom+V{-.75f*side,0,.264f*k},{.03f,.28f,.12f},black);
            if(lift<.22f)for(int j=0;j<18;++j){
                float a=j*2.4f,age=fmodf(t*2.1f+j*.314f,1.f);
                V v{cosf(a),1.5f+.15f*(j%4)-age*3.7f,sinf(a)};
                V hot=q+Y*2.93f+v*age*1.27f;
                m.tube(hot,hot+v*.073f,.013f,whiteHeat,4);
            }
        }
        V lip{side*5.84f,6.28f,-17.55f};
        float k=pour(t+side*1.7f);
        if(k>0)for(int j=0;j<12;j++){
            auto stream=[&](float a){return lip+V{-side*a*1.27f,-6.41f*a*a,.035f*sinf(a*9+t*6)};};
            m.tube(stream(j/12.f),stream((j+1)/12.f),(.105f+.024f*sinf(j*7.f-t*8))*k,j%3?heat:whiteHeat,7);
        }
    }
}
void observatory(Mesh& m,const Game& g){
    static const Model wings("array"),capsule("capsule"),scope("scope"),freighter("shuttle");
    surface(m,g,true);
    for(auto p:g.grabRails()){
        if(!g.railPresent(p))continue;
        m.tube(p-Z*.75f,p+Z*.75f,.036f,amber,9);
        for(float s:{-1.f,1.f}){
            V q=p+Z*(s*.7f);
            m.tube(q-Y*1.21f,q,.042f,blueSteel,8);
            m.tube(q-Z*.06f,q+Z*.06f,.057f,signal,8);
        }
    }
    float side=g.plan.side;
    wings.draw(m,Frame{{side*37,9,-49}}.rotateZ(.41f).rotateY(.54f),.84f);
    scope.draw(m,Frame{{-side*17,4,-24}}.rotateZ(-side*.91f).rotateY(.52f),.83f);
    freighter.draw(m,Frame{{-side*16,3.16f,-g.plan.bay-13}}.rotateY(-.75f),1.62f);
    for(float s:{-1.f,1.f}){
        capsule.draw(m,Frame{{s*7.28f,3.48f,-10.f+s*2.36f}}.rotateZ(.44f*s),.78f);
        for(int i=0;i<10;i++){
            float z=2-i*7.32f;
            float half=i<3?5.2f:10.f;
            V edge{s*half,0,z};
            m.beam(edge-Y*2,edge+Y*3.48f,.28f,.41f,hull);
            m.beam(edge+Y*3.48f,edge+Y*5.11f-X*(s*1.38f),.31f,.42f,blueSteel);
            m.box(edge+Y*3.45f,{.56f,.52f,.72f},amber);
            m.box(edge+Y*3.46f+Z*.39f,{.29f,.071f,.028f},i%3?signal:red);
            m.tube(edge+Y*2.25f-Z*3.67f,edge+Y*2.25f+Z*3.67f,.14f,blueSteel,10);
            if(i>2){
                m.tube(edge+Y*5.28f-Z*3.5f,edge+Y*5.28f+Z*3.5f,.89f,hull,12);
                for(int k=-3;k<=3;k++)m.box(edge+V{-.89f*s,5.32f,float(k)},{.062f,.41f,.73f},k%3?blueSteel:signal);
            }
        }
    }
}
void orbitalMotion(Mesh& m,const Game& g){
    float t=g.time;
    for(int i=0;i<4;i++){
        V centre{(i%2?1.f:-1.f)*(i<2?11.f:16.f),6.f,-15.f-i*12};
        m.f=Frame{centre}.rotateZ(i*.71f+t*.041f);
        m.tube(-Z*.42f,Z*.42f,.82f,hull,14);
        for(float side:{-1.f,1.f}){
            m.box({side*3.2f,0,0},{5.21f,.096f,.096f},ivory);
            for(int j=0;j<5;j++){
                V a{side*(1.37f+.98f*j),0,0};
                m.box(a,{.92f,2.2f,.062f},M(0x153277,Alloy));
                for(int k=-2;k<=2;k++)m.box(a+V{0,.44f*k,.04f},{.93f,.018f,.01f},zinc);
            }
        }
        m.f={};
    }
    // One orbiting service light sweeps over the observation deck.
    V beacon={3.35f*cosf(t*.46f),3.9f,-6.f+3.f*sinf(t*.46f)};
    m.box(beacon,{.22f,.18f,.22f},signal);
}
}
