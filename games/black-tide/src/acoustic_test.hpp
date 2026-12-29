// SPDX-License-Identifier: MIT
#pragma once
// Capture through the game adapter and the same PCM mixer as XAudio2.
// The audio tests also run on Windows runners with no sound device.
inline void acousticChecks(Sound& fx,bool preview,bool speakers=false){
    auto require=[](bool valid,const char* name){
        if(!valid)throw std::runtime_error(name);
        trace<<"PASS "<<name<<std::endl;
    };
    require(fx.loadMarket()==24,"All 24 market lines decode");
    for(auto& actor:fx.market)for(auto& clip:actor)if(!clip.empty()){
        if(clip.size()<acoustics::rate/5||std::none_of(clip.begin(),clip.end(),[](int16_t s){return abs(int(s))>1200;}))
            throw std::runtime_error("Silent market line");
    }
    if(!speakers)require(fx.field.load(root/"assets"/"audio"/"spatial.ir",0),"Headphone responses load");
    fx.engines();
    for(int id=0;id<Sound::count;id++)fx.synth(id);
    if(preview)fx.atmospheres();
    auto mixer=std::make_unique<acoustics::Mixer>(fx.field.ir);
    auto play=std::make_unique<Game>();
    auto& g=*play;
    auto place=[&](int index,V head){
        g.time=0;g.restore({index});g.spawn();g.drones.clear();g.sounds.clear();
        g.player.head=Frame{head};g.tuning.activity=true;g.tuning.echo=true;
        g.tuning.marketVoices=g.tuning.voices=g.voicesOn=true;
    };
    constexpr int frames=441,hz=100;
    std::array<int16_t,2*frames> block{};
    auto watts=[&](int ear){
        double sum=0;
        for(int i=ear;i<2*frames;i+=2)sum+=double(block[i])*block[i];
        return sum/frames;
    };
    std::ofstream file;
    if(preview)file.open("Acoustics.s16le",std::ios::binary);
    auto tick=[&](float fade=1.f){
        g.time+=.01f;g.updateLife(.01f);fx.renderBlock(g,*mixer,block,.01f);g.sounds.clear();
        if(preview){
            auto pcm=block;
            for(auto& x:pcm)x=int16_t(x*fade);
            file.write(reinterpret_cast<const char*>(pcm.data()),sizeof(pcm));
        }
    };
    auto step=[&](int j,int n){tick(sat(min(j,n-j-1)*.13f));};
    // The first car crosses x=0 near 1.44 s. Stand under its path.
    place(0,{0,1.6f,-10.3f});
    double before[2]{},after[2]{};
    auto start=std::chrono::steady_clock::now();
    for(int j=0;j<4*hz;j++){
        step(j,4*hz);
        for(int ear=0;ear<2;ear++){
            if(j>=22&&j<90)before[ear]+=watts(ear);
            if(j>=205&&j<275)after[ear]+=watts(ear);
        }
    }
    trace<<"Flyby L/R power "<<before[0]<<" "<<before[1]<<" to "<<after[0]<<" "<<after[1]<<std::endl;
    require(before[0]>before[1]*1.1&&after[1]>after[0]*1.1,"Moving traffic crosses the listener");
    place(25,{1.7f,1.54f,-1.75f});
    int duration=preview?14*hz:5*hz;
    for(int j=0;j<duration;j++){
        if(j==305){
            auto& attacker=g.add(Merc,{2.32f,1.36f,-2.66f},14,.48f);
            attacker.line=attacker.awake=true;
        }
        if(j==341){
            g.localSound(Cue::Enemy,{1.16f,1.5f,-3.05f});
            g.gunNoise({1.16f,1.5f,-3.05f});g.drones.clear();
        }
        step(j,duration);
        if(j==275)require(fx.listener.sentences==2,"Clerk and buyer take turns at a stall");
        if(j==332)require(fx.listener.shouts==1,"A visible threat interrupts the stall");
    }
    if(preview)require(fx.listener.sentences>3,"Conversation resumes after shelter");
    // Keep the weapon and listener pose identical relative to one another.
    // Select the most enclosed walkable point from the campaign layout.
    auto hall=[&](){
        V point{};float high=0;
        for(auto& c:g.plan.cells)if(c.inside()&&!c.solid()){
            V p=g.plan.stand(c.p)+Y*1.61f;
            if(!g.plan.lens(p))continue;
            auto room=acoustics::probe(p,[&](V a,V b,float d){return g.plan.ray(a,b,d);});
            if(room.wet>high){high=room.wet;point=p;}
        }
        return point;
    };
    auto shots=[&](int type){
        place(0,{0,1.61f,-6.3f});g.tuning.activity=false;
        if(type==1)g.player.head.p=hall();
        if(type==2){g.project=Contract::read(root/"contracts"/"ash-dividend.rift");place(g.project->base,{0,1.61f,-6.3f});g.tuning.activity=false;}
        int count=preview?3*hz:hz;
        double tail=0;
        for(int j=0;j<count;j++){
            if(j==21||(preview&&j==132))g.localSound(Cue::Warden,g.player.head.pt({.12f,-.2f,-.56f}));
            step(j,count);
            if(j>=42&&j<=88)tail+=watts(0)+watts(1);
        }
        trace<<"Scene "<<type<<" wet "<<fx.listener.room.wet<<" decay "<<fx.listener.room.decay
             <<" tail power "<<tail<<std::endl;
        return tail;
    };
    double open=shots(0),hallway=shots(1),foundry=shots(2);
    require(hallway>open*1.4&&foundry>open*1.4,"Room and foundry shots outlast open-air shots");
    double elapsed=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
    trace<<"Audio capture "<<(preview?27:12)<<" s, simulation and mix took "<<elapsed<<" s"<<std::endl;
    if(preview){
        require(file.good()&&file.tellp()==std::streampos(27*acoustics::rate*4),"Stereo preview sample count");
        file.close();
    }
    g.project=Contract::read(root/"contracts"/"tidal-lock.rift");place(50,{0,1.6f,0});
    require(fx.snapshot(g,false,.01f).room.wet==0,"No airborne reflections in vacuum");
    g.project.reset();place(25,{0,1.6f,0});
    g.tuning.marketVoices=false;g.tuning.echo=false;
    auto scene=fx.snapshot(g,false,.01f);g.time+=1;
    scene=fx.snapshot(g,false,.01f);
    require(scene.room.wet==0&&!fx.listener.sentences&&scene.size>0,"Dialogue and room controls leave traffic running");
    g.tuning.activity=false;
    require(!fx.snapshot(g,false,.01f).size,"Disabling activity removes background sound sources");
}
