// SPDX-License-Identifier: MIT
#pragma once
#include "rigs.hpp"
#include "places.hpp"

// Dimensions and pivots are baked once in metres. Each indexed mesh and
// its PBR maps are immutable and shared by all instances and both eyes.
namespace streets {
enum Kind {Tea, Ramen, Corner, Temple, Warung, Grocery, Row, NeonTower, Flats, Needle, Office, Block,
           Cycle, Taxi, Drinks, Power, Cooler, Dish, Case, Pod, Console, Hatch, Count};
struct Part {
    ComPtr<ID3D11Buffer> vertices,indices;
    ComPtr<ID3D11ShaderResourceView> material[2];
    UINT count;
    V size;
};
struct Object {rigs::Joint transform;float kind,variant,scale,farField;};
struct City {
    Part parts[Count];
    ComPtr<ID3D11VertexShader> vs;
    ComPtr<ID3D11PixelShader> ps;
    ComPtr<ID3D11InputLayout> layout;
    ComPtr<ID3D11Buffer> cb;
    vector<Object> objects;
    void setup(ID3D11Device*d,ID3D11DeviceContext*c,ID3DBlob*v,ID3DBlob*p){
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
        if(get()!=0x31595443||get()!=Count)bad();
        BitmapLibrary gdiplus;
        UINT triangles=0;
        for(int i=0;i<Count;i++){
            Part&part=parts[i];
            UINT nv=get(),ni=get();read(&part.size,sizeof(V));
            if(!nv||nv>65535||!ni||ni>900000||ni%3)bad();
            auto buffer=[&](UINT bytes,UINT flags,ID3D11Buffer**out){
                vector<uint8_t> temp(bytes);read(temp.data(),bytes);
                D3D11_SUBRESOURCE_DATA data{temp.data(),0,0};
                D3D11_BUFFER_DESC desc{};desc.ByteWidth=bytes;desc.BindFlags=flags;desc.Usage=D3D11_USAGE_IMMUTABLE;
                HR(d->CreateBuffer(&desc,&data,out));
            };
            buffer(nv*48,D3D11_BIND_VERTEX_BUFFER,&part.vertices);
            buffer(ni*2,D3D11_BIND_INDEX_BUFFER,&part.indices);
            part.count=ni;triangles+=ni/3;
            for(int k=0;k<2;k++)rigs::loadMap(d,c,path/(std::to_string(i)+(k?"s.png":"c.jpg")),part.material[k]);
        }
        trace<<"Environment "<<Count<<" meshes, "<<triangles<<" indexed triangles"<<std::endl;
    }
    void add(Kind kind,V base,float yaw=0,float scale=1,float variant=0,bool far=false){
        Frame f=rigs::scaled(Frame{base}.rotateY(yaw),scale);
        objects.push_back({rigs::Joint::from(f),float(kind),variant,scale,float(far)});
    }
    void prepare(const Game &game){
        objects.clear();
        int zone=game.mission()%5,stop=game.slot();
        bool night=game.act()==1;
        for(const auto&b:game.plan.walls){
            if(b.type==route::Freight){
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
                    if(shop!=Corner){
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
                add(Drinks,{s*4.98f,.013f,(s<0?-4.61f:-9.48f)},a+s*.19f,.84f);
                add(Cycle,{s*4.74f,.018f,s>0?-5.85f:-10.56f},s<0?-.207f:2.92f,1.06f);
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
            for(int j=0;j<5;j++){
                Frame f=places::traffic(game,j);
                objects.push_back({rigs::Joint::from(f),float(Taxi),float(j),1,1});
            }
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
                    add(Power,{s*4.33f,0,-3.22f},a-.38f*s,1.12f);
                }else{
                    add(Console,{s*4.55f,.015f,-10.49f},a*.48f,.91f);
                    add(Case,{s*4.47f,.017f,-4.13f},a+.16f,.69f);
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
                    add(Case,{s*4.75f,.09f,-5.61f},a-.15f*s,.88f);
                    add(zone==0?Pod:Console,{s*4.66f,.13f,-11.18f},a*.712f);
                }
            }
        }
    }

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
    void draw(ID3D11DeviceContext*c,const View&view,bool depth=false){
        c->VSSetShader(vs.Get(),nullptr,0);c->PSSetShader(depth?nullptr:ps.Get(),nullptr,0);
        c->VSSetConstantBuffers(2,1,cb.GetAddressOf());c->PSSetConstantBuffers(2,1,cb.GetAddressOf());
        c->IASetInputLayout(layout.Get());
        for(auto &o:objects){
            auto &part=parts[int(o.kind)];
            if(depth?o.farField!=0:!visible(o,part,view))continue;
            UINT stride=48,off=0;
            c->UpdateSubresource(cb.Get(),0,nullptr,&o,0,0);
            c->IASetVertexBuffers(0,1,part.vertices.GetAddressOf(),&stride,&off);
            c->IASetIndexBuffer(part.indices.Get(),DXGI_FORMAT_R16_UINT,0);
            if(!depth){
                ID3D11ShaderResourceView* maps[]={part.material[0].Get(),part.material[1].Get()};
                c->PSSetShaderResources(9,2,maps);
            }
            c->DrawIndexed(part.count,0,0);
        }
    }
};
}
