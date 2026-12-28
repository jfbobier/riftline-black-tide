// SPDX-License-Identifier: MIT
// Deterministic capture with scripted mouse input. See TESTING.md for encoding.
#include "../src/render.hpp"
#include "../src/audio.hpp"
#include "PursuitPilot.hpp"

constexpr int width=1920,height=1080,fps=30,seconds=59,hz=Sound::rate;
constexpr float aspect=float(width)/height;
struct Recorder {
    Renderer renderer;
    Sound audio;
    ComPtr<ID3D11Texture2D> staging;
    std::ofstream video{"preview.rgba",std::ios::binary},track{"preview.s16",std::ios::binary};
    vector<int> samples;
    int serial=0;
    soundtrack::Mixer music;
    soundtrack::Director director;
    Recorder(){
        renderer.initDevice(nullptr);renderer.setup(false);renderer.desktop(nullptr,width,height);
        D3D11_TEXTURE2D_DESC d{};renderer.monitor.tex->GetDesc(&d);
        d.BindFlags=d.MiscFlags=0;d.Usage=D3D11_USAGE_STAGING;d.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
        HR(renderer.device->CreateTexture2D(&d,nullptr,&staging));
        for(int k=0;k<Sound::count;k++)audio.synth(k);
        audio.atmospheres();
        if(!music.load(root/"assets"/"music"))throw std::runtime_error("Missing music");
    }
    void film(Game &g,int frame){
        auto &r=renderer;
        r.begin(g,aspect,.575f,false);
        r.render(perspective(g.player.head,aspect,.575f),r.monitor.rtv.Get(),width,height);
        r.timing.end(r.ctx.Get());
        r.ctx->CopyResource(staging.Get(),r.monitor.tex.Get());
        D3D11_MAPPED_SUBRESOURCE map{};
        HR(r.ctx->Map(staging.Get(),0,D3D11_MAP_READ,0,&map));
        for(int i=0;i<height;i++)video.write(static_cast<char*>(map.pData)+i*map.RowPitch,width*4);
        r.ctx->Unmap(staging.Get(),0);
        if(!video)throw std::runtime_error("Video write failed");
        auto add=[&](int id,float gain,float pan){
            auto &s=audio.bank[id];
            int base=frame*hz/fps;
            for(int k=0;k<2;k++){
                float amp=gain*sqrtf(1+(k?1:-1)*pan);
                for(int j=0;j<int(s.size())&&j+base<seconds*hz;j++)
                    samples[(base+j)*2+k]+=int(s[j]*amp);
            }
        };
        auto &kit=g.kit;
        if(kit.speechId&&serial!=kit.speechId){
            serial=kit.speechId;add(Sound::speech+kit.spoke,kit.volume*1.31f,kit.pan);
        }
        for(auto cue:g.sounds)add(int(cue.id),kit.caption?.55f:.79f,cue.pan);
        float score[2*hz/fps];
        if(!music.render(director.update(g,1.f/fps,false),score,hz/fps))
            throw std::runtime_error("Music stream error");
        auto& heart=audio.bank[Sound::heart];
        for(int j=0;j<hz/fps;j++){
            int i=frame*hz/fps+j;
            for(int c=0;c<2;c++)samples[2*i+c]+=int(32767*score[2*j+c]+(kit.slow?.65f*heart[i%heart.size()]:0));
        }
    }
    void run(){
        Take take;
        int frames=0;
        samples.assign(seconds*hz*2,0);
        while(frames<seconds*fps&&!take.done()){
            take.tick(1.f/fps);
            film(take.g,frames++);
        }
        auto &g=take.g;
        trace<<"Frames "<<frames<<" stop "<<g.index+1<<" shots "<<g.shots<<" kills "<<g.kills<<std::endl;
        if(g.index!=27||!take.done())throw std::runtime_error("Training run incomplete");
        auto &bed=audio.bank[Sound::ambience+1];
        for(int i=0;i<frames*hz/fps;i++){
            float fade=sat(min(i,frames*hz/fps-1-i)/4800.f);
            for(int k=0;k<2;k++){
                float value=std::tanh((samples[2*i+k]+bed[i%bed.size()]*.75f)/35000.f);
                int16_t s=int16_t(29300*fade*value);
                track.write(reinterpret_cast<char*>(&s),2);
            }
        }
    }
};
int wmain(int argc,wchar_t**argv){
    if(argc!=2)return 1;
    root=fs::absolute(argv[1]);
    trace.open("capture.log");
    try{
        Recorder preview;
        preview.run();
        preview.renderer.finish();
    }catch(std::exception &e){trace<<e.what()<<std::endl;return 1;}
    return 0;
}
