// SPDX-License-Identifier: MIT
#pragma once
#include "foundry.hpp"
#include "timing.hpp"
#include "models.hpp"
#include "materials.hpp"
#include "lightfield.hpp"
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
    struct {V p;float w;} lamps[5];
    float act,zone,stop,weapon;
    struct {float x,z,floor,radius;} contact[5];
    float detailed,texel,lightZ,transfer;
    V blast;float blastFade;
    float focus,night,zoom,unused;
};
static_assert(sizeof(Globals)==368);
struct Image {
    ComPtr<ID3D11Texture2D> tex;
    ComPtr<ID3D11ShaderResourceView> srv;
    ComPtr<ID3D11RenderTargetView> rtv;
    ComPtr<ID3D11DepthStencilView> dsv;
};
struct Buffer {
    ComPtr<ID3D11Buffer> gpu;
    UINT count=0,capacity=0;
};
struct Renderer {
    ComPtr<ID3D11Device> device;
    ComPtr<ID3D11DeviceContext> ctx;
    ComPtr<IDXGIFactory1> factory;
    ComPtr<IDXGISwapChain> swap;
    ComPtr<ID3D11Buffer> cb;
    ComPtr<ID3D11InputLayout> layout;
    ComPtr<ID3D11VertexShader> mainVS,screenVS;
    ComPtr<ID3D11PixelShader> surface,sky,post,down,blur,hud;
    ComPtr<ID3D11RasterizerState> raster;
    ComPtr<ID3D11SamplerState> sampler[4];
    ComPtr<ID3D11DepthStencilState> readWrite,disabled;
    Image noise,shadow,scene,depth,mirror,mirrorDepth,glow,blurTemp,monitor;
    Buffer station,actors,gun,interfaceVB;
    Mesh dyn;
    Materials materials;
    rigs::Set figures;
    streets::City city;
    LightField field;
    Image shopDepth[2];
    UINT sunSize=3072;
    int lastScene=-1;
    struct Staging {
        Mesh geometry;
        vector<LightField::Sample> light;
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
    void initDevice(const LUID* luid,bool software=false){
        HR(CreateDXGIFactory1(IID_PPV_ARGS(&factory)));
        ComPtr<IDXGIAdapter1> adapter;
        if(luid){
            for(UINT i=0;factory->EnumAdapters1(i,adapter.ReleaseAndGetAddressOf())==S_OK;i++){
                DXGI_ADAPTER_DESC1 d{};adapter->GetDesc1(&d);
                if(!memcmp(&d.AdapterLuid,luid,sizeof(LUID)))break;
                adapter.Reset();
            }
            if(!adapter)throw std::runtime_error("OpenXR graphics adapter was not found.");
        }
        D3D_FEATURE_LEVEL levels[]={D3D_FEATURE_LEVEL_11_1,D3D_FEATURE_LEVEL_11_0};
        auto driver=adapter?D3D_DRIVER_TYPE_UNKNOWN:software?D3D_DRIVER_TYPE_WARP:D3D_DRIVER_TYPE_HARDWARE;
        HR(D3D11CreateDevice(adapter.Get(),driver,nullptr,D3D11_CREATE_DEVICE_BGRA_SUPPORT,
            levels,2,D3D11_SDK_VERSION,&device,nullptr,&ctx));
        ComPtr<IDXGIDevice> dx; HR(device.As(&dx)); ComPtr<IDXGIAdapter> a;HR(dx->GetAdapter(&a));
        DXGI_ADAPTER_DESC d{}; a->GetDesc(&d);
        trace<<"Adapter: "<<fs::path(d.Description).string()<<std::endl;
    }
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
        HR(factory->CreateSwapChain(device.Get(),&d,&swap));
        factory->MakeWindowAssociation(hwnd,DXGI_MWA_NO_ALT_ENTER);
        HR(swap->GetBuffer(0,IID_PPV_ARGS(&monitor.tex)));
        HR(device->CreateRenderTargetView(monitor.tex.Get(),nullptr,&monitor.rtv));
    }
    void resources(UINT w,UINT h){
        if(w==width && h==height)return;
        width=w;height=h;
        scene=image(w,h,hdr);depth=image(w,h,zFormat);
        mirror=image(w/2,h/2,hdr);mirrorDepth=image(w/2,h/2,zFormat);
        glow=image(w/4,h/4,hdr);blurTemp=image(w/4,h/4,hdr);
        trace<<"Render resolution: "<<w<<" x "<<h<<std::endl;
    }
    ComPtr<ID3DBlob> compile(const char*entry,const char*profile){
        ComPtr<ID3DBlob> bytecode,errors;
        HRESULT result=D3DCompileFromFile((root/"src"/"scene.hlsl").c_str(),nullptr,nullptr,
            entry,profile,D3DCOMPILE_OPTIMIZATION_LEVEL3|D3DCOMPILE_ENABLE_STRICTNESS,0,&bytecode,&errors);
        if(errors)trace<<static_cast<char*>(errors->GetBufferPointer())<<std::endl;
        check(result,entry);return bytecode;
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
        auto ps=[&](const char*entry,ComPtr<ID3D11PixelShader>&p){
            auto code=compile(entry,"ps_5_0");
            HR(device->CreatePixelShader(code->GetBufferPointer(),code->GetBufferSize(),nullptr,&p));
        };
        ps("SurfacePS",surface);ps("SkyPS",sky);ps("BloomPS",down);ps("BlurPS",blur);
        ps("PostPS",post);ps("OverlayPS",hud);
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
        generateNoise();sunSize=low?1536:3072;
        shadow=image(sunSize,sunSize,zFormat);
        if(!low)for(auto &map:shopDepth)map=image(1024,1024,zFormat);
        field.setup(device.Get());nextField.setup(device.Get());
        city.setup(device.Get(),ctx.Get(),compile("StreetVS","vs_5_0").Get(),compile("StreetPS","ps_5_0").Get());
        materials.load(device.Get(),ctx.Get());
        figures.setup(device.Get(),ctx.Get(),compile("SkinVS","vs_5_0").Get(),compile("SkinPS","ps_5_0").Get());
    }
    void constants(int pass){
        g.pass=float(pass);ctx->UpdateSubresource(cb.Get(),0,nullptr,&g,0,0);
    }
    void tex(UINT slot,ID3D11ShaderResourceView*view){ctx->PSSetShaderResources(slot,1,&view);}
    void bind(ID3D11RenderTargetView*color,ID3D11DepthStencilView*z,UINT w,UINT h){
        D3D11_VIEWPORT vp{0,0,float(w),float(h),0,1};ctx->RSSetViewports(1,&vp);
        ctx->OMSetRenderTargets(color?1:0,color?&color:nullptr,z);
        if(z)ctx->ClearDepthStencilView(z,D3D11_CLEAR_DEPTH,1,0);
    }
    void draw(const Buffer &b,ID3D11PixelShader*ps){
        if(!b.count)return;
        ctx->OMSetDepthStencilState(ps==hud.Get()?disabled.Get():readWrite.Get(),0);
        ctx->VSSetShader(mainVS.Get(),nullptr,0);ctx->PSSetShader(ps,nullptr,0);
        UINT size=sizeof(Vertex),offset=0;
        ctx->IASetInputLayout(layout.Get());
        ctx->IASetVertexBuffers(0,1,b.gpu.GetAddressOf(),&size,&offset);
        ctx->Draw(b.count,0);
    }
    void screen(ID3D11PixelShader*shader){
        ctx->OMSetDepthStencilState(shader==sky.Get()?readWrite.Get():disabled.Get(),0);ctx->IASetInputLayout(nullptr);
        ctx->VSSetShader(screenVS.Get(),nullptr,0);ctx->PSSetShader(shader,nullptr,0);ctx->Draw(3,0);
    }
    // Only CPU data crosses the worker boundary. The render thread owns all
    // D3D11 resources. Prep one section ahead while the player is still outside.
    void stream(const Game &game){
        if(pending.valid()&&pending.wait_for(std::chrono::seconds(0))==std::future_status::ready){
            auto next=pending.get();
            if(requested==game.index||requested==game.index+1){
                upload(nextStation,next.geometry);
                nextField.upload(ctx.Get(),next.light);
                resident=requested;
                trace<<"Prefetched stop "<<resident+1<<std::endl;
            }
        }
        if(game.index!=lastScene){
            tex(11,nullptr);
            if(game.index==resident){
                std::swap(station,nextStation);std::swap(field,nextField);resident=-1;
                trace<<"Walk-through handoff"<<std::endl;
            }else{
                Mesh map;places::build(map,game);upload(station,map);
                field.upload(ctx.Get(),LightField::bake(map,city));
            }
            lastScene=game.index;trace<<"Stop "<<lastScene+1<<" static triangles "<<station.count/3<<std::endl;
        }
        if(game.slot()==4||!game.fighting()||game.body().z> -10||pending.valid()||resident==game.index+1)return;
        std::array<V,streets::Count> sizes{};
        for(int k=0;k<streets::Count;k++)sizes[k]=city.parts[k].size;
        requested=game.index+1;
        pending=std::async(std::launch::async,[sizes,index=requested](){
            Game section;section.restore({index});Staging result;
            streets::City buildings;
            for(int k=0;k<streets::Count;k++)buildings.parts[k].size=sizes[k];
            buildings.prepare(section);
            places::build(result.geometry,section);
            result.light=LightField::bake(result.geometry,buildings);
            return result;
        });
    }
    void begin(const Game &game,float aspect,float tanY,bool paused){
        city.prepare(game);
        stream(game);
        timing.begin(ctx.Get());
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
        tex(11,field.view.Get());
        g.act=float(game.act());g.zone=float(game.mission()%5);g.stop=float(game.slot());g.weapon=float(game.equipped);
        g.sun=norm({.295f-g.stop*.041f,.327f+g.zone*.025f,-1});
        if(game.act()==1)g.sun=norm({-.33f,.88f,.52f});
        if(game.act()==2)g.sun=norm({.79f,.34f,-.68f});
        g.lightX=norm(cross(Y,g.sun));g.lightY=cross(g.sun,g.lightX);
        g.hit=game.damage*2.38f;g.block=game.block*4;
        g.flash=game.flash*16;g.muzzle=game.player.gun.pt({0,.027f,-game.barrel()});
        size_t visible=0;
        for(auto &d:game.drones){
            if(!d.enemy()||route::range(d.pos,game.player.head.p)>17)continue;
            if(visible>=5)break;
            size_t i=visible++;
            if(d.kind==Merc||d.kind==Android)g.contact[i]={d.pos.x,d.pos.z,game.plan.ground(d.pos),4.5f};
            else if(d.enemy())g.contact[i]={d.pos.x,d.pos.z,0,.63f};
            g.lamps[i]={d.pos+Z*.55f,!d.awake||!d.line?0.f:d.next<.68f?5.f:1.37f};
        }
        models::actors(dyn,game);figures.prepare(dyn,game);upload(actors,dyn);dyn.v.clear();
        if(game.player.tracked)models::weapons(dyn,game);
        upload(gun,dyn);models::interfaceMesh(dyn,game,paused,aspect,tanY);upload(interfaceVB,dyn);
        auto depthPass=[&](int pass,Image &target,UINT res){
            bind(nullptr,target.dsv.Get(),res,res);constants(pass);
            draw(station,nullptr);draw(actors,nullptr);figures.draw(ctx.Get(),false,true);
            city.draw(ctx.Get(),g,true);
            ctx->OMSetRenderTargets(0,nullptr,nullptr);
        };
        tex(1,nullptr);tex(12,nullptr);tex(13,nullptr);
        depthPass(2,shadow,sunSize);
        if(!low&&game.act()==1){
            for(int i=0;i<2;i++){
                depthPass(10+i,shopDepth[i],1024);
                tex(12+i,shopDepth[i].srv.Get());
            }
        }
        tex(0,noise.srv.Get());tex(1,shadow.srv.Get());
    }
    void render(const Camera &camera,ID3D11RenderTargetView *out,UINT w,UINT h,bool gamma=true){
        resources(w,h);g.dx=1.f/w;g.dy=1.f/h;g.gamma=gamma?1.f:0.f;
        g.l=camera.l;g.r=camera.r;g.b=camera.b;g.t=camera.t;
        Frame a=camera.pose;
        auto view=[&](float flip,int pass){
            g.eye=a.p;g.right=a.x;g.up=a.y;g.back=a.z;
            g.eye.y*=flip; g.right.y*=flip; g.up.y*=flip; g.back.y*=flip;
            constants(pass);
            // Prime depth so occluded buildings and deck plates skip surface shading.
            if(pass==0){draw(station,nullptr);draw(actors,nullptr);}
            draw(station,surface.Get());draw(actors,surface.Get());figures.draw(ctx.Get());city.draw(ctx.Get(),g);screen(sky.Get());
        };
        tex(2,nullptr);
        if(!low){
            bind(mirror.rtv.Get(),mirrorDepth.dsv.Get(),w/2,h/2);view(-1,1);
        }else{
            const float base[4]={.19f,.24f,.26f,1};ctx->ClearRenderTargetView(mirror.rtv.Get(),base);
        }
        bind(scene.rtv.Get(),depth.dsv.Get(),w,h);
        tex(2,mirror.srv.Get());view(1,0);constants(4);figures.draw(ctx.Get(),true);draw(gun,surface.Get());
        bind(glow.rtv.Get(),nullptr,w/4,h/4);tex(3,scene.srv.Get());tex(5,depth.srv.Get());screen(down.Get());
        bind(blurTemp.rtv.Get(),nullptr,w/4,h/4);tex(4,glow.srv.Get());constants(6);screen(blur.Get());
        tex(4,nullptr);bind(glow.rtv.Get(),nullptr,w/4,h/4);tex(4,blurTemp.srv.Get());constants(7);screen(blur.Get());
        bind(out,nullptr,w,h);tex(4,glow.srv.Get());tex(5,depth.srv.Get());
        constants(low?9:8);screen(post.Get());
        draw(interfaceVB,hud.Get());
        ctx->OMSetRenderTargets(0,nullptr,nullptr);
        tex(3,nullptr);tex(4,nullptr);tex(5,nullptr);
    }
    void preview(){
        if(!swap || !mirrorW)return;
        bind(monitor.rtv.Get(),nullptr,mirrorW,mirrorH);
        tex(3,scene.srv.Get());tex(4,glow.srv.Get());tex(5,depth.srv.Get());
        g.gamma=1;constants(9);screen(post.Get());draw(interfaceVB,hud.Get());
        ctx->OMSetRenderTargets(0,nullptr,nullptr);
        tex(3,nullptr);tex(4,nullptr);tex(5,nullptr);
        auto status=swap->Present(0,DXGI_PRESENT_DO_NOT_WAIT);
        if(status!=DXGI_ERROR_WAS_STILL_DRAWING)HR(status);
    }
    void finish(){
        ctx->ClearState();
        D3D11_QUERY_DESC desc{D3D11_QUERY_EVENT,0};
        ComPtr<ID3D11Query> fence;
        HR(device->CreateQuery(&desc,&fence));
        ctx->End(fence.Get());ctx->Flush();
        while(ctx->GetData(fence.Get(),nullptr,0,0)==S_FALSE)Sleep(1);
    }
    void capture(ID3D11Texture2D*source,const fs::path &file){
        D3D11_TEXTURE2D_DESC d{};source->GetDesc(&d);
        d.BindFlags=d.MiscFlags=0;d.Usage=D3D11_USAGE_STAGING;d.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
        ComPtr<ID3D11Texture2D> copy;HR(device->CreateTexture2D(&d,nullptr,&copy));
        ctx->CopyResource(copy.Get(),source);
        D3D11_MAPPED_SUBRESOURCE data{}; HR(ctx->Map(copy.Get(),0,D3D11_MAP_READ,0,&data));
        BITMAPINFOHEADER info{};info.biSize=sizeof(info);info.biWidth=d.Width;info.biHeight=-LONG(d.Height);
        info.biPlanes=1;info.biBitCount=32;info.biSizeImage=d.Width*d.Height*4;
        BITMAPFILEHEADER bmp{};bmp.bfType=0x4d42;bmp.bfOffBits=sizeof(bmp)+sizeof(info);bmp.bfSize=bmp.bfOffBits+info.biSizeImage;
        std::ofstream stream(file,std::ios::binary);
        stream.write((char*)&bmp,sizeof bmp);stream.write((char*)&info,sizeof info);
        vector<uint8_t> line(d.Width*4);
        for(UINT row=0;row<d.Height;row++){
            memcpy(line.data(),(uint8_t*)data.pData+row*data.RowPitch,line.size());
            if(d.Format!=DXGI_FORMAT_B8G8R8A8_UNORM && d.Format!=DXGI_FORMAT_B8G8R8A8_UNORM_SRGB && d.Format!=DXGI_FORMAT_B8G8R8A8_TYPELESS)
                for(UINT x=0;x<d.Width;x++)std::swap(line[x*4],line[x*4+2]);
            stream.write((char*)line.data(),line.size());
        }
        ctx->Unmap(copy.Get(),0);
        if(!stream)throw std::runtime_error("Could not save capture.");
    }
};
