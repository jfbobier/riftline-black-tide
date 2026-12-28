// SPDX-License-Identifier: MIT
#pragma once
#include "audio.hpp"
namespace soundtrack {
// The checks use the same state reader and stereo decoder as live play.
inline void checks(bool preview){
    auto require=[](bool ok,const char* what){
        if(!ok)throw std::runtime_error(what);
        trace<<"PASS "<<what<<std::endl;
    };
    const auto dir=root/"assets"/"music";
    {
        Mixer check;
        require(check.load(dir),"Load all ten stereo music cues");
        bool sounds=true;
        for(auto& clip:check.clips){
            float data[2*block];
            auto length=stb_vorbis_stream_length_in_samples(clip.decoder);
            if(!stb_vorbis_seek(clip.decoder,length-400)||
               !clip.read(data,block)||clip.loops!=1){sounds=false;break;}
            float peak=0;
            for(float f:data){if(!std::isfinite(f))sounds=false;peak=max(peak,fabsf(f));}
            if(peak<.0005f||peak>1.2f)sounds=false;
        }
        require(sounds,"Decoded music wraps through every loop boundary");
    }
    Game g;g.phase=Phase::Battle;
    Director director;
    auto advance=[&](int ticks){
        for(int i=0;i<ticks;i++)director.update(g,.02f,false);
        return director.last.song;
    };
    g.sinceShot=0;bool ok=advance(50)==1;
    g.sinceShot=2;ok&=advance(480)==0;
    g.damage=.28f;ok&=advance(1)==2;
    g.damage=0;ok&=advance(100)==2;
    auto held=director.hold;
    auto quiet=director.update(g,.2f,true);
    ok&=quiet.paused&&quiet.level==0&&held==director.hold;
    ok&=advance(195)==0;
    g.damage=.2f;advance(1);g.damage=0;g.kit.combat=2;
    ok&=advance(310)==1;g.kit.combat=0;ok&=advance(460)==0;
    require(ok,"A lone shot, incoming damage, hold times, pause and recovery choose distinct cues");
    g.kit.caption=1;float speech=director.update(g,.1f,false).level;
    g.kit.caption=0;g.kit.slow=1;auto slow=director.update(g,.1f,false);
    g.kit.slow=0;auto dry=director.update(g,.1f,false);
    require(speech<dry.level*.4f&&slow.slow&&slow.level<dry.level*.6f,"Dialogue ducking and Reflex mix");
    Drone guard{};guard.kind=Merc;guard.awake=true;guard.line=true;guard.hp=10;
    g.drones.assign(3,guard);g.sinceShot=.01f;
    require(advance(30)==2,"Sustained crossfire drives the combat transition");
    g.drones.clear();g.sinceShot=2;g.index=25;
    require(advance(1)==3,"New act clears old combat pressure");
    guard.kind=Rig;g.drones.push_back(guard);g.index=74;
    require(advance(1)==8,"A boss immediately calls the final combat cue");
    g.phase=Phase::Won;
    require(advance(1)==9,"Victory selects the resolution theme");

    Mixer music;
    if(!music.load(dir))throw std::runtime_error("Music unavailable");
    float buffer[block*2];
    auto mix=[&](Target t){
        if(!music.render(t,buffer,block))throw std::runtime_error("Vorbis stream error");
    };
    if(!preview){
        mix({0,.3f});
        for(int i=0;i<120;i++)mix({1,.3f});
        int saved=stb_vorbis_get_sample_offset(music.clips[0].decoder);
        mix({0,.3f});
        require(saved>0&&stb_vorbis_get_sample_offset(music.clips[0].decoder)>=saved,"A returning cue resumes its playhead");
        for(int i=0;i<230;i++)mix({2,0,false,true});
        float sum=0;for(float f:buffer)sum+=fabsf(f);
        require(sum==0,"Paused stream reaches silence");
        return;
    }
    // 3 x 32 seconds and a 12 second epilogue. Each act progresses from
    // quiet to an alert patrol, a firefight, Reflex, then a clear street.
    std::ofstream out("score.f32",std::ios::binary);
    g.drones.clear();guard.kind=Merc;g.phase=Phase::Battle;
    director=Director{};
    int previous=-1;float peak=0;
    for(int i=0;i<108*50;i++){
        float at=i*.02f;
        float t=(i%1600)*.02f;
        g.index=min(i/1600,2)*25;
        g.phase=at>=96?Phase::Won:Phase::Battle;
        bool alert=t>=8&&t<22&&at<96;
        bool fight=t>=16&&alert;
        g.drones.assign(fight?3:alert?1:0,guard);
        g.sinceShot=fight?.07f:2;
        g.damage=fight&&t<16.25f?.25f:0;
        g.kit.slow=t>=20&&t<21.5f&&at<96?1.f:0;
        auto state=director.update(g,.02f,false);
        if(previous!=state.song){
            trace<<"Cue at "<<at<<" "<<names[state.song]<<std::endl;
            previous=state.song;
        }
        mix(state);
        for(float f:buffer){if(!std::isfinite(f))throw std::runtime_error("Non-finite music");peak=max(peak,fabsf(f));}
        out.write((char*)buffer,sizeof(buffer));
    }
    out.close();require(out.good()&&peak>.03f&&peak<1.f,"Stereo preview written without clipping");
}
}
