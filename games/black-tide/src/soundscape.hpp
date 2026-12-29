// SPDX-License-Identifier: MIT
// Sound owns immutable PCM and the main-thread scene adapter. The engine
// worker receives bounded snapshots and never follows a pointer into Game.
    vector<int16_t> market[3][9],motor;
    std::unique_ptr<rift::audio::Stream> world;
    struct Listener {
        unsigned epoch=0;
        V previous{},probePoint{};
        float probeAge=1;
        acoustics::Room room;
        int speaker=-1,reply=-1,nextLine=0,nextStall=0,lastLine=-1;
        int cycle[2]{};
        bool alarm[2]{},closed[2]{};
        float finish=0,next=.25f;
        int sentences=0,shouts=0;
    } listener;

    int loadMarket(){
        int loaded=0;
        for(int id=0;id<3;id++)for(int line=0;line<9;line++){
            if(!id&&line<6&&line%2)continue; // this character only sells
            auto name=std::to_string(id)+"-"+std::to_string(line)+".ogg";
            auto& clip=market[id][line];
            clip=decode(root/"assets"/"voices"/"market"/name,3);
            loaded+=!clip.empty();
        }
        trace<<"Market voices "<<loaded<<" of 24"<<std::endl;
        return loaded;
    }
    void engines(){
        // A two-second seamless turbine and turbulent air loop. Pitch comes
        // from the car's relative velocity, with no baked pitch sweep.
        motor.resize(rate*2);
        Rng rng{7599};float buf=0,hiss=0;
        constexpr int blend=3300;
        for(int i=0;i<int(motor.size())+blend;i++){
            float t=float(i)/rate;
            float white=rng.range(-1,1);
            buf+=.023f*(white-buf);hiss+=.23f*(white-hiss);
            float rotor=2*pi*t*96+.3f*sinf(t*3*pi);
            float val=.19f*sinf(rotor)+.117f*sinf(2*rotor)+.057f*sinf(2*pi*t*475+.41f*sinf(13*pi*t))
                       +.032f*sinf(2*pi*t*740+.69f*sinf(2*pi*t))
                       +(.82f*buf+.081f*hiss)*(.88f+.12f*sinf(51*pi*t));
            int k=i%int(motor.size());
            if(i>=int(motor.size()))val=std::lerp(val,motor[k]/29000.f,k/float(blend));
            motor[k]=int16_t(29000*clamp(val,-1.f,1.f));
        }
    }
    void voicesAtStalls(const Game& g,acoustics::Scene& scene){
        using Activity=rift::sdk::ambient::Activity;
        auto& h=listener;
        if(!g.fighting()||!g.streetLife()||g.life.people.size()!=4||!g.tuning.marketVoices||!g.voicesOn||!g.tuning.voices){
            h.speaker=h.reply=-1;return;
        }
        auto& people=g.life.people;
        auto speak=[&](int who,int line){
            auto& clip=market[people[who].skin][line];
            bool alarm=line==6||line==7;
            if(!scene.play({clip,{},alarm?.47f:.28f,1,10,alarm?6u:4u}))return;
            h.speaker=who;h.lastLine=line;h.sentences++;h.shouts+=alarm;
            h.finish=g.time+float(clip.size())/rate+.08f;
        };
        if(g.time>=h.finish)h.speaker=-1;
        int open=-1,warning=-1,reopen=-1;
        float closest=11.5f;
        for(int j=0;j<2;j++){
            auto& a=people[2*j];auto& b=people[2*j+1];
            float distance=length(g.shopEar(a.home)-scene.head.p);
            bool alert=a.mind.state!=Activity::Work||b.mind.state!=Activity::Work;
            if(alert){
                if(h.reply>=0&&h.reply/2==j)h.reply=-1;
                if(!h.alarm[j]&&distance<closest){
                    closest=distance;warning=2*j+(a.mind.state==Activity::Work?1:0);
                }
                if(distance<11.5f&&g.life.shutter[j]>.7f)h.closed[j]=true;
            }else{
                if(h.closed[j]&&distance<9)reopen=2*j;
                h.closed[j]=false;
                if(distance<9.5f&&(open<0||h.nextStall==j))open=j;
            }
            h.alarm[j]=alert;
        }
        if(warning>=0){
            h.reply=-1;h.next=g.time+4.f;
            if(h.speaker<0||h.lastLine<6||h.lastLine==8||g.time>h.finish-.18f)
                speak(warning,warning%2?7:6);
        }else if(h.speaker<0&&!g.kit.caption&&!(radio&&g.radio>0)){
            if(reopen>=0){
                speak(reopen,people[reopen].skin==0&&h.cycle[reopen/2]%2==0?7:8);h.next=h.finish+4.3f;h.reply=-1;
            }else if(g.time>=h.next){
                if(h.reply>=0){
                    int who=h.reply;h.reply=-1;
                    if(length(g.shopEar(people[who].home)-scene.head.p)<11)speak(who,h.nextLine);
                    h.next=g.time+4.2f;
                }else if(open>=0){
                    int take=(g.slot()+h.cycle[open]++)%3;
                    speak(2*open,2*take);
                    h.reply=2*open+1;h.nextLine=2*take+1;
                    h.next=h.finish+.22f;h.nextStall=1-open;
                }
            }
        }
        if(h.speaker>=0){
            auto& r=people[h.speaker];
            V mouth=r.here()+Y*(r.clerk?1.53f:1.62f);
            float covered=g.plan.sight(scene.head.p,g.shopEar(r.here()))?0.f:1.f;
            float mask=max(covered,g.life.shutter[r.stall]);
            scene.follow(10,{mouth,{},(g.kit.caption?.61f:1.36f),mask});
        }
    }
    acoustics::Scene snapshot(const Game& g,bool paused,float dt){
        using namespace rift::sdk::acoustics;
        auto& h=listener;
        Scene scene;scene.head=g.player.head;scene.epoch=g.audioEpoch;scene.paused=paused;
        auto ear=scene.head.p;
        if(h.epoch!=scene.epoch){
            h={};h.epoch=scene.epoch;h.previous=ear;h.next=g.time+.24f;
        }
        if(dt>.001f&&!paused){
            V velocity=(ear-h.previous)/dt;
            if(length(velocity)<25)scene.velocity=velocity;
        }
        h.previous=ear;
        if(paused)return scene;
        h.probeAge+=dt;
        if(h.probeAge>.38f||(h.probeAge>.066f&&length(ear-h.probePoint)>.32f)){
            h.probeAge=0;h.probePoint=ear;
            auto kind=g.orbital()?Medium::Vacuum:g.smelter()||(g.act()==2&&g.plan.covered(ear))?Medium::Metal:Medium::Air;
            h.room=probe(ear,[&](V p,V d,float reach){return g.plan.ray(p,d,reach);},kind);
        }
        scene.room=h.room;
        if(!g.tuning.echo)scene.room.wet=0;
        scene.timeScale=g.kit.slow>0?.56f:1.f;
        voicesAtStalls(g,scene);
        float duck=g.kit.caption?.52f:h.speaker>=0?.67f:1.f;
        if(g.fighting())for(int j=0;j<min(3,g.trafficCount());j++){
            V p=g.aircar(j,g.time).p;
            float edge=(j?40.f:19.f)-fabsf(p.x);
            float proximity=sat((37-length(p-ear))*.125f);
            if(edge<=.02f||!proximity)continue;
            V velocity=(g.aircar(j,g.time+.01f).p-p)*100;
            if(length(velocity)>20)velocity={};
            float flyby=.35f+.65f*sat(1.f-fabsf(p.x-ear.x)/14.f);
            float gain=(j?.57f:1.63f)*flyby*sat(edge/4)*proximity*duck;
            unsigned key=unsigned(1+j);
            scene.follow(key,{p,velocity,gain,g.plan.sight(ear,p)?0.f:.84f});
            scene.play({motor,{},.22f,1.f-.083f*j,key,1,true});
        }
        for(auto e:g.sounds)if(e.positioned){
            bool gun=e.id==Cue::Warden||e.id==Cue::Lightgun||e.id==Cue::Shot||e.id==Cue::Enemy;
            float gain=e.level*(gun?1.03f:.91f*duck);
            scene.play({bank[int(e.id)],{e.at,{},gain,e.blocked?1.f:0.f},gun?.92f:.32f,1,0,gun?5u:2u});
        }
        return scene;
    }

    void renderBlock(const Game& g,acoustics::Mixer& mixer,std::span<int16_t> output,float dt){
        mixer.update(snapshot(g,false,dt));mixer.render(output);
    }
