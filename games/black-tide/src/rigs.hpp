// SPDX-License-Identifier: MIT
#pragma once
#include "packet_gpu.hpp"
#include "materials.hpp"
#include "game.hpp"
#include "mesh.hpp"
#include "plant.hpp"

// The converter retains indexed triangles, authored UVs and four bone influences.
// One palette per instance, shared by the shadow pass, reflections and both eyes.
namespace rigs {
enum Model { Trooper, Automaton, Sidearm, Automatic, Energy, Glove, Walker, Grower, Mechanic, Courier, Count };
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
    std::shared_ptr<kinetics::Motion> motion;
    Frame sample(UINT j,float u,bool loop)const{
        float t=loop?(u-floorf(u))*frames:sat(u)*(frames-1);
        UINT a=min(UINT(t),frames-1),b=loop?(a+1)%frames:min(a+1,frames-1);
        return mix(data[a*bones+j].frame(),data[b*bones+j].frame(),t-a);
    }
};
struct Geometry {rift::Bounds joints[24];ComPtr<gpu::Buffer> vertices,indices;vector<Span> spans;vector<Clip> clips;};
struct Instance {Model model;Palette pose;};
inline float cycle(const Game&g){return sat(g.flash/(g.equipped==Prism?.026f:.062f));}
inline Frame hand(const Game&g,const Pilot& display){
    float lift=sinf(pi*sat(g.drawTime/.29f)),kick=cycle(g);
    float bash=display.vr?0:sinf(pi*sat(g.kit.swing/.324f));
    float spin=display.vr?0:2*pi*sat(g.kit.spin/.56f);
    return display.gun.at({-.185f*bash,-.10f*lift+.071f*bash,.019f*kick-.237f*bash}).rotateZ(-.43f*lift+1.42f*bash+spin)
        .rotateX(-.46f*lift+(g.equipped==Warden?.074f:.028f)*kick);
}
inline void loadMap(gpu::Device*d,gpu::DeviceContext*c,const fs::path&file,ComPtr<gpu::ShaderResourceView>&map){
    Gdiplus::Bitmap bmp(file.c_str(),FALSE);
    UINT w=bmp.GetWidth(),h=bmp.GetHeight();
    if(!w||!h||w>4096||h>4096)throw std::runtime_error("Check model texture "+file.filename().string());
    D3D11_TEXTURE2D_DESC desc{};desc.Width=w;desc.Height=h;desc.ArraySize=1;desc.SampleDesc.Count=1;
    desc.Format=DXGI_FORMAT_B8G8R8A8_UNORM;
    desc.BindFlags=D3D11_BIND_RENDER_TARGET|D3D11_BIND_SHADER_RESOURCE;
    desc.MiscFlags=D3D11_RESOURCE_MISC_GENERATE_MIPS;
    ComPtr<gpu::Texture2D> texture;
    HR(d->CreateTexture2D(&desc,nullptr,&texture));
    Gdiplus::Rect box(0,0,w,h);Gdiplus::BitmapData bits{};
    if(bmp.LockBits(&box,Gdiplus::ImageLockModeRead,PixelFormat32bppARGB,&bits)!=Gdiplus::Ok)
        throw std::runtime_error("Cannot decode "+file.filename().string());
    c->UpdateSubresource(texture.Get(),0,nullptr,bits.Scan0,bits.Stride,0);bmp.UnlockBits(&bits);
    HR(d->CreateShaderResourceView(texture.Get(),nullptr,&map));c->GenerateMips(map.Get());
}
struct Set {
    Geometry meshes[Count];
    ComPtr<gpu::ShaderResourceView> materials[16][2];
    ComPtr<gpu::VertexShader> vs;
    ComPtr<gpu::PixelShader> ps;
    ComPtr<gpu::Buffer> constants;
    ComPtr<gpu::InputLayout> layout;
    vector<Instance> actors,weapons;
    void setup(gpu::Device*d,gpu::DeviceContext*c,ID3DBlob*v,ID3DBlob*p){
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
        if(number()!=0x32474952||number()!=Grower)bad();
        UINT total=0;
        int model=0;
        for(auto &g:meshes){
            if(model==Grower){
                f.close();f.open(folder/"residents.rig",std::ios::binary);
                if(!f||number()!=0x32474952||number()!=Count-Grower)
                    throw std::runtime_error("Missing or invalid assets/actors/residents.rig");
            }
            UINT nv=number(),ni=number(),ng=number(),nc=number();
            if(!nv||nv>500000||!ni||ni>3000000||!ng||ng>64||nc>32||nc<(model<2?5u:1u))bad();
            auto buffer=[&](gpu::Buffer**dst,UINT bytes,UINT flags){
                vector<uint8_t> data(bytes);read(data.data(),bytes);
                if(flags==D3D11_BIND_VERTEX_BUFFER)for(UINT i=0;i<nv;i++){
                    auto v=data.data()+i*60;V point;memcpy(&point,v,sizeof(V));
                    for(int j=0;j<4;j++)if(v[52+j]){
                        if(v[48+j]>=24)bad();
                        g.joints[v[48+j]].add(point);
                    }
                }
                D3D11_SUBRESOURCE_DATA init{data.data(),0,0};
                D3D11_BUFFER_DESC info{};info.BindFlags=flags;info.ByteWidth=bytes;info.Usage=D3D11_USAGE_IMMUTABLE;
                HR(d->CreateBuffer(&info,&init,dst));
            };
            buffer(&g.vertices,nv*60,D3D11_BIND_VERTEX_BUFFER);
            buffer(&g.indices,ni*4,D3D11_BIND_INDEX_BUFFER);
            total+=ni/3;
            g.spans.resize(ng);g.clips.resize(nc);
            UINT left=ni;
            for(auto&s:g.spans){s={number(),number()};if(s.texture>15||s.count>left)bad();left-=s.count;}
            if(left)bad();
            UINT expected=0;
            for(auto&clip:g.clips){
                clip.frames=number();clip.bones=number();
                if(!expected)expected=clip.bones;
                if(!clip.frames||clip.frames>1024||!clip.bones||clip.bones>24||expected!=clip.bones)bad();
                clip.data.resize(clip.frames*clip.bones);
                read(clip.data.data(),clip.data.size()*sizeof(Joint));
                if(model<2){
                    vector<Frame> keys;keys.reserve(clip.data.size());
                    for(auto& key:clip.data)keys.push_back(key.frame());
                    clip.motion=kinetics::compress(keys,int(clip.frames),int(clip.bones),&clip!=&g.clips.back());
                    clip.data.clear();clip.data.shrink_to_fit();
                }
            }
            if(model>=Grower&&(expected!=24||nc!=6))bad();
            model++;
        }
        BitmapLibrary gdiplus;
        for(int i=0;i<16;i++)if(i!=12)for(int k=0;k<2;k++){
            fs::path file=folder/(std::to_string(i)+(k?"s.png":"c.jpg"));
            loadMap(d,c,file,materials[i][k]);
        }
        trace<<"Model pack "<<total<<" triangles, 10 rigs, 15 material sets"<<std::endl;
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
    vector<rift::SkinDraw> draws;
    void bounds(){
        draws.clear();
        for(auto& instance:actors){
            auto& mesh=meshes[instance.model];rift::Bounds box;
            // A non-negative weighted blend is contained by the union's AABB.
            for(int i=0;i<24;i++){
                auto& b=mesh.joints[i];if(b.lo.x>b.hi.x)continue;
                Frame f=instance.pose.joint[i].frame();
                V c=f.pt((b.hi+b.lo)*.5f),h=(b.hi-b.lo)*.5f;
                auto absolute=[](V v){return V{fabsf(v.x),fabsf(v.y),fabsf(v.z)};};
                V radius=absolute(f.x)*h.x+absolute(f.y)*h.y+absolute(f.z)*h.z+V{.01f,.01f,.01f};
                box.add(c-radius);box.add(c+radius);
            }
            UINT first=0;
            for(auto& span:mesh.spans){draws.push_back({box,first,span.count});first+=span.count;}
        }
    }
    void draw(gpu::DeviceContext*c,bool held=false,bool depthOnly=false,UINT eyes=1,gpu::Buffer* commands=nullptr){
        UINT arg=0;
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
                    gpu::ShaderResourceView* maps[2]={nullptr,nullptr};
                    if(s.texture!=12)for(int k=0;k<2;k++)maps[k]=materials[s.texture][k].Get();
                    c->PSSetShaderResources(9,2,maps);
                }
                if(commands){c->DrawIndexedInstancedIndirect(commands,arg);arg+=20;}
                else c->DrawIndexedInstanced(s.count,eyes,off,0,0);
                off+=s.count;
            }
        }
    }

    struct Request {
        const Drone* npc;const Fallen* dead;
        kinetics::BodyPose pose{};
    };
    void animate(const Game&g,Request &job){
        const auto& d=*job.npc;bool bot=d.kind==Android;
        float fall=job.dead?job.dead->age:0;
        V v=route::flat(job.dead?job.dead->direction:g.player.head.p-d.pos);
        Frame body=facing(g.plan.stand(d.pos),v);
        if(!job.dead&&length(d.velocity)>.25f&&!d.line)body=facing(body.p,norm(d.velocity));
        float alert=job.dead||!d.line?0.f:sat((1.12f-d.next)*3.5f);
        float t=(d.stride+d.seed)*(bot?.67f:1.f);
        float crouch=sat((1.24f+body.p.y-d.pos.y)/.247f);
        int clip=bot?(length(v)<2.24f?2:0):int(dot(d.velocity,body.x)<0);
        float weight=bot?(clip==2?max(.47f,alert):alert):crouch;
        auto& clips=meshes[bot?Automaton:Trooper].clips;
        auto& base=clips[clip];
        auto& overlay=clips[clip+(bot?1:2)];
        Frame keys[24];kinetics::BodyPose rag;
        bool simulated=job.dead&&g.physics&&g.physics->read(job.dead->puppet,rag);
        if(job.dead&&!simulated)
            kinetics::evaluate(*base.motion,t,clips[4].motion.get(),fall*.632f,sat(fall*6.1f),keys);
        else kinetics::evaluate(*base.motion,t,overlay.motion.get(),t,weight,keys);
        // Raise the weapon, sleeves and head around the sternum as a unit.
        // The hips and both planted boots stay in locomotion space.
        float aim=-atan2f(g.player.head.p.y-(body.p.y+1.46f),max(.4f,length(v)));
        float shock=job.dead?0:sat(d.stun*3);
        float breathe=sinf(g.time*3.26f+d.seed)*.014f;
        float pitch=clamp(aim,-.57f,.58f)*(.32f+.68f*alert)+breathe+shock*.39f-d.hurt*1.38f;
        V spine={0,(bot?1.24f:1.15f-crouch*.247f),0};
        V bend=job.dead?V{}:d.reaction.angle;
        if(!job.dead)body.p.y-=d.reaction.leg*.36f;
        Frame pivot=Frame{spine}.rotateX(pitch+bend.x).rotateY(bend.y).rotateZ(shock*.17f+bend.z).at(-spine);
        for(UINT j=0;j<base.bones;j++){
            bool upper=bot?(j!=1&&j<6):((j&&j<9)||j==15);
            Frame motion=upper?compose(pivot,keys[j]):keys[j];
            if(!bot&&d.disarmed&&j>=3&&j<=8){
                V shoulder={j<6?-.18f:.18f,1.48f-crouch*.247f,-.076f};
                motion=compose(Frame{shoulder}.rotateX(.97f).at(-shoulder),motion);
            }
            Frame q=compose(body,motion);
            if(simulated){float u=sat(fall*5.8f);q=mix(q,rag.bones[j],u*u*(3-2*u));}
            job.pose.bones[j]=q;
        }
        if(!job.dead){
            auto* bones=job.pose.bones;
            if(!bot){
                // Bind pivots from soldier_tac.glb in Bake.py's shifted model space.
                constexpr V joints[2][3]={
                    {{-.179889f,1.483644f,-.096164f},{-.268401f,1.199404f,.020392f},{-.166509f,1.352982f,.130808f}},
                    {{.188455f,1.485230f,-.071955f},{.323378f,1.255127f,.093086f},{.153987f,1.348014f,.159476f}}
                };
                float attention=d.line?.86f:d.awake?.49f:.12f;
                V watch=d.awake?g.player.head.p:d.pos+body.z*3+body.x*sinf(g.time*1.38f+d.seed);
                bones[2]=rift::lookAt(bones[2],{-.00053f,1.525096f,-.04991f},watch,attention);
                if(!d.disarmed){
                    // Keep both authored wrist sockets relative to the moving weapon.
                    Frame baseGun=bones[15];
                    float kick=sat(d.recoil/.21f);kick*=kick;
                    float yaw=.029f*sinf(d.stride*4.8f+d.seed)*(1-alert);
                    float lift=.072f*kick+.012f*sinf(g.time*3.26f+d.seed)-.088f*(1-alert);
                    V hinge=baseGun.pt({0,0,.18f});
                    auto move=[&](Frame value){
                        value=rift::turnAt(value,hinge,body.y,yaw);
                        value=rift::turnAt(value,hinge,norm(baseGun.x),lift);
                        value.p+=baseGun.z*(.045f*kick);
                        return value;
                    };
                    bones[15]=move(baseGun);
                    for(int side=0;side<2;side++){
                        Frame* arm=bones+3+3*side;
                        auto& bind=joints[side];
                        arm[2]=move(arm[2]);
                        V goal=arm[2].pt(bind[2]);
                        rift::reach(arm,bind[0],bind[1],bind[2],goal,body.dir({side?.7f:-.75f,-1,-.16f}));
                    }
                }
            }else if(d.awake){
                bones[1]=rift::lookAt(bones[1],{0,1.57f,0},g.player.head.p,.59f,.52f,.31f);
                for(int side=0;side<2;side++){
                    Frame* arm=bones+2+2*side;
                    V p=arm[0].pt({side?.317f:-.317f,1.567f,0});
                    float angle=-.119f*sat(d.recoil/.21f);
                    for(int k=0;k<2;k++)arm[k]=rift::turnAt(arm[k],p,body.x,angle);
                }
            }
            // Keep swing-phase lift, correcting the elevation of the support
            // surface under each foot individually instead of snapping both.
            for(int side=0;side<2;side++){
                float sign=side?1.f:-1.f;
                Frame* chain=job.pose.bones+(bot?6:9)+3*side;
                V hip=bot?V{sign*.15f,1.035f,0}:V{sign*.084f,.935f,0};
                V knee=bot?V{sign*.219f,.598f,.037f}:V{sign*.137f,.498f,side?.056f:.007f};
                V ankle=bot?V{sign*.28f,.20f,-.018f}:V{sign*.16f,.125f,side?-.029f:-.111f};
                V foot=chain[2].pt(ankle);foot.y=body.p.y;
                float surface=g.plan.ground(foot);
                if(fabsf(surface-body.p.y)>.39f)continue;
                float lift=max(0.f,chain[2].pt(ankle).y-ankle.y-body.p.y);
                rift::plant(chain[0],chain[1],chain[2],hip,knee,ankle,body.z,surface,ankle.y+lift);
            }
        }
    }
    Palette& actor(Model model,const Request& q,float hit,float charge,float fall){
        actors.push_back({model,{}});
        Palette& pal=actors.back().pose;pal.role=float(model);pal.hurt=hit;pal.charge=charge;
        pal.fade=sat((fall-1.96f)*2.8f);
        for(UINT i=0;i<meshes[model].clips[0].bones;i++)pal.joint[i]=Joint::from(q.pose.bones[i]);
        return pal;
    }
    void character(Mesh&m,const Game&g,const Request& q){
        const Drone& d=*q.npc;const Fallen* dead=q.dead;
        float fall=dead?dead->age:0;
        V v=dead?dead->direction:g.player.head.p-d.pos;v.y=0;
        float alert=(dead||!d.line)?0.f:sat((1.12f-d.next)*3.5f),hit=dead?0.f:d.hurt*10;
        M orange(0xff6022,Lamp,4),red(0xf62808,Lamp,6),ice(0xb6d3dd,Alloy),brass(0xa69a72,Alloy);
        M graphite(0x33434a,Alloy),rubber(0x161a1c,Rubber),lens(0x401f1a,Glass);
        if(d.kind==Merc){
            auto &pal=actor(Trooper,q,hit,alert,fall);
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
            auto &pal=actor(Automaton,q,hit,charge,fall);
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
    vector<Request> batch;
    void schedule(const Game&g,rift::Jobs::Group& work){
        actors.clear();weapons.clear();batch.clear();batch.reserve(g.drones.size()+g.defeated.size());
        for(auto&d:g.drones)if(d.kind==Merc||d.kind==Android)batch.push_back({&d,nullptr});
        for(auto&d:g.defeated)batch.push_back({&d.actor,&d});
        // Split dense crowds into contiguous batches. Each worker owns its own poses.
        for(size_t base=0;base<batch.size();base+=6)rift::jobs().fork(work,[&,base]{
            for(size_t i=base;i<min(base+6,batch.size());i++)animate(g,batch[i]);
        });
    }
    void residents(const Game& g){
        namespace live=rift::sdk::ambient;
        for(auto& r:g.life.people){
            if(length(g.player.head.p-r.home)>(g.tuning.low?16.f:25.f))continue;
            auto& w=r.mind;
            float u=g.trade(r.stall),idle=g.time*.245f+r.seed;
            float reach=r.clerk?live::window(u,.13f,.37f,.49f,.66f):live::window(u,.34f,.47f,.57f,.8f);
            float run=live::window(w.travel,0,.24f,.68f,1);
            bool back=w.state==live::Activity::Return;
            float crouch=live::smooth((w.travel-.64f)/.36f);
            V f=r.clerk?Z:-Z;
            V turn=norm(route::flat(w.danger-r.home));
            if(length(turn)<.5f)turn=X*(-copysignf(1.f,r.home.x));
            float yaw=atan2f(f.x,f.z);
            auto face=[&](V target,float amount){
                float delta=atan2f(target.x,target.z)-yaw;
                yaw+=atan2f(sinf(delta),cosf(delta))*amount;
            };
            face(turn,w.fear*.81f);
            face(back?f:-f,run);
            Frame base=Frame{r.here()}.rotateY(yaw);
            Model model=Model(int(Grower)+r.skin);
            auto& clips=meshes[model].clips;
            actors.push_back({model,{}});
            auto& pal=actors.back().pose;pal.role=float(model);
            for(UINT k=0;k<24;k++){
                auto sample=[&](int clip){return clips[clip].sample(k,idle,true);};
                auto work=mix(sample(0),sample(1),reach);
                auto brace=mix(sample(2),sample(3),crouch);
                auto q=mix(work,brace,max(w.fear,crouch));
                if(run>0)q=mix(q,clips[back?5:4].sample(k,r.steps/(back?1.22f:2.13f)+r.seed,true),run);
                pal.joint[k]=Joint::from(compose(base,q));
            }
        }
    }
    void assemble(Mesh&m,const Game&g){
        residents(g);
        for(auto& q:batch)character(m,g,q);
        for(auto &d:g.drones){
            if(d.kind==Rig){
                Frame f=facing(d.pos,g.player.head.p-d.pos);
                pose(Walker,f.rotateZ(.072f*sinf(d.age*1.89f)),0,0,false,0,d.hurt*10,d.next<.68f?1.f:0.f);
            }
        }
        if(g.physics){
            vector<kinetics::Debris> fragments;g.physics->pieces(fragments);
            for(auto& b:fragments){
                m.f=b.pose;
                if(!b.type){m.tube({-.016f,0,0},{.016f,0,0},.0065f,M(0xcb9947,Alloy),8);}
                else m.box({},b.size,M(b.type==1?0x505561:0xc17830,Alloy));
            }
            m.f={};
        }
        int j=0;
        for(auto &drop:g.drops){
            V p=drop.pos+Y*(.059f*sinf(g.time*2.45f+j++));
            Frame a=facing(p,g.player.head.p-p).rotateY(-1.48f+.25f*sinf(g.time*1.67f));
            if(drop.rigid)a=drop.frame;
            pose(drop.weapon==Machine?Automatic:Energy,a.at({0,0,.188f}));
        }
    }
    void heldPoses(const Game& g,const Pilot& display){
        weapons.clear();
        if(display.tracked){
            Frame a=hand(g,display);
            float r=g.equipped==Prism?sat(g.sinceShot*4.6f):cycle(g);
            pose(Model(Sidearm+g.equipped),a,0,r,true);
            pose(Glove,a.at({.0015f,.004f,g.equipped==Warden?.014f:.01f}),0,cycle(g),true);
        }
    }
};
}
