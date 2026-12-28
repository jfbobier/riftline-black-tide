// SPDX-License-Identifier: MIT
#pragma once
// Included by audio.hpp after stb_vorbis. The simulation publishes only
// a target mix. The streaming worker never reads Game, XR or the renderer.
#include <atomic>
#include <mutex>
#include <thread>
namespace soundtrack {
constexpr int rate=44100,block=882,tracks=10;
constexpr const char* names[tracks]={
    "intervention","resonance","simulacra","machina","neon","red",
    "descent","nightfall","fury","aphelion"
};
struct Target {
    int song=-1;
    float level=0;
    bool slow=false,paused=false,speech=false;
};
struct Director {
    int act=-1,tier=0;
    float pressure=0,hold=0,alert=0;
    Target last{};
    Target update(const Game& g,float dt,bool pause,bool narration=false){
        dt=clamp(dt,0.f,.25f);
        if(pause){auto quiet=last;quiet.paused=true;quiet.level=0;return quiet;}
        if(g.act()!=act){
            act=g.act();pressure=hold=alert=0;tier=0;
        }
        const bool battle=g.fighting();
        int seen=0,nearby=0;
        bool boss=false;
        if(battle)for(const auto& enemy:g.drones){
            if(!enemy.enemy()||enemy.hp<=0||enemy.stun>0)continue;
            if(enemy.kind==Rig){boss=true;continue;}
            if(!enemy.awake)continue;
            if(enemy.line)++seen;
            if(length(enemy.pos-g.player.head.p)<12)++nearby;
        }
        const bool underFire=battle&&(!g.bolts.empty()||g.damage>0||g.block>0);
        const bool contact=battle&&(boss||seen||nearby||underFire||g.kit.combat>0);
        const bool shooting=battle&&g.sinceShot<.58f;
        // A single shot in an empty street can raise suspicion but cannot
        // sustain a battle cue. A boss or a dangerous crossfire takes priority.
        float heat=0;
        if(contact){
            heat=.25f+.105f*min(3,seen)+.07f*min(2,nearby)
                +(underFire?.23f:0)+(shooting?.27f:0)
                +(g.health<=35?.12f:0)+.045f*min(4,g.kit.style.chain);
        }else if(shooting)heat=.22f;
        if(boss||(underFire&&g.damage>0))heat=1;
        pressure=std::lerp(pressure,sat(heat),1-expf(-dt*(heat>pressure?3.9f:.70f)));
        hold=max(0.f,hold-dt);alert=max(0.f,alert-dt);
        if(contact||shooting)alert=8.5f;
        if(boss||pressure>=.62f||(underFire&&g.damage>0))hold=5.5f;
        if(!battle&&g.phase!=Phase::Transit){pressure=hold=alert=0;}
        // Don't bring back a patrol theme for two seconds if the entire
        // squad has already gone quiet. Sustained contact still steps down.
        if(tier==2&&hold<=0&&alert<3.5f)alert=0;
        tier=hold>0?2:alert>0?1:0;
        const bool win=g.phase==Phase::Won;
        float gain=(tier==0?.245f:tier==1?.285f:.325f)+.12f*pressure;
        if(win)gain=.37f;
        if(g.phase==Phase::Lost)gain=.045f;
        const bool speaking=g.kit.caption>0||(narration&&g.radio>0);
        if(speaking)gain*=.33f;
        if(g.kit.slow>0)gain*=.53f;
        last={win?9:act*3+tier,gain,g.kit.slow>0,false,speaking};
        return last;
    }
};
struct Clip {
    vector<unsigned char> ogg;
    stb_vorbis* decoder=nullptr;
    unsigned loops=0;
    Clip()=default;
    Clip(const Clip&)=delete;
    Clip& operator=(const Clip&)=delete;
    ~Clip(){if(decoder)stb_vorbis_close(decoder);}
    bool load(const fs::path& file){
        std::ifstream f(file,std::ios::binary|std::ios::ate);
        if(!f||f.tellg()<1000||f.tellg()>16000000)return false;
        ogg.resize(size_t(f.tellg()));f.seekg(0);
        if(!f.read((char*)ogg.data(),ogg.size()))return false;
        int err=0;
        decoder=stb_vorbis_open_memory(ogg.data(),int(ogg.size()),&err,nullptr);
        if(!decoder)return false;
        auto fmt=stb_vorbis_get_info(decoder);
        return fmt.channels==2&&fmt.sample_rate==rate&&stb_vorbis_stream_length_in_samples(decoder)>rate*30;
    }
    bool read(float* out,int frames){
        bool reset=false;
        while(frames>0){
            int n=stb_vorbis_get_samples_float_interleaved(decoder,2,out,frames*2);
            if(n>0){out+=2*n;frames-=n;continue;}
            if(reset||!stb_vorbis_seek_start(decoder))return false;
            reset=true;++loops;
        }
        return true;
    }
};
struct Mixer {
    Clip clips[tracks];
    float power[tracks]{},from[tracks]{};
    float progress=1,fade=0,gain=0,low[2]{},filter=1;
    int current=-1;
    bool load(const fs::path& folder){
        for(int i=0;i<tracks;i++)
            if(!clips[i].load(folder/(string(names[i])+".ogg"))){
                trace<<"Music unavailable: "<<names[i]<<std::endl;return false;
            }
        return true;
    }
    // Carry the instantaneous power of every voice into a new crossfade,
    // including when an ambush interrupts a previous transition.
    bool render(Target t,float* output,int frames){
        std::fill_n(output,2*frames,0.f);
        if(t.song<0||(t.paused&&gain<.0001f))return true;
        if(t.song!=current){
            std::copy_n(power,tracks,from);
            fade=current<0?1.4f:t.song==9?3.6f:t.song%3==2?1.05f:t.song%3==1?1.85f:3.1f;
            current=t.song;progress=0;
        }
        while(frames>0){
            int n=min(block,frames);
            float scratch[block*2];
            progress=min(1.f,progress+n/(fade*rate));
            float mix=progress*progress*(3-2*progress);
            for(int j=0;j<tracks;j++){
                if(j!=current&&power[j]==0)continue;
                float start=sqrtf(power[j]);
                power[j]=std::lerp(from[j],float(j==current),mix);
                float step=(sqrtf(power[j])-start)/n;
                if(!clips[j].read(scratch,n))return false;
                for(int i=0;i<n;i++){
                    float a=start+(i+1)*step;
                    output[2*i]+=scratch[2*i]*a;
                    output[2*i+1]+=scratch[2*i+1]*a;
                }
            }
            const float speed=t.level<gain?.055f:t.speech?.12f:.38f;
            const float g=1-expf(-1.f/(speed*rate)),cut=t.slow?.106f:1.f;
            for(int i=0;i<n;i++){
                gain+=(t.level-gain)*g;
                filter+=(cut-filter)*.00068f;
                for(int c=0;c<2;c++){
                    float& sample=output[2*i+c];
                    low[c]+=(sample-low[c])*filter;
                    sample=low[c]*gain;
                }
            }
            output+=n*2;frames-=n;
        }
        return true;
    }
};
class Stream {
    Mixer music;
    IXAudio2SourceVoice* voice=nullptr;
    std::thread thread;
    std::atomic<bool> stop{false},failed{false};
    std::mutex mutex;
    Target target{};
    // XAudio2 owns each slot until it leaves the FIFO. At most 80 ms of
    // stereo is queued. No file IO or decompression in the render loop.
    static constexpr int slots=4;
    float buffer[slots][block*2]{};
    void pump(){
        int index=0;
        bool started=false;
        while(!stop.load()){
            XAUDIO2_VOICE_STATE state{};voice->GetState(&state,XAUDIO2_VOICE_NOSAMPLESPLAYED);
            if(state.BuffersQueued>=slots){
                std::this_thread::sleep_for(std::chrono::milliseconds(5));continue;
            }
            Target next;
            {std::lock_guard guard(mutex);next=target;}
            if(next.song<0){
                std::this_thread::sleep_for(std::chrono::milliseconds(5));continue;
            }
            if(!music.render(next,buffer[index],block)){failed=true;break;}
            XAUDIO2_BUFFER chunk{};
            chunk.AudioBytes=UINT32(sizeof(buffer[index]));
            chunk.pAudioData=(const BYTE*)buffer[index];
            if(FAILED(voice->SubmitSourceBuffer(&chunk))){failed=true;break;}
            index=(index+1)%slots;
            if(!started&&state.BuffersQueued>=2){
                if(FAILED(voice->Start())){failed=true;break;}
                started=true;
            }
        }
    }
public:
    bool init(IXAudio2* engine,const fs::path& folder){
        WAVEFORMATEX fmt{WAVE_FORMAT_IEEE_FLOAT,2,rate,rate*8,8,32,0};
        if(!music.load(folder)||FAILED(engine->CreateSourceVoice(&voice,&fmt)))return false;
        try{thread=std::thread([this]{pump();});}
        catch(...){shutdown();return false;}
        return true;
    }
    bool submit(Target next){
        if(failed.load())return false;
        std::lock_guard guard(mutex);target=next;return true;
    }
    void shutdown(){
        stop=true;
        if(thread.joinable())thread.join();
        if(voice){voice->DestroyVoice();voice=nullptr;}
    }
    ~Stream(){shutdown();}
};
}
