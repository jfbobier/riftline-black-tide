// SPDX-License-Identifier: MIT
#pragma once
#include "game.hpp"
#include "spatial.hpp"
#include <xaudio2.h>
#include <sapi.h>
#define STB_VORBIS_NO_STDIO
#pragma warning(push,0)
#define Mode VorbisMode
#include <stb_vorbis.c>
#undef Mode
#undef L
#undef R
#undef C
#pragma warning(pop)
#pragma comment(lib,"sapi.lib")
#include "music.hpp"

struct Sound {
    static constexpr int rate=44100;
    static constexpr int count=int(Cue::Count);
    ComPtr<IXAudio2> engine;
    IXAudio2MasteringVoice* master=nullptr;
    IXAudio2SourceVoice* voices[20]{};
    IXAudio2SourceVoice* wind=nullptr;
    static constexpr int beat=count+3,heart=count+4,speech=count+5;
    static constexpr int ambience=speech+lineCount;
    vector<int16_t> bank[ambience+3];
    IXAudio2SourceVoice *rhythm=nullptr,*heartBeat=nullptr,*talk=nullptr;
    bool musicOn=true,headphones=true,procedural=false;
    soundtrack::Director director;
    std::unique_ptr<soundtrack::Stream> stream;
    int song=-1;
    rift::Binaural field;
    IXAudio2SourceVoice* directional[12]{};
    size_t directionIndex=0;
    int spoken=0;
    float excitement=0;
    int current=-1,said=-1;
    ComPtr<ISpVoice> radio;
    void enableRadio(){
        if(FAILED(CoCreateInstance(CLSID_SpVoice,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&radio)))){
            trace<<"System speech unavailable"<<std::endl;
        }else{radio->SetVolume(77);radio->SetRate(1);}
    }
    uint32_t index=0;
    bool stereo=false;
    void synth(int k){
        auto &out=bank[k];Rng random{41328u+uint32_t(k)};
        float seconds=k==count?8.f:1.45f;
        out.resize(size_t(seconds*rate));
        float noise=0,bass=0;
        for(int i=0;i<int(out.size());i++){
            float t=float(i)/rate;
            float white=random.range(-1,1);
            noise+=.16f*(white-noise);bass+=.015f*(white-bass);
            auto tone=[&](float hz,float sweep=0.f){return sinf(2*pi*t*(hz+.5f*sweep*t));};
            auto tail=[&](float decay){return expf(-decay*t);};
            auto pop=[&](float at){return t<at?0.f:expf(-(t-at)*75);};
            float val=0;
            switch(Cue(k)){
            case Cue::Flyby:
                val=(tone(123,-41)*.094f+tone(388,-147)*.021f+.63f*bass+.186f*noise)
                   *expf(-9.2f*(t-.54f)*(t-.54f))*sat(t*12);break;
            case Cue::Servo:
                val=(.077f*tone(515,346)+noise*.18f)*sat(t*23)*tail(6)
                   +(.038f*tone(1282)+white*.093f)*(pop(.14f)+pop(.28f));break;
            case Cue::Till:
                val=.125f*tone(1431)*tail(22)+.16f*tone(1911)*pop(.093f)+.17f*noise*pop(.21f);break;
            case Cue::Shutter:
                val=(t<.81f?(.087f*noise+.22f*bass+.037f*tone(114,-19))*(1+.36f*tone(23))*sat(t*10):0)
                    +(.45f*noise+.14f*tone(82))*pop(.809f);break;
            case Cue::Foot:
                val=(.33f*noise+.094f*tone(106,-185))*tail(28)+.091f*white*pop(.05f);break;
            case Cue::Boot:
                val=(.62f*noise+.142f*tone(76,-116))*tail(24)+.213f*white*pop(.069f)
                    +.062f*tone(693,-13)*tail(19);break;
            case Cue::Warden:
                val=.75f*tone(125,-226)*tail(18)+.42f*white*tail(54)+1.28f*noise*tail(10)+.43f*tone(52)*tail(7);break;
            case Cue::Lightgun:
                val=(tone(303,-60)+.37f*tone(616,-180)+.61f*noise)*.187f*tail(10);break;
            case Cue::Shot:
                val=.46f*white*tail(91)+1.35f*noise*tail(18)+tone(185,-1090)*tail(23)*.62f
                    +.19f*tone(1670,-8600)*tail(34)+.74f*bass*tail(3.1f);break;
            case Cue::Hit:val=(tone(1020)+tone(1530)+white)*tail(53)*.27f;break;
            case Cue::Kill:val=(noise*.95f+tone(97,-102)*.43f)*tail(5.1f)+bass*tail(2.2f)*1.35f;break;
            case Cue::Alert:val=(tone(528,250)+tone(796,290))*.083f*(pop(0)+pop(.127f)+pop(.254f));break;
            case Cue::Enemy:val=(noise*.72f+tone(430,-1380)*.31f)*tail(10);break;
            case Cue::Damage:val=(tone(78)*.39f+noise*1.34f+white*.25f)*tail(6);break;
            case Cue::Block:val=(tone(750,-740)*.18f+noise*.7f)*tail(8);break;
            case Cue::Reload:val=(white*.52f+tone(212)*.26f)*(pop(.04f)+pop(.33f)+pop(.92f));break;
            case Cue::Ready:val=tone(1024)*tail(27)*.16f;break;
            case Cue::Clear:val=.137f*(tone(330)+tone(495)+tone(660))*tail(2.6f);break;
            case Cue::Fail:val=(tone(155,-89)+tone(114,-59))*.18f*tail(2.4f);break;
            case Cue::Magnet:val=(.41f*tone(241,2051)+.17f*noise)*tail(8)+.42f*tone(121,-201)*tail(4);break;
            case Cue::Knuckle:val=(.68f*tone(89,-260)+1.52f*noise)*tail(14)+.45f*white*pop(.03f);break;
            case Cue::Jet:val=(noise*1.05f+bass*1.7f+tone(49,91)*.26f)*tail(3.15f);break;
            case Cue::TimeIn:val=.51f*tone(426,-655)*tail(4)+.29f*tone(60,-21)*tail(2);break;
            case Cue::TimeOut:val=.54f*tone(181,590)*tail(5)+noise*tail(5);break;
            case Cue::Grapple:val=(tone(135,1424)*.26f+noise*.56f)*tail(6)+.55f*tone(82)*pop(.21f);break;
            case Cue::Pop:val=(2.3f*bass+1.52f*noise+tone(67,-53)*.61f)*tail(3.75f);break;
            case Cue::Cash:val=.14f*(tone(654)*pop(0)+tone(824)*pop(.11f)+tone(988)*pop(.22f))+tone(1318)*tail(5)*.11f;break;
            default:
                val=(bass*.35f+noise*.022f+tone(48)*.022f+tone(48.5f)*.013f)
                   *(.75f+.25f*tone(.25f))*sat(min(t,seconds-t)*19);break;
            }
            out[i]=int16_t(24500*std::tanh(val));
        }
    }

    // Decode the small public assets once. Mix and resample into the same
    // mono bank used by the offline capture and the live XAudio2 mixer.
    vector<int16_t> decode(const fs::path&path,int seconds=7){
        std::ifstream f(path,std::ios::binary|std::ios::ate);
        if(!f||f.tellg()<40||f.tellg()>6000000){trace<<"Missing audio "<<path.filename()<<std::endl;return {};}
        vector<unsigned char> bytes(size_t(f.tellg()));f.seekg(0);f.read((char*)bytes.data(),bytes.size());
        int err=0;auto* v=stb_vorbis_open_memory(bytes.data(),int(bytes.size()),&err,nullptr);
        if(!v){trace<<"Bad Ogg "<<path.filename()<<" code "<<err<<std::endl;return {};}
        auto format=stb_vorbis_get_info(v);
        int sr=int(format.sample_rate);
        if(sr<8000||sr>192000||format.channels<1||format.channels>2){stb_vorbis_close(v);return {};}
        vector<short> mono(sr*seconds);
        int n=stb_vorbis_get_samples_short_interleaved(v,1,mono.data(),int(mono.size()));
        stb_vorbis_close(v);
        if(n<=0)return {};
        mono.resize(n);
        if(sr==rate)return mono;
        vector<short> out(size_t(double(n)*rate/sr));
        for(int i=0;i<int(out.size());i++){
            float x=i*(sr/float(rate));int j=min(n-1,int(x));
            out[i]=short(std::lerp(float(mono[j]),float(mono[min(n-1,j+1)]),x-j));
        }
        return out;
    }
    vector<int16_t> pcm(const char *name){
        return decode(root/"assets"/"audio"/"source"/(string(name)+"_000.ogg"),5);
    }
    void score(){
        int decoded=0;
        for(int j=0;j<lineCount;j++){
            bank[speech+j]=decode(root/"assets"/"voices"/(string(phrases[j].name)+".ogg"));
            if(!bank[speech+j].empty())decoded++;
        }
        trace<<"Ogg voices "<<decoded<<" of "<<lineCount<<std::endl;
        Rng rng{1573};
        bank[beat].resize(rate*10);bank[heart].resize(rate*5);
        for(int i=0;i<rate*10;i++){
            float t=float(i)/rate,k=fmodf(t,.625f),q=fmodf(t,.15625f);
            int step=int(t/.15625f);
            float kick=sin(2*pi*k*(65.f-84.f*k))*expf(-14*k);
            float hat=rng.range(-1,1)*expf(-77*q);
            float notes[]={55,82.4f,110,65.4f,55,98,110,82.4f};
            float note=notes[(step/2)%8];
            float arp=(sinf(q*2*pi*note)+.27f*sinf(q*4*pi*note))*expf(-16*q);
            float snare=(step/4)%2?rng.range(-1,1)*expf(-21*k):0;
            bank[beat][i]=short(9430*kick+2630*hat+3460*snare+4110*arp);
            if(i<rate*5){
                float u=fmodf(t,.83333333f);
                bank[heart][i]=short(13421*sinf(u*2*pi*56)*(expf(-21*u)+(u>.184f?.71f*expf(-32*(u-.184f)):0)));
            }
        }
    }
    void overlay(Cue cue,const char *file,float gain,float pitch){
        auto sounds=pcm(file);auto &out=bank[int(cue)];
        size_t n=min(out.size(),size_t(sounds.size()/pitch));
        for(size_t j=0;j<n;j++)out[j]=int16_t(clamp(out[j]*.82f+sounds[size_t(j*pitch)]*gain,-30000.f,30000.f));
    }
    void atmospheres(){
        overlay(Cue::Warden,"laserLarge",.41f,.72f);overlay(Cue::Warden,"impactPlate_light",.43f,1.3f);
        overlay(Cue::Shot,"impactMetal_heavy",.36f,1.27f);
        overlay(Cue::Enemy,"laserSmall",.53f,.87f);
        overlay(Cue::Block,"forceField",.41f,1.14f);
        overlay(Cue::Kill,"explosionCrunch",.71f,.85f);
        overlay(Cue::Damage,"lowFrequency_explosion",.48f,1.11f);
        overlay(Cue::Reload,"impactPlate_light",.57f,.91f);
        const char* engines[]={"spaceEngine","computerNoise","spaceEngineLow"};
        auto air=pcm("thrusterFire");score();
        for(int act=0;act<3;act++){
            auto engineLoop=pcm(engines[act]);
            vector<int16_t>&loop=bank[count+act];loop.resize(20*rate);
            const float bassNotes[][4]={{55,49,41.2f,36.7f},{46.25f,55,41.2f,61.735f},{36.7f,38.89f,32.7f,30.87f}};
            auto& bed=bank[ambience+act];bed.resize(loop.size());
            float phase=0;
            for(int i=0;i<int(loop.size());i++){
                float t=i/float(rate),bar=fmodf(t,5);
                float bass=bassNotes[act][i/(5*rate)];
                phase+=2*pi*bass/rate;
                float gate=sat(min(bar,5-bar)*3);
                float note=phase*float(3+(i/(rate*5/8))%4);
                float pluck=sinf(note)*expf(-fmodf(t,.625f)*8.5f);
                float drone=(sinf(phase)+.32f*sinf(phase*1.506f)+.23f*sinf(phase*3.004f));
                float blend=0;
                if(!engineLoop.empty())blend+=engineLoop[i%engineLoop.size()]*.112f*gate;
                if(!air.empty()&&act!=2)blend+=air[i%air.size()]*(.071f+.063f*sinf(t*1.26f))*gate;
                bed[i]=int16_t(clamp(blend,-14000.f,14000.f));
                blend+=gate*(drone*635+pluck*(act==1?555:234));
                loop[i]=int16_t(clamp(blend,-14000.f,14000.f));
            }
        }
    }

    void init(){
        if(FAILED(XAudio2Create(&engine)) || FAILED(engine->CreateMasteringVoice(&master))){
            trace<<"Audio device unavailable\n";return;
        }
        XAUDIO2_VOICE_DETAILS output{};master->GetVoiceDetails(&output);
        stereo=output.InputChannels==2;
        WAVEFORMATEX fmt{WAVE_FORMAT_PCM,1,rate,rate*2,2,16,0};
        for(int k=0;k<count;k++)synth(k);
        atmospheres();
        for(auto &v:voices)engine->CreateSourceVoice(&v,&fmt);
        if(output.InputChannels>=2&&headphones&&field.load(root/"assets"/"audio"/"spatial.ir",count)){
            WAVEFORMATEX stereoFmt{WAVE_FORMAT_PCM,2,rate,rate*4,4,16,0};
            for(auto& v:directional)engine->CreateSourceVoice(&v,&stereoFmt);
            trace<<"Steam Audio impulse responses "<<field.ir.size()<<" directions"<<std::endl;
        }
        engine->CreateSourceVoice(&wind,&fmt);
        engine->CreateSourceVoice(&rhythm,&fmt);
        engine->CreateSourceVoice(&heartBeat,&fmt);
        engine->CreateSourceVoice(&talk,&fmt);
        if(musicOn&&!procedural){
            stream=std::make_unique<soundtrack::Stream>();
            if(!stream->init(engine.Get(),root/"assets"/"music")){
                trace<<"Adaptive score unavailable, using procedural music"<<std::endl;
                stream.reset();
            }else trace<<"Adaptive score: ten stereo Vorbis cues at 44100 Hz"<<std::endl;
        }
        int active=0;for(auto voice:voices)if(voice)active++;
        trace<<"XAudio2 voices "<<active<<" ambience "<<bool(wind)<<std::endl;
    }
    void play(IXAudio2SourceVoice *voice,int id,bool loop=false){
        if(!voice||bank[id].empty())return;
        XAUDIO2_BUFFER b{};b.AudioBytes=UINT32(bank[id].size()*2);
        b.pAudioData=reinterpret_cast<const BYTE*>(bank[id].data());
        b.Flags=XAUDIO2_END_OF_STREAM;if(loop)b.LoopCount=XAUDIO2_LOOP_INFINITE;
        voice->Stop();voice->FlushSourceBuffers();voice->SubmitSourceBuffer(&b);voice->Start();
    }
    void pan(IXAudio2SourceVoice *v,float x){
        if(!v||!stereo)return;
        float mix[2]={sqrtf(.5f*(1-x)),sqrtf(.5f*(1+x))};
        v->SetOutputMatrix(master,1,2,mix);
    }
    void submit(Game&g,bool paused,float dt){
        if(!master)return;
        if(current!=g.act()){
            current=g.act();if(wind)wind->SetVolume(0);play(wind,(stream?ambience:count)+current,true);
            if(rhythm)rhythm->SetVolume(0);
            if(heartBeat)heartBeat->SetVolume(0);
            play(rhythm,beat,true);play(heartBeat,heart,true);
        }
        auto &k=g.kit;bool slow=k.slow>0;
        float duck=k.caption>0?.55f:1.f;
        float wanted=k.combat>0?.48f+min(4,k.style.chain)*.063f:0;
        excitement=std::lerp(excitement,wanted,wanted>excitement?.043f:.014f);
        if(stream){
            auto target=director.update(g,dt,paused,radio.Get()!=nullptr);
            if(target.song!=song&&target.song>=0){
                song=target.song;
                g.musicTitle=song==8?"THE FURY":story::caps(soundtrack::names[song]);
                trace<<"Music cue "<<soundtrack::names[song]<<" pressure "<<director.pressure<<std::endl;
            }
            if(!stream->submit(target)){
                stream.reset();g.musicTitle.clear();play(wind,count+current,true);trace<<"Music fallback after streaming failure"<<std::endl;
            }
        }
        if(wind)wind->SetVolume(!musicOn?0.f:stream?(paused?0.f:duck*.53f):paused?.21f:slow?.23f:duck*.91f);
        if(rhythm)rhythm->SetVolume((paused||!musicOn||slow||stream)?0.f:excitement*duck);
        if(heartBeat)heartBeat->SetVolume(slow&&!paused?.69f:0);
        if(talk&&k.speechId&&k.speechId!=spoken&&k.spoke>=0){
            spoken=k.speechId;pan(talk,k.pan);talk->SetVolume(k.volume);play(talk,speech+k.spoke);
        }
        if(paused)return;
        if(radio&&said!=g.index&&(g.phase==Phase::Standby||g.radio>0)){
            said=g.index;
            string line=string(g.scene().speaker)+". "+g.scene().line;
            std::wstring phrase(line.begin(),line.end());
            radio->Speak(phrase.c_str(),SPF_ASYNC|SPF_PURGEBEFORESPEAK|SPF_IS_NOT_XML,nullptr);
        }
        for(auto e:g.sounds){
            if(e.positioned&&directional[0]){
                auto* v=directional[directionIndex++%12];int code=int(e.id);
                if(v){
                    const auto& stereoClip=field.render(code,rift::Binaural::sector(e.at-g.player.head.p,g.player.head),bank[code]);
                    if(stereoClip.empty())continue;
                    XAUDIO2_BUFFER b{};b.AudioBytes=UINT32(stereoClip.size()*2);b.Flags=XAUDIO2_END_OF_STREAM;
                    b.pAudioData=reinterpret_cast<const BYTE*>(stereoClip.data());
                    v->Stop();v->FlushSourceBuffers();v->SetVolume(e.gain*(k.caption?.52f:.81f));
                    v->SetFrequencyRatio(slow?.56f:1.f);v->SubmitSourceBuffer(&b);v->Start();
                    continue;
                }
            }
            auto*voice=voices[index++%20];
            if(!voice)continue;
            if(stereo){
                float mix[2]={sqrtf(.5f*(1-e.pan)),sqrtf(.5f*(1+e.pan))};
                voice->SetOutputMatrix(master,1,2,mix);
            }
            voice->SetFrequencyRatio(slow&&(e.id==Cue::Enemy||e.id==Cue::Boot||e.id==Cue::Kill)?.56f:1.f);
            voice->SetVolume(e.gain*(k.caption>0?.62f:.91f));
            play(voice,int(e.id));
        }
    }
    ~Sound(){
        stream.reset();
        for(auto v:directional)if(v)v->DestroyVoice();
        for(auto v:voices)if(v)v->DestroyVoice();
        for(auto v:{wind,rhythm,heartBeat,talk})if(v)v->DestroyVoice();
        if(master)master->DestroyVoice();
    }
};
