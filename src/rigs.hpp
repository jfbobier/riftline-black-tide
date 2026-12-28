// SPDX-License-Identifier: MIT
#pragma once
#include "materials.hpp"
#include "game.hpp"
#include "mesh.hpp"

// The converter retains indexed triangles, authored UVs and four bone influences.
// One palette per instance, shared by the shadow pass, reflections and both eyes.
namespace rigs {
enum Model { Trooper, Automaton, Sidearm, Automatic, Energy, Glove, Walker, Count };
struct Row {float a,b,c,d;};
struct Joint {
    Row x,y,z;
    Frame frame()const{return {{x.d,y.d,z.d},{x.a,y.a,z.a},{x.b,y.b,z.b},{x.c,y.c,z.c}};}
    static Joint from(Frame f){return {{f.x.x,f.y.x,f.z.x,f.p.x},{f.x.y,f.y.y,f.z.y,f.p.y},{f.x.z,f.y.z,f.z.z,f.p.z}};}
};
inline Frame compose(Frame a,Frame b){return {a.pt(b.p),a.dir(b.x),a.dir(b.y),a.dir(b.z)};}
inline Frame scaled(Frame a,float s){return {a.p,a.x*s,a.y*s,a.z*s};}
inline Frame mix(Frame a,Frame b,float s){return {lerp(a.p,b.p,s),lerp(a.x,b.x,s),lerp(a.y,b.y,s),lerp(a.z,b.z,s)};}
struct Palette {Joint joint[24];float role,hurt,charge,fade;};
struct Span {UINT texture,count;};
struct Clip {
    UINT frames,bones;vector<Joint> data;
    Frame sample(UINT j,float u,bool loop)const{
        float t=loop?(u-floorf(u))*frames:sat(u)*(frames-1);
        UINT a=min(UINT(t),frames-1),b=loop?(a+1)%frames:min(a+1,frames-1);
        return mix(data[a*bones+j].frame(),data[b*bones+j].frame(),t-a);
    }
};
struct Geometry {ComPtr<ID3D11Buffer> vertices,indices;vector<Span> spans;vector<Clip> clips;};
struct Instance {Model model;Palette pose;};
inline float cycle(const Game&g){return sat(g.flash/(g.equipped==Prism?.026f:.062f));}
inline Frame hand(const Game&g){
    float lift=sinf(pi*sat(g.drawTime/.29f)),kick=cycle(g);
    float bash=g.player.vr?0:sinf(pi*sat(g.kit.swing/.324f));
    float spin=g.player.vr?0:2*pi*sat(g.kit.spin/.56f);
    return g.player.gun.at({-.185f*bash,-.10f*lift+.071f*bash,.019f*kick-.237f*bash}).rotateZ(-.43f*lift+1.42f*bash+spin)
        .rotateX(-.46f*lift+(g.equipped==Warden?.074f:.028f)*kick);
}
inline void loadMap(ID3D11Device*d,ID3D11DeviceContext*c,const fs::path&file,ComPtr<ID3D11ShaderResourceView>&map){
    Gdiplus::Bitmap bmp(file.c_str(),FALSE);
    UINT w=bmp.GetWidth(),h=bmp.GetHeight();
    if(!w||!h||w>4096||h>4096)throw std::runtime_error("Check model texture "+file.filename().string());
    D3D11_TEXTURE2D_DESC desc{};desc.Width=w;desc.Height=h;desc.ArraySize=1;desc.SampleDesc.Count=1;
    desc.Format=DXGI_FORMAT_B8G8R8A8_UNORM;
    desc.BindFlags=D3D11_BIND_RENDER_TARGET|D3D11_BIND_SHADER_RESOURCE;
    desc.MiscFlags=D3D11_RESOURCE_MISC_GENERATE_MIPS;
    ComPtr<ID3D11Texture2D> texture;
    HR(d->CreateTexture2D(&desc,nullptr,&texture));
    Gdiplus::Rect box(0,0,w,h);Gdiplus::BitmapData bits{};
    if(bmp.LockBits(&box,Gdiplus::ImageLockModeRead,PixelFormat32bppARGB,&bits)!=Gdiplus::Ok)
        throw std::runtime_error("Cannot decode "+file.filename().string());
    c->UpdateSubresource(texture.Get(),0,nullptr,bits.Scan0,bits.Stride,0);bmp.UnlockBits(&bits);
    HR(d->CreateShaderResourceView(texture.Get(),nullptr,&map));c->GenerateMips(map.Get());
}
struct Set {
    Geometry meshes[Count];
    ComPtr<ID3D11ShaderResourceView> materials[12][2];
    ComPtr<ID3D11VertexShader> vs;
    ComPtr<ID3D11PixelShader> ps;
    ComPtr<ID3D11Buffer> constants;
    ComPtr<ID3D11InputLayout> layout;
    vector<Instance> actors,weapons;
    void setup(ID3D11Device*d,ID3D11DeviceContext*c,ID3DBlob*v,ID3DBlob*p){
        HR(d->CreateVertexShader(v->GetBufferPointer(),v->GetBufferSize(),nullptr,&vs));
        HR(d->CreatePixelShader(p->GetBufferPointer(),p->GetBufferSize(),nullptr,&ps));
        D3D11_INPUT_ELEMENT_DESC format[]={
            {"POSITION",0,DXGI_FORMAT_R32G32B32_FLOAT,0,0,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"NORMAL",0,DXGI_FORMAT_R32G32B32_FLOAT,0,12,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"TANGENT",0,DXGI_FORMAT_R32G32B32A32_FLOAT,0,24,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"TEXCOORD",0,DXGI_FORMAT_R32G32_FLOAT,0,40,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"BLENDINDICES",0,DXGI_FORMAT_R8G8B8A8_UINT,0,48,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"BLENDWEIGHT",0,DXGI_FORMAT_R8G8B8A8_UNORM,0,52,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"COLOR",0,DXGI_FORMAT_R8G8B8A8_UNORM,0,56,D3D11_INPUT_PER_VERTEX_DATA,0}};
        HR(d->CreateInputLayout(format,7,v->GetBufferPointer(),v->GetBufferSize(),&layout));
        D3D11_BUFFER_DESC cb{};cb.ByteWidth=sizeof(Palette);cb.BindFlags=D3D11_BIND_CONSTANT_BUFFER;
        HR(d->CreateBuffer(&cb,nullptr,&constants));
        fs::path folder=root/"assets"/"actors";
        std::ifstream f(folder/"models.rig",std::ios::binary);
        auto bad=[](){throw std::runtime_error("Missing or invalid assets/actors/models.rig");};
        auto read=[&](void*where,size_t n){if(!f.read(static_cast<char*>(where),n))bad();};
        auto number=[&](){UINT n;read(&n,4);return n;};
        if(number()!=0x32474952||number()!=Count)bad();
        UINT total=0;
        int model=0;
        for(auto &g:meshes){
            UINT nv=number(),ni=number(),ng=number(),nc=number();
            if(!nv||nv>500000||!ni||ni>3000000||!ng||ng>64||nc>32||nc<(model<2?5u:1u))bad();
            auto buffer=[&](ID3D11Buffer**dst,UINT bytes,UINT flags){
                vector<uint8_t> data(bytes);read(data.data(),bytes);
                D3D11_SUBRESOURCE_DATA init{data.data(),0,0};
                D3D11_BUFFER_DESC info{};info.BindFlags=flags;info.ByteWidth=bytes;info.Usage=D3D11_USAGE_IMMUTABLE;
                HR(d->CreateBuffer(&info,&init,dst));
            };
            buffer(&g.vertices,nv*60,D3D11_BIND_VERTEX_BUFFER);
            buffer(&g.indices,ni*4,D3D11_BIND_INDEX_BUFFER);
            total+=ni/3;
            g.spans.resize(ng);g.clips.resize(nc);
            UINT left=ni;
            for(auto&s:g.spans){s={number(),number()};if(s.texture>12||s.count>left)bad();left-=s.count;}
            if(left)bad();
            UINT expected=0;
            for(auto&clip:g.clips){
                clip.frames=number();clip.bones=number();
                if(!expected)expected=clip.bones;
                if(!clip.frames||clip.frames>1024||!clip.bones||clip.bones>24||expected!=clip.bones)bad();
                clip.data.resize(clip.frames*clip.bones);
                read(clip.data.data(),clip.data.size()*sizeof(Joint));
            }
            model++;
        }
        BitmapLibrary gdiplus;
        for(int i=0;i<12;i++)for(int k=0;k<2;k++){
            fs::path file=folder/(std::to_string(i)+(k?"s.png":"c.jpg"));
            loadMap(d,c,file,materials[i][k]);
        }
        trace<<"Model pack "<<total<<" triangles, 7 rigs, 12 material sets"<<std::endl;
    }
    Palette& pose(Model m,Frame space,UINT clip=0,float t=0,bool held=false,float blend=0,float hurt=0,float charge=0,float falling=0){
        auto& list=held?weapons:actors;
        list.push_back({m,{}});
        Palette&pal=list.back().pose;
        pal.role=float(m);pal.hurt=hurt;pal.charge=charge;
        auto &a=meshes[m].clips[clip];
        for(UINT j=0;j<a.bones;j++){
            Frame f=a.sample(j,t,m<=Automaton);
            if(blend>0)f=mix(f,meshes[m].clips[clip+(m==Trooper?2:1)].sample(j,t,true),blend);
            if(falling>0){
                f=mix(f,meshes[m].clips[4].sample(j,falling*.632f,false),sat(falling*6.1f));
                pal.fade=sat((falling-1.96f)*2.8f);
            }
            pal.joint[j]=Joint::from(compose(space,f));
        }
        return pal;
    }
    void draw(ID3D11DeviceContext*c,bool held=false,bool depthOnly=false){
        c->VSSetShader(vs.Get(),nullptr,0);c->PSSetShader(depthOnly?nullptr:ps.Get(),nullptr,0);
        c->VSSetConstantBuffers(1,1,constants.GetAddressOf());
        c->PSSetConstantBuffers(1,1,constants.GetAddressOf());
        c->IASetInputLayout(layout.Get());
        for(auto &instance:held?weapons:actors){
            Geometry&g=meshes[instance.model];
            c->UpdateSubresource(constants.Get(),0,nullptr,&instance.pose,0,0);
            UINT stride=60,off=0;
            c->IASetVertexBuffers(0,1,g.vertices.GetAddressOf(),&stride,&off);
            c->IASetIndexBuffer(g.indices.Get(),DXGI_FORMAT_R32_UINT,0);
            for(auto s:g.spans){
                if(!depthOnly){
                    ID3D11ShaderResourceView* maps[2]={nullptr,nullptr};
                    if(s.texture<12)for(int k=0;k<2;k++)maps[k]=materials[s.texture][k].Get();
                    c->PSSetShaderResources(9,2,maps);
                }
                c->DrawIndexed(s.count,off,0);off+=s.count;
            }
        }
    }

    void character(Mesh&m,const Game&g,const Drone&d,const Fallen*dead=nullptr){
        float fall=dead?dead->age:0;
        V v=dead?dead->direction:g.player.head.p-d.pos;v.y=0;
        Frame body=facing(g.plan.stand(d.pos),v);
        if(!dead&&length(d.velocity)>.25f&&!d.line)body=facing(body.p,norm(d.velocity));
        float t=d.stride+d.seed;
        float alert=(dead||!d.line)?0.f:sat((1.12f-d.next)*3.5f),hit=dead?0.f:d.hurt*10;
        body=body.rotateX(-hit*.032f);
        M orange(0xff6022,Lamp,4),red(0xf62808,Lamp,6),ice(0xb6d3dd,Alloy),brass(0xa69a72,Alloy);
        M graphite(0x33434a,Alloy),rubber(0x161a1c,Rubber),lens(0x401f1a,Glass);
        if(d.kind==Merc){
            float crouch=sat((1.24f+body.p.y-d.pos.y)/.247f);
            int clip=dot(d.velocity,body.x)<0;
            auto &pal=pose(Trooper,body,clip,t,false,crouch,hit,alert,fall);
            Frame gun=pal.joint[15].frame();
            m.f=pal.joint[2].frame().at({.004f,1.703f,.028f});
            // Ballistic headgear, wraparound visor, ear cups, filters and comms lead.
            if(fall>1.99f){m.f={};return;}
            m.plate({0,.011f,.076f},{.209f,.074f,.077f},.024f,rubber,.012f);
            m.plate({0,.013f,.113f},{.186f,.048f,.021f},.012f,lens,.006f);
            m.box({0,.016f,.124f},{.155f,.009f,.007f},alert?orange:red);
            m.plate({0,-.07f,.08f},{.121f,.115f,.083f},.031f,graphite,.014f);
            for(int k=-2;k<=2;k++)m.box({k*.014f,-.064f,.122f},{.008f,.034f,.006f},rubber);
            for(float k:{-1.f,1.f}){
                m.plate({.118f*k,-.009f,-.039f},{.055f,.125f,.119f},.024f,rubber,.013f);
                m.tube({k*.126f,.009f,-.034f},{k*.148f,.009f,-.034f},.044f,graphite,12);
                m.tube({k*.057f,-.076f,.087f},{k*.079f,-.087f,.124f},.035f,rubber,12);
                m.tube({k*.079f,-.087f,.124f},{k*.083f,-.09f,.13f},.031f,brass,12);
                m.cable({k*.069f,-.086f,.085f},{k*.14f,-.045f,-.042f},.085f,.011f,rubber,7);
            }
            m.f=pal.joint[1].frame();
            m.box({.107f,1.437f,.14f},{.083f,.028f,.029f},rubber);
            m.box({.107f,1.437f,.157f},{.06f,.012f,.011f},red);
            if(dead||d.disarmed){m.f={};return;}
            gun.p+=gun.z*(d.next>3.45f?.02f:0);
            pose(Automatic,gun);
            m.f=gun;
            m.plate({0,.028f,.124f},{.054f,.071f,.139f},.009f,graphite,.004f);
            m.box({0,.07f,-.066f},{.041f,.034f,.105f},rubber);
            m.tube({0,.027f,-.499f},{0,.027f,-.503f},.012f,orange,12);
            m.f={};
            if(alert>0)m.tube(gun.pt({0,.027f,-.502f}),lerp(d.pos,g.player.head.p-Y*.14f,.74f),.003f,red,5);
        }else{
            bool closeRange=length(v)<2.24f;
            float charge=closeRange?max(.47f,alert):alert;
            auto &pal=pose(Automaton,body,closeRange?2:0,t*.67f,false,charge,hit,alert,fall);
            if(fall>1.99f){m.f={};return;}
            for(int i=0;i<2;i++){
                float sign=i?1.f:-1.f;
                m.f=pal.joint[3+2*i].frame();
                V p={sign*.506f,1.074f,.138f};
                m.tube(p+Y*.064f,p-Y*.09f,.088f,graphite,16,.074f);
                m.tube(p+Y*.04f,p+Y*.069f,.091f,ice,16);
                m.tube(p-Y*.086f,p-Y*.215f,.065f,rubber,16,.054f);
                for(int k=0;k<5;k++){
                    V f=p-Y*(.075f+k*.024f);
                    m.tube(f,f-Y*.009f,.075f-.003f*k,k==2?M(0xff2871,Lamp,5):graphite,16);
                }
                m.tube(p-Y*.178f,p-Y*.221f,.058f,ice,16);
                m.tube(p-Y*.219f,p-Y*.225f,.051f,rubber,16);
                m.tube(p-Y*.225f,p-Y*.228f,.035f,alert?orange:red,14);
                m.tube(p-Y*.229f,p-Y*.232f,.017f,ice,12);
                if(alert>0){V a=m.f.pt(p-Y*.234f);m.f={};m.tube(a,lerp(a,g.player.head.p,.68f),.003f,red,5);}
            }
        }
        m.f={};
    }
    void prepare(Mesh&m,const Game&g){
        actors.clear();weapons.clear();
        for(auto &d:g.drones){
            if(d.kind==Merc||d.kind==Android)character(m,g,d);
            if(d.kind==Rig){
                Frame f=facing(d.pos,g.player.head.p-d.pos);
                pose(Walker,f.rotateZ(.072f*sinf(d.age*1.89f)),0,0,false,0,d.hurt*10,d.next<.68f?1.f:0.f);
            }
        }
        for(auto &dead:g.defeated)character(m,g,dead.actor,&dead);
        int j=0;
        for(auto &drop:g.drops){
            V p=drop.pos+Y*(.059f*sinf(g.time*2.45f+j++));
            Frame a=facing(p,g.player.head.p-p).rotateY(-1.48f+.25f*sinf(g.time*1.67f));
            pose(drop.weapon==Machine?Automatic:Energy,a.at({0,0,.188f}));
        }
        if(g.player.tracked){
            Frame a=hand(g);
            float r=g.equipped==Prism?sat(g.sinceShot*4.6f):cycle(g);
            pose(Model(Sidearm+g.equipped),a,0,r,true);
            pose(Glove,a.at({.0015f,.004f,g.equipped==Warden?.014f:.01f}),0,cycle(g),true);
        }
    }
};
}
