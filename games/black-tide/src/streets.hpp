// SPDX-License-Identifier: MIT
#pragma once
#include "rigs.hpp"
#include "places.hpp"
#include "scenery.hpp"

// Dimensions and pivots are baked once in metres. Each indexed mesh and
// its PBR maps are immutable and shared by all instances and both eyes.
namespace streets {
enum Kind {Tea, Ramen, Corner, Temple, Warung, Grocery, Row, NeonTower, Flats, Needle, Office, Block,
           Cycle, Taxi, Drinks, Power, Cooler, Dish, Case, Pod, Console, Hatch,
           Bazaar, Produce, Portico, Shutters, Melons, Teishoku, Refuse, Cabinet, Switchgear, Bypass,
           Stopcock, Compressor, Powerplant, Extinguisher, Blocks, Downpipe, Scree, Stacker, Dispatch, Boiler, Count};
struct Part {
    ComPtr<gpu::Buffer> vertices,indices;
    ComPtr<gpu::ShaderResourceView> material[2];
    ComPtr<gpu::Buffer> cards;
    ComPtr<gpu::ShaderResourceView> sky;
    UINT counts[3]{};
    V size;
};
struct Object {rigs::Joint transform;float kind,variant,scale,farField;};
struct City {
    Part parts[Count];
    ComPtr<gpu::VertexShader> vs;
    ComPtr<gpu::PixelShader> ps;
    ComPtr<gpu::InputLayout> layout;
    ComPtr<gpu::Buffer> cb;
    vector<Object> objects;
    struct Detail {int level=-1,card=-1;};
    vector<Detail> detail;
    int section=-1;
    ComPtr<gpu::Buffer> quad;
    void setup(gpu::Device*d,gpu::DeviceContext*c,ID3DBlob*v,ID3DBlob*p){
        HR(d->CreateVertexShader(v->GetBufferPointer(),v->GetBufferSize(),nullptr,&vs));
        HR(d->CreatePixelShader(p->GetBufferPointer(),p->GetBufferSize(),nullptr,&ps));
        D3D11_INPUT_ELEMENT_DESC fmt[]={
            {"POSITION",0,DXGI_FORMAT_R32G32B32_FLOAT,0,0,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"NORMAL",0,DXGI_FORMAT_R32G32B32_FLOAT,0,12,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"TANGENT",0,DXGI_FORMAT_R32G32B32A32_FLOAT,0,24,D3D11_INPUT_PER_VERTEX_DATA,0},
            {"TEXCOORD",0,DXGI_FORMAT_R32G32_FLOAT,0,40,D3D11_INPUT_PER_VERTEX_DATA,0}};
        HR(d->CreateInputLayout(fmt,4,v->GetBufferPointer(),v->GetBufferSize(),&layout));
        D3D11_BUFFER_DESC b{};b.ByteWidth=sizeof(Object);b.BindFlags=D3D11_BIND_CONSTANT_BUFFER;
        HR(d->CreateBuffer(&b,nullptr,&cb));
        fs::path path=root/"assets"/"city";
        std::ifstream in(path/"streets.bin",std::ios::binary);
        auto bad=[](){throw std::runtime_error("Missing or invalid assets/city/streets.bin");};
        auto read=[&](void*p,size_t bytes){if(!in.read(static_cast<char*>(p),bytes))bad();};
        auto get=[&](){UINT n;read(&n,4);return n;};
        if(get()!=0x31595443||get()!=Bazaar)bad();
        BitmapLibrary gdiplus;
        UINT triangles=0;
        for(int i=0;i<Bazaar;i++){
            Part&part=parts[i];
            UINT nv=get(),ni=get();read(&part.size,sizeof(V));
            if(!nv||nv>65535||!ni||ni>900000||ni%3)bad();
            auto buffer=[&](UINT bytes,UINT flags,gpu::Buffer**out){
                vector<uint8_t> temp(bytes);read(temp.data(),bytes);
                D3D11_SUBRESOURCE_DATA data{temp.data(),0,0};
                D3D11_BUFFER_DESC desc{};desc.ByteWidth=bytes;desc.BindFlags=flags;desc.Usage=D3D11_USAGE_IMMUTABLE;
                HR(d->CreateBuffer(&desc,&data,out));
            };
            buffer(nv*48,D3D11_BIND_VERTEX_BUFFER,&part.vertices);
            buffer(ni*2,D3D11_BIND_INDEX_BUFFER,&part.indices);
            part.counts[0]=ni;triangles+=ni/3;
            for(int k=0;k<2;k++)rigs::loadMap(d,c,path/(std::to_string(i)+(k?"s.png":"c.jpg")),part.material[k]);
        }
        auto upload=[&](const void*src,UINT bytes,UINT bind,ComPtr<gpu::Buffer>&dst){
            D3D11_SUBRESOURCE_DATA data{src,0,0};
            D3D11_BUFFER_DESC desc{};desc.ByteWidth=bytes;desc.BindFlags=bind;desc.Usage=D3D11_USAGE_IMMUTABLE;
            HR(d->CreateBuffer(&desc,&data,&dst));
        };
        const uint16_t faces[]={0,2,1,1,2,3};
        upload(faces,sizeof(faces),D3D11_BIND_INDEX_BUFFER,quad);
        for(int i=NeonTower;i<=Office;i++){
            Part&part=parts[i];V s=part.size;
            auto cards=rift::scenery::cards(s.x,s.y,s.z);
            upload(cards.data(),sizeof(cards),D3D11_BIND_VERTEX_BUFFER,part.cards);
            rigs::loadMap(d,c,path/(std::to_string(i)+"-sky.png"),part.sky);
        }
        path=root/"assets"/"scans";
        static constexpr const char* names[]={
            "Bazaar","Produce","Portico","Shutters","Melons","Teishoku","Refuse","Cabinet","Switchgear",
            "Bypass","Stopcock","Compressor","Powerplant","Extinguisher","Blocks","Downpipe","Scree",
            "Stacker","Dispatch","Boiler"};
        static_assert(std::size(names)==Count-Bazaar);
        UINT budget[3]{};
        for(int i=Bazaar;i<Count;i++){
            string name=names[i-Bazaar];
            auto mesh=rift::scenery::Geometry::load(path/(name+".bin"));
            Part&part=parts[i];
            part.size={mesh.size[0],mesh.size[1],mesh.size[2]};
            upload(mesh.vertices.data(),UINT(mesh.vertices.size()*48),D3D11_BIND_VERTEX_BUFFER,part.vertices);
            upload(mesh.indices.data(),UINT(mesh.indices.size()*2),D3D11_BIND_INDEX_BUFFER,part.indices);
            for(int j=0;j<3;j++){
                part.counts[j]=mesh.count[j];budget[j]+=mesh.count[j]/3;
            }
            for(int j=0;j<2;j++)rigs::loadMap(d,c,path/(name+(j?"s.png":"c.jpg")),part.material[j]);
        }
        trace<<"Environment "<<Bazaar<<" meshes, "<<triangles<<" triangles + "<<Count-Bazaar
             <<" scans at "<<budget[0]<<"/"<<budget[1]<<"/"<<budget[2]<<" triangles + 4 skyline atlases"<<std::endl;
    }
    void add(Kind kind,V base,float yaw=0,float scale=1,float variant=0,bool far=false){
        Frame f=rigs::scaled(Frame{base}.rotateY(yaw),scale);
        objects.push_back({rigs::Joint::from(f),float(kind),variant,scale,float(far)});
    }
    void selectDetail(const Game&game,bool low){
        if(section!=game.index){detail.clear();section=game.index;}
        detail.resize(objects.size());
        for(size_t i=0;i<objects.size();i++){
            auto&o=objects[i];auto&d=detail[i];int k=int(o.kind);
            if(k<Bazaar&&(k<NeonTower||k>Office)){d={0,-1};continue;}
            Frame frame=o.transform.frame();V size=parts[k].size;
            V eye=game.player.head.p-frame.p;
            if(k>=Bazaar){
                d.level=rift::scenery::level(length(eye-frame.y*(size.y*.5f)),
                    max(size.x,max(size.y,size.z))*o.scale,d.level,low);
            }else{
                eye.y=0;d.level=0;
                bool useCard=rift::scenery::silhouette(length(eye),max(size.x,size.z)*o.scale,d.card>=0,low);
                d.card=useCard?rift::scenery::azimuth(dot(eye,frame.x),dot(eye,frame.z)):-1;
            }
        }
    }
    void prepare(const Game &game,bool low=false){
        objects.clear();
        if(game.orbital()||game.smelter())return;
        int zone=game.mission()%5,stop=game.slot();
        bool night=game.act()==1;
        for(const auto&b:game.plan.walls){
            if(b.type==route::Freight){
                auto fit=[&](Kind shape,V base,float height,float angle=0){
                    V size=parts[shape].size;
                    Frame f=Frame{base}.rotateY(angle);
                    f.x=f.x*((b.w-.036f)/size.x);f.y=f.y*(height/size.y);f.z=f.z*((b.d-.021f)/size.z);
                    objects.push_back({rigs::Joint::from(f),float(shape),0,height/size.y,0});
                };
                if(game.act()==0&&b.p.z> -14.f&&b.h<1.5f){
                    fit(Blocks,b.p+Y*.107f,b.h-.109f);continue;
                }
                if(game.act()!=2){
                    bool tall=b.h>1.5f;
                    if(night&&tall&&b.p.z< -14.f){
                        fit(Dispatch,b.p+Y*.123f,b.h-.163f);continue;
                    }
                    float step=(b.h-.153f)/(tall?2.f:1.f);
                    for(int i=0;i<(tall?2:1);i++)
                        fit(Stacker,b.p+Y*(.126f+i*step),step+.014f,i?pi:0);
                    continue;
                }
                float scale=min(b.w/1.76f,b.d/1.06f);
                for(int i=0;i<(b.h>1.5f?2:1);i++)add(Case,b.p+Y*(.073f+1.037f*i),0,scale*.974f);
            }
        }
        for(float s:{-1.f,1.f}){
            float a=-s*pi*.5f;
            if(night){
                add(Row,{s*13.01f,3.96f,-31.7f},a,1.43f,0,true);
                add(Flats,{s*14.f,2.84f,-49.f},a,1.39f,1,true);
                add(NeonTower,{s*16.23f,-5,-59.f},a,.91f,1,true);
                if(!game.plan.sky)for(int j=0;j<3;j++)add(Cooler,{s*9.14f,4.41f,-23.92f-j*5.74f},a);
            }else if(game.act()==0){
                add(Dish,{s*11.64f,3.71f,-41.51f},a,1.16f,0,true);
                add(Office,{s*26.55f,-14.21f,-59.27f},a-.35f*s,1.06f,0,true);
            }else{
                if(!game.plan.sky)for(int j=0;j<3;j++)add(Pod,{s*9.12f,4.46f,-26.2f-j*3.14f},a);
            }
        }
        if(night){
            for(int side:{-1,1}){
                float s=float(side),a=-s*pi*.5f;
                for(int i=0;i<4;i++){
                    float z=2.66f-i*4.83f;
                    Kind shop=Kind(places::storefront(zone,stop,i,side));
                    if(game.tradingPost(i,side)){
                        add(Tea,{s*(5.65f+.5f*parts[Tea].size.z),-.033f,z},a,1,float(i+zone));
                    }else if(shop==Corner){
                        add(Bazaar,{s*5.88f,-.025f,z},a);
                    }else if(shop==Temple){
                        add(Portico,{s*5.73f,-.03f,z},a);
                    }else{
                        float front=places::threshold(shop);
                        add(shop,{s*(front+.5f*parts[shop].size.z),-.033f,z},a,1,float(i+zone));
                    }
                    add(i%2?Power:Cooler,{s*5.97f,i%2?4.46f:4.92f,z+s*.61f},a,i%2?.66f:1.21f);
                    if(i==1||i==3)add(Cooler,{s*5.98f,5.86f,z-1.2f*s},a,1.04f);
                }
                add(Row,{s*10.27f,4.23f,-8.98f},a,1,0,true);
                add(Flats,{s*12.24f,3.95f,.86f},a,1.21f,2,true);
                add(NeonTower,{s*13.62f,-8,-13.7f},a,.92f,s,true);
                add(Corner,{s*7.24f,-.041f,-16.63f},s*-.065f,1.f);
                add(Flats,{s*16.62f,0,-21.04f},0,1.22f,1,true);
            }
            if(!game.slot())add(Corner,{0,-.09f,8.24f},pi,1.5f);
            add(Drinks,{-2.88f,0,4.19f},pi-.44f);
            add(Console,{2.75f,0,4.19f},pi+.34f);
            add(Office,{1.2f,-12,-94},.28f,1.22f,2,true);
            add(Block,{2,-12,-102},-.18f,1.23f,0,true);
            add(NeonTower,{-6.96f,-11,-92},.236f,.86f,2,true);
            add(Flats,{7.94f,-9,-92},-.25f,.84f,1,true);
            add(NeonTower,{15.8f,-9,-33},-.402f,.78f,1,true);
            add(Flats,{-15.f,-11,-33},.17f,1.23f,3,true);
            add(Needle,{20.13f,-12,-56},.67f,1.38f,1,true);

        }else if(game.act()==0){
            add(Needle,{1.85f,-31,-94},-.55f,.83f,0,true);
            add(Office,{-14,-21,-55},.4f,.984f,1,true);
            add(Flats,{22,-23,-50},-.47f,1,1,true);
            add(NeonTower,{-22,-21,-39},.2f,.82f,1,true);
            add(Block,{-18,-30,41},pi+.4f,1,1,true);
            for(float s:{-1.f,1.f}){
                add(Office,{s*38,-31,-23},-.32f*s,1.34f,1,true);
                add(Needle,{s*32,-27,12},.41f,.9f,0,true);
                add(NeonTower,{s*43,-18,31},0,1.21f,2,true);
                float a=-s*pi*.5f;
                if(zone==0){
                    add(Cooler,{s*6.42f,3.78f,-6.1f},a,1.19f);
                    add(Cabinet,{s*4.44f,.181f,-3.22f},a-.15f*s,1.12f);
                }else{
                    add(Console,{s*4.55f,.015f,-10.49f},a*.48f,.91f);
                    add(Switchgear,{s*4.38f,.017f,-4.13f},a+.16f,.79f);
                }
                if(zone==2||zone==0)add(Dish,{s*7.22f,.71f,-16.49f},s*-.81f,zone==2?1.55f:.87f,0,true);
                add(Dish,{s*13.2f,6.72f,-26.9f},-s*.56f,1.09f,0,true);
            }
        }else{
            if(!game.slot())add(Hatch,{0,.02f,5.46f},pi,.945f);
            for(float s:{-1.f,1.f}){
                float a=-s*pi*.5f;
                add(Console,{s*4.56f,.11f,2.33f},a*1.57f);
                if(zone==1){
                    for(int i=0;i<5;i++)add(Pod,{s*5.02f,.126f,1.76f-3.04f*i},a,1.25f);
                }else{
                    add(Powerplant,{s*4.79f,.27f,-4.33f},a,.921f);
                    if(zone>=3)add(Console,{s*4.66f,.13f,-11.18f},a*.712f);
                }
            }
        }
        for(int j=0;j<game.trafficCount();j++){
            Frame f=game.aircar(j,game.time);
            objects.push_back({rigs::Joint::from(f),float(Taxi),float(j%5),1,1});
        }
        dress(game);
        selectDetail(game,low);
    }
    void dress(const Game&game);

    // A conservative oriented-box test works for asymmetric XR frusta and
    // reflected camera bases. Never cull the shadow view against either eye.
    template<class View>
    bool visible(const Object&o,const Part&p,const View&view){
        Frame a=o.transform.frame();V b=p.size*.5f;
        V d=a.p+a.y*b.y-view.eye;
        auto outside=[&](V n){
            return dot(n,d)+fabsf(dot(n,a.x))*b.x+fabsf(dot(n,a.y))*b.y+
                   fabsf(dot(n,a.z))*b.z<-.03f;
        };
        return !outside(-view.back)&&!outside(view.right+view.back*view.l)&&
            !outside(-view.right-view.back*view.r)&&!outside(view.up+view.back*view.b)&&
            !outside(-view.up-view.back*view.t);
    }
    template<class View>
    void draw(gpu::DeviceContext*c,const View&view,bool depth=false,const View* other=nullptr){
        c->VSSetShader(vs.Get(),nullptr,0);c->PSSetShader(depth?nullptr:ps.Get(),nullptr,0);
        c->VSSetConstantBuffers(2,1,cb.GetAddressOf());c->PSSetConstantBuffers(2,1,cb.GetAddressOf());
        c->IASetInputLayout(layout.Get());
        for(size_t i=0;i<objects.size();i++){
            auto o=objects[i];
            auto &part=parts[int(o.kind)];
            auto [lod,card]=detail[i];
            if(view.pass==3){lod=part.counts[2]?2:0;card=-1;}
            if(depth?o.farField!=0:(!visible(o,part,view)&&(!other||!visible(o,part,*other))))continue;
            if(card>=0)o.farField=2;
            UINT stride=48,off=0;
            c->UpdateSubresource(cb.Get(),0,nullptr,&o,0,0);
            auto&vb=card>=0?part.cards:part.vertices;
            c->IASetVertexBuffers(0,1,vb.GetAddressOf(),&stride,&off);
            c->IASetIndexBuffer(card>=0?quad.Get():part.indices.Get(),DXGI_FORMAT_R16_UINT,0);
            if(!depth){
                gpu::ShaderResourceView* maps[]={card>=0?part.sky.Get():part.material[0].Get(),part.material[1].Get()};
                c->PSSetShaderResources(9,2,maps);
            }
            if(card>=0)c->DrawIndexedInstanced(6,other?2:1,0,4*card,0);
            else{
                UINT first=(lod>0?part.counts[0]:0)+(lod>1?part.counts[1]:0);
                c->DrawIndexedInstanced(part.counts[lod],other?2:1,first,0,0);
            }
        }
    }
};
// Keep the walking corridor and the original cover volumes. Foreground
// objects sit beyond the side edges, inside service recesses or on counters.
inline void City::dress(const Game&g){
    int zone=g.mission()%5;
    for(int side:{-1,1}){
        float s=float(side),yaw=-s*pi*.5f;
        if(g.act()==1){
            for(int i=0;i<4;i++){
                float z=2.66f-i*4.83f;
                auto k=places::storefront(zone,g.slot(),i,side);
                int variant=(zone+i+g.slot()+(side>0))%4;
                if(g.tradingPost(i,side)){
                    add(Teishoku,{s*5.21f,1.075f,z-.084f},yaw,.76f);
                    continue;
                }
                if(k==Grocery){
                    add(Produce,{s*4.85f,.005f,z},yaw,.93f);
                }else if(k==Warung){
                    add(Melons,{s*4.61f,.014f,z},yaw,.838f);
                }else if(k==Ramen){
                    add(Teishoku,{s*4.65f,1.045f,z+.48f*s},yaw+.064f,1.3f);
                    add(Teishoku,{s*4.69f,1.045f,z-.59f*s},yaw-.173f,1.1f);
                }else if(k==Tea){
                    if(variant%2)add(Cycle,{s*4.59f,.018f,z},s<0?-.135f:3.01f,.88f);
                    else add(Drinks,{s*4.68f,.016f,z+1.42f*s},yaw+s*.08f,.91f);
                }else if(k==Temple){
                    add(Refuse,{s*4.76f,-.014f,z-1.62f*s},yaw+.2f,.94f);
                }
                if(variant!=2)add(Downpipe,{s*5.22f,.007f,z+2.23f*s},yaw,1.51f);
                if(variant==1||variant==2)
                    add(variant==1?Switchgear:Cabinet,{s*4.55f,.012f,z+2.12f*s},yaw,.76f);
            }
        }else if(g.act()==0){
            if(!zone){
                float z=side<0?-9.9f:-12.15f;
                add(Bypass,{s*5.91f,1.91f,z+1.884f},0,1.25f);
                add(Switchgear,{s*4.49f,.181f,-.83f},yaw,.96f);
                add(Compressor,{s*4.87f,.243f,side<0?-5.98f:-7.76f},yaw,1.17f);
                add(Scree,{s*4.91f,-.052f,side<0?-11.94f:-5.12f},yaw,.82f);
            }else{
                add(Bypass,{s*5.17f,1.026f,-5.96f},yaw,1.21f);
                add(Compressor,{s*5.35f,1.027f,-.18f},yaw,.91f);
                add(Cabinet,{s*5.19f,1.034f,-8.84f},yaw,1.16f);
            }
        }else{
            if(zone!=1){
                add(Compressor,{s*4.72f,.09f,-7.38f},yaw,.92f);
                add(Switchgear,{s*4.62f,.07f,-1.29f},yaw,1.09f);
                add(Bypass,{s*4.39f,.13f,-8.92f},yaw,.77f);
            }
            if(zone==0||zone==2)
                add(Boiler,{s*5.21f,-.029f,-10.33f},yaw-.16f*s,.87f);
            add(Extinguisher,{s*4.46f,.157f,-2.61f},yaw+.27f,1.14f);
        }
    }
    for(const auto&b:g.plan.walls){
        if(b.type==route::Counter){
            if(g.mission()==5){
                add(Teishoku,b.p+V{-.258f,1.053f,.034f},.18f);
                add(Teishoku,b.p+V{.321f,1.053f,-.067f},-.41f,.88f);
            }else if(g.act()!=1)add(Stopcock,b.p+V{-.33f,1.05f,.061f},.15f,.81f);
        }
        if(b.type!=route::Edge||b.p.z>-14)continue;
        float s=b.p.x>0?1.f:-1.f,a=-s*pi*.5f;
        Frame wall=Frame{b.p}.rotateY(a);
        if(g.act()==1){
            // The shutter backing sits behind the front plane. The awning
            // projects over the pavement above eye level.
            add(Shutters,wall.pt({0,0,-.074f}),a);
        }else{
            int count=max(3,int(b.d/3.98f));
            for(int i=0;i<count;i++){
                float u=(i+.5f)*b.d/count-b.d*.5f;
                int seed=(g.index+i+int(s>0))%4;
                if(g.act()==2&&seed%2==0){
                    add(Powerplant,wall.pt({u,.963f,.147f}),a,.91f);
                }else if(seed==1){
                    add(Switchgear,wall.pt({u-.39f,.79f,.459f}),a,1.07f);
                    add(Extinguisher,wall.pt({u+.608f,.655f,.521f}),a);
                }else if(seed==3){
                    add(Cabinet,wall.pt({u+.4f,.88f,.401f}),a,.94f);
                }else add(Bypass,wall.pt({u,.72f,.423f}),a,1.13f);
            }
        }
    }
}
}
