// SPDX-License-Identifier: MIT
#pragma once
#include "foundry.hpp"
#include "timing.hpp"
#include "graphics.hpp"
#include "models.hpp"
#include "materials.hpp"
#include "lightfield.hpp"
#include "weather.hpp"
#include "packet_gpu.hpp"
#include "visibility.hpp"
#include <future>

struct Globals {
    V eye; float time;
    V right; float pass;
    V up; float flash;
    V back; float hit;
    float l,r,b,t;
    V sun; float block;
    V lightX; float dx;
    V lightY; float dy;
    V muzzle; float gamma;
    float act,zone,stop,weapon;
    struct {float x,z,floor,radius;} contact[5];
    float detailed,texel,lightZ,transfer;
    V blast;float blastFade;
    float focus,night,zoom,unused;
};
static_assert(sizeof(Globals)==288);
struct Image {
    ComPtr<gpu::Texture2D> tex;
    ComPtr<gpu::ShaderResourceView> srv;
    ComPtr<gpu::RenderTargetView> rtv;
    ComPtr<gpu::DepthStencilView> dsv;
};
struct Buffer {
    ComPtr<gpu::Buffer> gpu;
    UINT count=0,capacity=0;
};
struct Renderer:rift::Graphics {
    ComPtr<gpu::Buffer> cb;
    ComPtr<gpu::InputLayout> layout;
    ComPtr<gpu::VertexShader> mainVS,screenVS;
    ComPtr<gpu::PixelShader> surface,sky,post,down,blur,hud;
    ComPtr<gpu::RasterizerState> raster;
    ComPtr<gpu::SamplerState> sampler[4];
    ComPtr<gpu::DepthStencilState> readWrite,disabled;
    Image noise,glow,blurTemp,monitor,roofs,occlusion;
    rift::radiance::Layers shadow,scene,depth,mirror,mirrorDepth;
    rift::radiance::Environment env;
    rift::radiance::Weather weather;
    ComPtr<gpu::PixelShader> horizon;
    bool paired=false,lateEnabled=false,cacheShadows=true,variableRate=false;
    Game* lateGame=nullptr;
    bool latePaused=false;
    rift::Visibility visibility;
    rift::PacketData packets,nextPackets;
    rift::radiance::Layers staticDepth;
    rift::StaticShadow shadowState[3];
    Image staticShop[2];
    int shopKey=-1;
    UINT shadowHits=0,shadowMisses=0,lateSamples=0,indirectCalls=0,skinCalls=0;
    UINT eyes=1,eyeIndex=0;
    int roofSection=-1;
    Buffer station,actors,gun,interfaceVB;
    Mesh dyn;
    Materials materials;
    rigs::Set figures;
    streets::City city;
    LightField field;
    rift::ClusterPass clustered;
    rift::ProbeBank reflections;
    rift::HiddenPass hidden;
    vector<rift::LocalLight> emitters,nextEmitters;
    bool captureAll=false;
    Image shopDepth[2];
    UINT sunSize=3072;
    int lastScene=-1;
    struct Staging {
        Mesh geometry;
        rift::Packets bounds;
        UINT fullCount=0;
        LightField::Volume light;
    };
    std::future<Staging> pending;
    int requested=-1,resident=-1;
    Buffer nextStation;
    LightField nextField;
    Globals g{};
    UINT width=0,height=0,mirrorW=0,mirrorH=0;
    bool low=false;
    Timing timing;
    static constexpr DXGI_FORMAT hdr=DXGI_FORMAT_R16G16B16A16_FLOAT;
    static constexpr DXGI_FORMAT zFormat=DXGI_FORMAT_R32_TYPELESS;
    Image image(UINT w,UINT h,DXGI_FORMAT fmt){
        Image i;
        bool z=fmt==zFormat;
        D3D11_TEXTURE2D_DESC d{};
        d.Width=w;d.Height=h;d.MipLevels=d.ArraySize=d.SampleDesc.Count=1;d.Format=fmt;
        d.BindFlags=D3D11_BIND_SHADER_RESOURCE|(z?D3D11_BIND_DEPTH_STENCIL:D3D11_BIND_RENDER_TARGET);
        HR(device->CreateTexture2D(&d,nullptr,&i.tex));
        if(z){
            D3D11_DEPTH_STENCIL_VIEW_DESC dv{};
            dv.Format=DXGI_FORMAT_D32_FLOAT;dv.ViewDimension=D3D11_DSV_DIMENSION_TEXTURE2D;
            HR(device->CreateDepthStencilView(i.tex.Get(),&dv,&i.dsv));
            D3D11_SHADER_RESOURCE_VIEW_DESC sv{};
            sv.Format=DXGI_FORMAT_R32_FLOAT;sv.ViewDimension=D3D11_SRV_DIMENSION_TEXTURE2D;
            sv.Texture2D.MipLevels=1;
            HR(device->CreateShaderResourceView(i.tex.Get(),&sv,&i.srv));
        }else{
            HR(device->CreateRenderTargetView(i.tex.Get(),nullptr,&i.rtv));
            HR(device->CreateShaderResourceView(i.tex.Get(),nullptr,&i.srv));
        }
        return i;
    }
    void desktop(HWND hwnd,UINT w,UINT h){
        if(!hwnd){monitor=image(w,h,DXGI_FORMAT_R8G8B8A8_UNORM);return;}
        DXGI_SWAP_CHAIN_DESC d{};
        d.BufferDesc.Width=w;d.BufferDesc.Height=h;d.BufferDesc.Format=DXGI_FORMAT_R8G8B8A8_UNORM;
        d.SampleDesc.Count=1;d.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;
        d.BufferCount=2;d.OutputWindow=hwnd;d.Windowed=TRUE;d.SwapEffect=DXGI_SWAP_EFFECT_FLIP_DISCARD;
        initOutput(d);
        factory->MakeWindowAssociation(hwnd,DXGI_MWA_NO_ALT_ENTER);
        if(flip)return;
#ifndef RIFT_NATIVE12
        HR(swap->GetBuffer(0,IID_PPV_ARGS(&monitor.tex)));
        HR(device->CreateRenderTargetView(monitor.tex.Get(),nullptr,&monitor.rtv));
#endif
    }
    void resources(UINT w,UINT h){
        if(w==width && h==height)return;
        width=w;height=h;
        UINT views=paired?2:1;
        if(visibility.enabled)visibility.resize(device.Get(),w,h,views);
        scene.init(device.Get(),w,h,views,false);depth.init(device.Get(),w,h,views,true);
        mirror.init(device.Get(),w/2,h/2,views,false);mirrorDepth.init(device.Get(),w/2,h/2,views,true);
        occlusion=image(w/2,h/2,DXGI_FORMAT_R16G16_FLOAT);
        glow=image(w/4,h/4,hdr);blurTemp=image(w/4,h/4,hdr);
        trace<<"Render resolution: "<<w<<" x "<<h<<std::endl;
    }
    ComPtr<ID3DBlob> compile(const char*entry,const char*profile){
        return shaders.compile(root/"src"/"scene.hlsl",entry,profile,paired);
    }
    void generateNoise(){
        constexpr int n=1024;
        Rng rng{643187};
        vector<float> samples(n*n),fractal(n*n);
        for(float &v:samples)v=rng.unit();
        for(int freq=4;freq<=n;freq*=2){
            float gain=.63f*powf(freq/4.f,-.48f);
            auto val=[&](int x,int y){return samples[(y%freq)*n+x%freq]-.5f;};
            auto smooth=[](float x){return x*x*(3-2*x);};
            for(int y=0;y<n;y++)for(int x=0;x<n;x++){
                float u=x*freq/float(n),v=y*freq/float(n);
                int a=int(u),b=int(v);float fx=smooth(u-a),fy=smooth(v-b);
                float p=std::lerp(val(a,b),val(a+1,b),fx);
                float q=std::lerp(val(a,b+1),val(a+1,b+1),fx);
                fractal[y*n+x]+=gain*std::lerp(p,q,fy);
            }
        }
        vector<uint8_t> pixels(n*n*4);
        auto byte=[](float x){return uint8_t(sat(x)*255);};
        for(int y=0;y<n;y++)for(int x=0;x<n;x++){
            int k=y*n+x;float a=fractal[k];
            pixels[k*4]=byte(.5f+a);pixels[k*4+1]=byte(samples[k]);
            pixels[k*4+2]=byte(.5f+18*(a-fractal[y*n+(x+1)%n]));
            pixels[k*4+3]=byte(.5f+18*(a-fractal[(k+n)%(n*n)]));
        }
        D3D11_TEXTURE2D_DESC d{};d.Width=d.Height=n;d.ArraySize=d.SampleDesc.Count=1;
        d.Format=DXGI_FORMAT_R8G8B8A8_UNORM;
        d.BindFlags=D3D11_BIND_RENDER_TARGET|D3D11_BIND_SHADER_RESOURCE;
        d.MiscFlags=D3D11_RESOURCE_MISC_GENERATE_MIPS;
        HR(device->CreateTexture2D(&d,nullptr,&noise.tex));
        ctx->UpdateSubresource(noise.tex.Get(),0,nullptr,pixels.data(),4*n,0);
        HR(device->CreateShaderResourceView(noise.tex.Get(),nullptr,&noise.srv));
        ctx->GenerateMips(noise.srv.Get());
    }
    void upload(Buffer &b,const Mesh &m){
        b.count=UINT(m.v.size()); if(!b.count)return;
        if(b.capacity<b.count){
            b.capacity=b.count+2048;
            D3D11_BUFFER_DESC d{};d.ByteWidth=UINT(sizeof(Vertex)*b.capacity);
            d.BindFlags=D3D11_BIND_VERTEX_BUFFER;d.Usage=D3D11_USAGE_DYNAMIC;d.CPUAccessFlags=D3D11_CPU_ACCESS_WRITE;
            HR(device->CreateBuffer(&d,nullptr,b.gpu.ReleaseAndGetAddressOf()));
        }
        D3D11_MAPPED_SUBRESOURCE map{};HR(ctx->Map(b.gpu.Get(),0,D3D11_MAP_WRITE_DISCARD,0,&map));
        memcpy(map.pData,m.v.data(),m.v.size()*sizeof(Vertex));ctx->Unmap(b.gpu.Get(),0);
    }
    void setup(bool fast){
        low=fast;timing.init(device.Get());
        auto vs=compile("VS","vs_5_0"),sv=compile("ScreenVS","vs_5_0");
        HR(device->CreateVertexShader(vs->GetBufferPointer(),vs->GetBufferSize(),nullptr,&mainVS));
        HR(device->CreateVertexShader(sv->GetBufferPointer(),sv->GetBufferSize(),nullptr,&screenVS));
        D3D11_INPUT_ELEMENT_DESC elements[]={
            {"POSITION",0,DXGI_FORMAT_R32G32B32_FLOAT,0,0,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"NORMAL",0,DXGI_FORMAT_R32G32B32_FLOAT,0,12,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"COLOR",0,DXGI_FORMAT_R32G32B32_FLOAT,0,24,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"TEXCOORD",0,DXGI_FORMAT_R32G32_FLOAT,0,36,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"TEXCOORD",1,DXGI_FORMAT_R32G32_FLOAT,0,44,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"TEXCOORD",2,DXGI_FORMAT_R8G8B8A8_SNORM,0,52,D3D11_INPUT_PER_VERTEX_DATA,0}};
        HR(device->CreateInputLayout(elements,6,vs->GetBufferPointer(),vs->GetBufferSize(),&layout));
        auto ps=[&](const char*entry,ComPtr<gpu::PixelShader>&p){
            auto code=compile(entry,"ps_5_0");
            HR(device->CreatePixelShader(code->GetBufferPointer(),code->GetBufferSize(),nullptr,&p));
        };
        ps("SurfacePS",surface);ps("SkyPS",sky);ps("BloomPS",down);ps("BlurPS",blur);
        ps("PostPS",post);ps("OverlayPS",hud);ps("HorizonPS",horizon);
        auto engine=root/".."/".."/"engine";
        if(visibility.enabled)visibility.init(device.Get(),shaders,engine/"include"/"rift"/"packets.hlsl");
        env.setup(device.Get(),engine/"vendor"/"radiance"/"ltc.bin");
        weather.init(device.Get(),root/"src"/"scene.hlsl",paired,shaders);
        D3D11_BUFFER_DESC d{};d.ByteWidth=sizeof(Globals);d.BindFlags=D3D11_BIND_CONSTANT_BUFFER;
        HR(device->CreateBuffer(&d,nullptr,&cb));
        D3D11_RASTERIZER_DESC r{};r.FillMode=D3D11_FILL_SOLID;r.CullMode=D3D11_CULL_NONE;r.DepthClipEnable=TRUE;
        HR(device->CreateRasterizerState(&r,&raster));
        for(int i=0;i<4;i++){
            D3D11_SAMPLER_DESC s{};s.MaxLOD=D3D11_FLOAT32_MAX;s.ComparisonFunc=D3D11_COMPARISON_LESS_EQUAL;
            s.AddressU=s.AddressV=s.AddressW=i==0?D3D11_TEXTURE_ADDRESS_WRAP:D3D11_TEXTURE_ADDRESS_CLAMP;
            s.Filter=i==2?D3D11_FILTER_COMPARISON_MIN_MAG_LINEAR_MIP_POINT:
                i==3?D3D11_FILTER_MIN_MAG_MIP_POINT:D3D11_FILTER_MIN_MAG_MIP_LINEAR;
            HR(device->CreateSamplerState(&s,&sampler[i]));
        }
        D3D11_DEPTH_STENCIL_DESC ds{};ds.DepthEnable=TRUE;
        ds.DepthWriteMask=D3D11_DEPTH_WRITE_MASK_ALL;ds.DepthFunc=D3D11_COMPARISON_LESS_EQUAL;
        HR(device->CreateDepthStencilState(&ds,&readWrite));
        ds.DepthEnable=FALSE;HR(device->CreateDepthStencilState(&ds,&disabled));
        clustered.init(device.Get());
        reflections.init(device.Get(),low?64:128,engine/"include"/"rift"/"radiance.hlsl",&shaders);
        reflections.useGGX=(env.data.effects&rift::radiance::GGX)!=0;
        hidden.init(device.Get(),compile("HiddenVS","vs_5_0").Get());
        generateNoise();sunSize=low?1024:1792;
        shadow.init(device.Get(),sunSize,sunSize,low?2:3,true);
        staticDepth.init(device.Get(),sunSize,sunSize,low?2:3,true);
        if(!low)for(auto& map:staticShop)map=image(1024,1024,zFormat);
        roofs=image(384,1152,zFormat);
        trace<<"Radiance flags "<<env.data.effects<<", "<<sunSize<<"px shadows, stereo "
             <<(paired?"instanced":"separate")<<std::endl;
        if(!low)for(auto &map:shopDepth)map=image(1024,1024,zFormat);
        field.setup(device.Get());nextField.setup(device.Get());
        city.setup(device.Get(),ctx.Get(),compile("StreetVS","vs_5_0").Get(),compile("StreetPS","ps_5_0").Get());
        materials.load(device.Get(),ctx.Get());
        figures.setup(device.Get(),ctx.Get(),compile("SkinVS","vs_5_0").Get(),compile("SkinPS","ps_5_0").Get());
        shaders.report();
        trace<<"Frame scheduler workers "<<rift::jobs().width()<<", adaptive "<<timing.budget.enabled
             <<", packet visibility "<<visibility.enabled<<", late poses "<<lateEnabled<<std::endl;
    }
    void constants(int pass){
        g.pass=float(pass);ctx->UpdateSubresource(cb.Get(),0,nullptr,&g,0,0);
    }
    void tex(UINT slot,gpu::ShaderResourceView*view){ctx->PSSetShaderResources(slot,1,&view);}
    void bind(gpu::RenderTargetView*color,gpu::DepthStencilView*z,UINT w,UINT h){
        D3D11_VIEWPORT vp{0,0,float(w),float(h),0,1};ctx->RSSetViewports(1,&vp);
        ctx->OMSetRenderTargets(color?1:0,color?&color:nullptr,z);
        if(z)ctx->ClearDepthStencilView(z,D3D11_CLEAR_DEPTH,1,0);
    }
    void draw(const Buffer &b,gpu::PixelShader*ps,bool compact=false){
        if(!b.count)return;
        ctx->OMSetDepthStencilState(ps==hud.Get()?disabled.Get():readWrite.Get(),0);
        ctx->VSSetShader(mainVS.Get(),nullptr,0);ctx->PSSetShader(ps,nullptr,0);
        UINT size=sizeof(Vertex),offset=0;
        ctx->IASetInputLayout(layout.Get());
        ctx->IASetVertexBuffers(0,1,b.gpu.GetAddressOf(),&size,&offset);
        if(compact){
            ctx->IASetIndexBuffer(packets.index.Get(),DXGI_FORMAT_R32_UINT,0);
            ctx->DrawIndexedInstancedIndirect(packets.args.Get(),0);++indirectCalls;
        }else ctx->DrawInstanced(b.count,eyes,0,0);
    }
    void screen(gpu::PixelShader*shader){
        ctx->OMSetDepthStencilState(shader==sky.Get()?readWrite.Get():disabled.Get(),0);ctx->IASetInputLayout(nullptr);
        ctx->VSSetShader(screenVS.Get(),nullptr,0);ctx->PSSetShader(shader,nullptr,0);ctx->DrawInstanced(3,eyes,0,0);
    }
    // Only CPU data crosses the worker boundary. The render thread owns all
    // D3D11 resources. Prep one section ahead while the player is still outside.
    static void buildSection(Staging& result,const Game& game,const streets::City& buildings){
        result.geometry.recordLod=true;
        places::build(result.geometry,game);
        result.light=LightField::bake(result.geometry,buildings);
        result.fullCount=UINT(result.geometry.v.size());
        result.bounds.build(result.geometry);
    }
    void install(Staging& src,Buffer& b,rift::PacketData& packet){
        b.count=src.fullCount;b.capacity=UINT(src.geometry.v.size());
        D3D11_BUFFER_DESC desc{};desc.BindFlags=D3D11_BIND_VERTEX_BUFFER;desc.Usage=D3D11_USAGE_IMMUTABLE;
        desc.ByteWidth=UINT(b.capacity*sizeof(Vertex));
        D3D11_SUBRESOURCE_DATA init{src.geometry.v.data()};
        HR(device->CreateBuffer(&desc,&init,b.gpu.ReleaseAndGetAddressOf()));
        if(visibility.enabled)packet.init(device.Get(),src.bounds,src.fullCount);
    }
    void stream(const Game &game){
        if(pending.valid()&&pending.wait_for(std::chrono::seconds(0))==std::future_status::ready){
            auto next=pending.get();
            if(requested==game.index||requested==game.index+1){
                install(next,nextStation,nextPackets);
                nextField.upload(ctx.Get(),next.light);
                nextEmitters=std::move(next.light.lamps);
                resident=requested;
                trace<<"Prefetched stop "<<resident+1<<std::endl;
            }
        }
        if(game.index!=lastScene){
            tex(11,nullptr);tex(14,nullptr);
            if(game.index==resident){
                std::swap(station,nextStation);std::swap(packets,nextPackets);std::swap(field,nextField);
                emitters.swap(nextEmitters);resident=-1;
                trace<<"Walk-through handoff"<<std::endl;
            }else{
                Staging loadedSection;buildSection(loadedSection,game,city);install(loadedSection,station,packets);
                field.upload(ctx.Get(),loadedSection.light);emitters=std::move(loadedSection.light.lamps);
            }
            for(auto& state:shadowState)state.section=-1;
            shopKey=roofSection=-1;
            trace<<"Resident meshlets "<<packets.count<<std::endl;
            reflections.reset();
            // Place a row along the route. Move blocked points sideways to
            // the nearest clear lane, including the elevated floor beneath it.
            float spacing=clamp((game.plan.gate+1.f)/5,8.f,13.f);
            for(UINT i=0;i<reflections.count;i++){
                V p{0,1.68f,-3.f-i*spacing};
                for(float x:{0.f,-1.28f,1.28f,-2.56f,2.56f,-3.84f,3.84f,-5.12f,5.12f}){
                    V q=game.plan.stand({x,0,p.z})+Y*1.68f;
                    if(game.plan.free(q,.32f)&&game.plan.lens(q)){p=q;break;}
                }
                reflections.boxes[i]={p,0,{7.9f,6.4f,spacing*1.22f},0};
            }
            trace<<"Section lighting: "<<emitters.size()<<" emitters, "<<reflections.count<<" probes"<<std::endl;
            lastScene=game.index;trace<<"Stop "<<lastScene+1<<" static triangles "<<station.count/3<<std::endl;
        }
        if(game.slot()==4||!game.fighting()||game.body().z> -10||pending.valid()||resident==game.index+1)return;
        std::array<V,streets::Count> sizes{};
        for(int k=0;k<streets::Count;k++)sizes[k]=city.parts[k].size;
        requested=game.index+1;
        pending=std::async(std::launch::async,[sizes,index=requested,contract=game.project](){
            Game section;section.project=contract;section.restore({index});Staging result;
            streets::City buildings;
            for(int k=0;k<streets::Count;k++)buildings.parts[k].size=sizes[k];
            buildings.prepare(section);
            buildSection(result,section,buildings);
            return result;
        });
    }
    void hands(const Game& game,bool paused,float aspect,float tanY){
        figures.heldPoses(game);
        dyn.v.clear();dyn.f={};
        if(game.player.tracked)models::weapons(dyn,game);
        upload(gun,dyn);models::interfaceMesh(dyn,game,paused,aspect,tanY);upload(interfaceVB,dyn);
        g.muzzle=game.player.gun.pt({0,.027f,-game.barrel()});
    }
    void latePose(const Pilot& sample){
        if(!lateGame)return;
        auto& game=*lateGame;
        struct Restore {Pilot& dst;Pilot old;~Restore(){dst=old;}} restore{game.player,game.player};
        game.player=sample;game.placeHands();
        hands(game,latePaused,1,1);++lateSamples;
    }
    void begin(const Game &game,float aspect,float tanY,bool paused){
        timing.begin(ctx.Get());
        if(timing.budget.changed){
            trace<<"Internal scale "<<timing.budget.fraction<<std::endl;
            timing.budget.changed=false;
        }
        // Independent immutable inputs. The GPU starts on stationary casters
        // while workers produce actor geometry and skin palettes.
        rift::Jobs::Group work;
        rift::jobs().fork(work,[&]{models::actors(dyn,game);});
        figures.schedule(game,work);
        city.prepare(game,low);stream(game);
        for(int j=0;j<3;j++)tex(j+6,materials.maps[j].Get());
        ctx->RSSetState(raster.Get());
        ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        ctx->VSSetConstantBuffers(0,1,cb.GetAddressOf());ctx->PSSetConstantBuffers(0,1,cb.GetAddressOf());
        for(int i=0;i<4;i++)ctx->PSSetSamplers(i,1,sampler[i].GetAddressOf());
        g={};g.time=game.time;g.detailed=low?0.f:1.f;g.texel=1.f/sunSize;
        g.lightZ=roundf(clamp(game.player.head.p.z-3.f,-65.f,-6.f)*8.f)/8.f;
        g.blast=game.kit.flare;g.blastFade=game.kit.glow*2.42f;
        g.focus=sat(game.kit.slow*5.f);g.night=sat(game.kit.blackout*2.f);g.zoom=sat(game.kit.dash*7);
        g.transfer=game.cameraBlocked()?1.f:game.phase==Phase::Transit?sat(1.2f-game.delay*3.1f):sat(game.arrival/.36f);
        tex(11,field.view.Get());tex(14,field.visibility.Get());
        g.act=float(game.act());g.zone=float(game.mission()%5);g.stop=float(game.slot());g.weapon=float(game.equipped);
        g.sun=norm({.295f-g.stop*.041f,.327f+g.zone*.025f,-1});
        if(game.act()==1)g.sun=norm({-.33f,.88f,.52f});
        if(game.act()==2)g.sun=norm({.79f,.34f,-.68f});
        g.lightX=norm(cross(Y,g.sun));g.lightY=cross(g.sun,g.lightX);
        env.data.fit(game.player.head.p,g.lightX,g.lightY,sunSize,low);
        if(!(env.data.effects&rift::radiance::Shadows)){
            env.data.cascades[0]=env.data.cascades[env.data.count-1];env.data.count=1;
        }
        env.begin(device.Get(),ctx.Get(),g.sun.y);
        g.hit=game.damage*2.38f;g.block=game.block*4;
        g.flash=game.flash*16;g.muzzle=game.player.gun.pt({0,.027f,-game.barrel()});
        auto& grid=clustered.grid;
        grid.clear();
        for(const auto& lamp:emitters)
            if((env.data.effects&rift::radiance::Area)||dot(lamp.halfU,lamp.halfU)==0)grid.add(lamp);
        for(auto& bolt:game.bolts)grid.add({bolt.pos,3.1f,{2.3f,.15f,.029f},2});
        for(auto& mark:game.impacts.marks)if(mark.age<.22f)
            grid.add({mark.centre+mark.normal*.08f,1.52f,mark.color*(1-mark.age/.22f),2});
        for(auto& d:game.drones)if(d.enemy()&&d.awake&&d.line){
            float power=d.recoil>0?3.2f*d.recoil/.21f:d.next<.68f?1.5f:.43f;
            grid.add({d.pos+Y*.18f+norm(game.player.head.p-d.pos)*.46f,3.5f,V{1,.063f,.014f}*power,2});
        }
        clustered.bind(ctx.Get(),game.impacts);
        size_t visible=0;
        for(auto &d:game.drones){
            if(!d.enemy()||route::range(d.pos,game.player.head.p)>17)continue;
            if(visible>=5)break;
            size_t i=visible++;
            if(d.kind==Merc||d.kind==Android)g.contact[i]={d.pos.x,d.pos.z,game.plan.ground(d.pos),4.5f};
            else if(d.enemy())g.contact[i]={d.pos.x,d.pos.z,0,.63f};
        }
        auto staticPass=[&](int pass,gpu::DepthStencilView* target,UINT res){
            bind(nullptr,target,res,res);constants(pass);
            draw(station,nullptr);city.draw(ctx.Get(),g,true);
            ctx->OMSetRenderTargets(0,nullptr,nullptr);
        };
        tex(1,nullptr);tex(12,nullptr);tex(13,nullptr);
        for(UINT k=0;k<env.data.count;k++){
            auto& a=env.data.cascades[k];
            if(!cacheShadows||shadowState[k].update(game.index,g.sun,a.xyz,a.w)){
                env.data.split=k;env.apply(ctx.Get());staticPass(2,staticDepth.layer[k].Get(),sunSize);++shadowMisses;
            }else ++shadowHits;
        }
        const int key=g.lightZ< -48?3:g.lightZ< -34?2:g.lightZ< -19?1:0;
        if(!low&&game.act()==1&&(!cacheShadows||shopKey!=key)){
            for(int i=0;i<2;i++)staticPass(10+i,staticShop[i].dsv.Get(),1024);
            shopKey=key;
        }
        if(roofSection!=game.index&&(env.data.effects&rift::radiance::Particles)){
            bind(nullptr,roofs.dsv.Get(),384,1152);constants(12);
            draw(station,nullptr);city.draw(ctx.Get(),g,true);
            ctx->OMSetRenderTargets(0,nullptr,nullptr);roofSection=game.index;
        }
        work.join();
        figures.assemble(dyn,game);
        if(visibility.enabled)figures.bounds();
        upload(actors,dyn);dyn.v.clear();
        if(!lateEnabled)hands(game,paused,aspect,tanY);else latePaused=paused;
        auto moving=[&](int pass,gpu::DepthStencilView* z,UINT res,gpu::Texture2D* dst,gpu::Texture2D* src,UINT slice){
            ctx->CopySubresourceRegion(dst,slice,0,0,0,src,slice,nullptr);
            D3D11_VIEWPORT vp{0,0,float(res),float(res),0,1};ctx->RSSetViewports(1,&vp);
            ctx->OMSetRenderTargets(0,nullptr,z);constants(pass);
            draw(actors,nullptr);figures.draw(ctx.Get(),false,true);
            ctx->OMSetRenderTargets(0,nullptr,nullptr);
        };
        for(UINT k=0;k<env.data.count;k++){
            env.data.split=k;env.apply(ctx.Get());
            moving(2,shadow.layer[k].Get(),sunSize,shadow.tex.Get(),staticDepth.tex.Get(),k);
        }
        if(!low&&game.act()==1)for(int i=0;i<2;i++){
            moving(10+i,shopDepth[i].dsv.Get(),1024,shopDepth[i].tex.Get(),staticShop[i].tex.Get(),0);
            tex(12+i,shopDepth[i].srv.Get());
        }
        tex(0,noise.srv.Get());tex(1,shadow.srv.Get());
        // Static-only pass. Keep the six faces at a common time and use the
        // same source geometry for the whole cube. Never bake the player.
        Globals saved=g;
        reflections.bake(ctx.Get(),captureAll?36:1,[&](Frame view,auto* color,auto* z,UINT size){
            g.eye=view.p;g.right=view.x;g.up=view.y;g.back=view.z;
            g.l=g.b=-1;g.r=g.t=1;g.dx=g.dy=1.f/size;
            g.flash=g.blastFade=g.time=g.night=g.detailed=0;
            for(auto& c:g.contact)c={};
            bind(color,z,size,size);constants(3);
            draw(station,surface.Get());city.draw(ctx.Get(),g);screen(sky.Get());
        });
        g=saved;
        vector<rift::radiance::Weather::Particle> births;
        if(env.data.effects&rift::radiance::Particles){
            for(auto &s:game.sparks)if(s.hot&&births.size()<rift::radiance::Weather::maxSparks)
                births.push_back({s.pos,s.age,s.velocity,game.plan.ground(s.pos)+.018f});
            env.data.gravity=game.lowG()?1.3f:9.8f;
            constants(0);
            weather.simulate(ctx.Get(),env,cb.Get(),roofs.srv.Get(),sampler[3].Get(),births,
                game.act()==2?0:game.act()==1?(low?1100:3200):(low?520:1600));
        }else weather.count=0;
#ifdef RIFT_NATIVE12
        // Submit shared work immediately. Refresh poses and record the eyes
        // while the direct queue is processing shadow maps and probes.
        ctx->submit();
#endif
    }
    static void cameraData(Globals& data,const Camera& camera,float sign=1){
        auto a=camera.pose;
        data.l=camera.l;data.r=camera.r;data.b=camera.b;data.t=camera.t;
        data.eye=a.p;data.right=a.x;data.up=a.y;data.back=a.z;
        data.eye.y*=sign;data.right.y*=sign;data.up.y*=sign;data.back.y*=sign;
    }
    void geometry(const Camera&camera,UINT w,UINT h,const Camera* other=nullptr,const rift::HiddenArea* masks=nullptr){
        w=timing.budget.scaled(w);h=timing.budget.scaled(h);
        resources(w,h);g.dx=1.f/w;g.dy=1.f/h;
        eyes=other?2:1;env.data.weather=eyes;env.data.slice=0;
        auto view=[&](float sign,int pass){
            cameraData(g,camera,sign);
            Globals second=g;
            if(other){
                env.data.secondEye(*other,sign<0);
                cameraData(second,*other,sign);
            }
            env.apply(ctx.Get());constants(pass);
            bool compact=pass==0&&visibility.enabled&&packets.count;
            gpu::Buffer* skinArgs=nullptr;
            if(pass==0){
                ctx->OMSetDepthStencilState(readWrite.Get(),0);
                if(other){
                    // Hidden-area geometry and tangent-space frusta belong to individual eyes.
                    for(UINT i=0;i<2;i++){
                        hidden.select(device.Get(),i,masks[i]);
                        if(hidden.active<0)continue;
                        ctx->OMSetRenderTargets(0,nullptr,depth.layer[i].Get());
                        cameraData(g,i?*other:camera);constants(0);hidden.draw(ctx.Get());
                    }
                    cameraData(g,camera);constants(0);
                    ctx->OMSetRenderTargets(1,scene.rtv.GetAddressOf(),depth.dsv.Get());
                }else hidden.draw(ctx.Get());
                if(compact)visibility.dispatch(ctx.Get(),packets,camera,other,w,h,nullptr);
                draw(station,nullptr,compact);draw(actors,nullptr);
                if(compact){
                    ctx->OMSetRenderTargets(0,nullptr,nullptr);
                    visibility.dispatch(ctx.Get(),packets,camera,other,w,h,depth.srv.Get());
                    skinArgs=visibility.actors(ctx.Get(),figures.draws);
                    if(skinArgs)skinCalls+=UINT(figures.draws.size());
                    ctx->OMSetRenderTargets(1,scene.rtv.GetAddressOf(),depth.dsv.Get());
                }
            }
#ifdef RIFT_NATIVE12
            if(variableRate&&pass==0)ctx->peripheral(true,w,h);
#endif
            draw(station,surface.Get(),compact);draw(actors,surface.Get());figures.draw(ctx.Get(),false,false,eyes,skinArgs);
            city.draw(ctx.Get(),g,false,other?&second:nullptr);screen(sky.Get());
#ifdef RIFT_NATIVE12
            if(variableRate&&pass==0)ctx->peripheral(false,w,h);
#endif
        };
        tex(2,nullptr);
        if(!low){
            bind(mirror.rtv.Get(),mirrorDepth.dsv.Get(),w/2,h/2);view(-1,1);
        }else{
            const float base[4]={.19f,.24f,.26f,1};ctx->ClearRenderTargetView(mirror.rtv.Get(),base);
        }
        bind(scene.rtv.Get(),depth.dsv.Get(),w,h);
        if(other||hidden.active>=0){
            const float black[4]={0,0,0,1};
            ctx->ClearRenderTargetView(scene.rtv.Get(),black);
        }
        tex(2,mirror.srv.Get());view(1,0);constants(4);
        figures.draw(ctx.Get(),true,false,eyes);draw(gun,surface.Get());
        weather.draw(ctx.Get(),eyes);eyes=1;
    }
    void stereoViews(const Camera* cameras,const rift::HiddenArea* masks,UINT w,UINT h){
        eyeIndex=0;
        if(paired)geometry(cameras[0],w,h,cameras+1,masks);
    }
    void render(const Camera &camera,gpu::RenderTargetView *out,UINT w,UINT h,bool gamma=true){
        if(!paired)geometry(camera,w,h);
        UINT outW=w,outH=h;w=width;h=height;
        cameraData(g,camera);g.gamma=gamma?1.f:0.f;
        env.data.slice=paired?eyeIndex++:0;env.apply(ctx.Get());constants(0);
        tex(26,nullptr);
        if(env.data.effects&rift::radiance::Occlusion){
            bind(occlusion.rtv.Get(),nullptr,w/2,h/2);
            tex(5,depth.srv.Get());screen(horizon.Get());
        }
        bind(glow.rtv.Get(),nullptr,w/4,h/4);tex(3,scene.srv.Get());tex(5,depth.srv.Get());screen(down.Get());
        bind(blurTemp.rtv.Get(),nullptr,w/4,h/4);tex(4,glow.srv.Get());constants(6);screen(blur.Get());
        tex(4,nullptr);bind(glow.rtv.Get(),nullptr,w/4,h/4);tex(4,blurTemp.srv.Get());constants(7);screen(blur.Get());
        bind(out,nullptr,outW,outH);tex(4,glow.srv.Get());tex(5,depth.srv.Get());
        tex(26,occlusion.srv.Get());constants(low?9:8);screen(post.Get());
        draw(interfaceVB,hud.Get());
        ctx->OMSetRenderTargets(0,nullptr,nullptr);
        tex(3,nullptr);tex(4,nullptr);tex(5,nullptr);
    }
    void preview(){
        if(!swap || !mirrorW)return;
        bind(target(monitor.rtv.Get()),nullptr,mirrorW,mirrorH);
        tex(3,scene.srv.Get());tex(4,glow.srv.Get());tex(5,depth.srv.Get());
        g.gamma=1;constants(9);screen(post.Get());draw(interfaceVB,hud.Get());
        ctx->OMSetRenderTargets(0,nullptr,nullptr);
        tex(3,nullptr);tex(4,nullptr);tex(5,nullptr);
        auto status=present(0,DXGI_PRESENT_DO_NOT_WAIT);
        if(status!=DXGI_ERROR_WAS_STILL_DRAWING)HR(status);
    }
    void finish(){
        trace<<"Cached shadow layers "<<shadowHits<<" reused, "<<shadowMisses<<" refreshed, "
             <<indirectCalls<<" indirect draws, "<<lateSamples<<" late poses, "
             <<skinCalls<<" indirect character spans"<<std::endl;
#ifdef RIFT_NATIVE12
        trace<<"Async weather dispatches "<<ctx->asyncCount<<std::endl;
        ctx->drain();
#else
        ctx->ClearState();
        D3D11_QUERY_DESC desc{D3D11_QUERY_EVENT,0};
        ComPtr<gpu::Query> fence;
        HR(device->CreateQuery(&desc,&fence));
        ctx->End(fence.Get());ctx->Flush();
        while(ctx->GetData(fence.Get(),nullptr,0,0)==S_FALSE)Sleep(1);
#endif
    }
};
