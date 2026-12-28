// SPDX-License-Identifier: MIT
#pragma once
#include "streets.hpp"

// Cache low frequency illumination in a 40 cm world grid. Rasterize lamp area
// and blocker coverage at stop changes only, then spread RGB energy between
// adjacent cells. This is a diffuse approximation, separate from direct lights.
struct LightField {
    static constexpr int W=52,H=32,D=224,N=W*H*D;
    static constexpr float cell=.4f;
    static constexpr V corner={-10.4f,-.8f,-78.4f};
    ComPtr<ID3D11Texture3D> data;
    ComPtr<ID3D11ShaderResourceView> view;
    struct Sample {V rgb;float density;};
    void setup(ID3D11Device*d){
        D3D11_TEXTURE3D_DESC info{};
        info.Width=W;info.Height=H;info.Depth=D;info.MipLevels=1;
        info.Format=DXGI_FORMAT_R32G32B32A32_FLOAT;info.BindFlags=D3D11_BIND_SHADER_RESOURCE;
        HR(d->CreateTexture3D(&info,nullptr,&data));
        HR(d->CreateShaderResourceView(data.Get(),nullptr,&view));
    }
    static vector<Sample> bake(const Mesh&world,const streets::City&city){
        vector<Sample> src(N);
        vector<V> a(N),b(N);
        auto write=[&](V p,V energy,float density){
            V q=(p-corner)/cell;
            if(q.x<1||q.y<1||q.z<1||q.x>=W-1||q.y>=H-1||q.z>=D-1)return;
            Sample&t=src[int(q.x)+W*(int(q.y)+H*int(q.z))];
            t.rgb+=energy;t.density+=density;
        };
        for(size_t i=0;i+2<world.v.size();i+=3){
            auto &v=world.v[i];V p=v.p,x=world.v[i+1].p-p,y=world.v[i+2].p-p;
            float area=length(cross(x,y))*.5f;
            bool luminous=v.mat==float(Lamp);
            if(!luminous&&area<.019f)continue;
            int steps=clamp(int(max(length(x),length(y))*3.4f)+1,1,45);
            float weight=area/(cell*cell*.5f*steps*(steps+1));
            V flux=luminous?V{v.c.x*v.c.x,v.c.y*v.c.y,v.c.z*v.c.z}*(v.power*weight):V{};
            // Offset thin neon tubes off the opaque sign backplate.
            if(luminous)p+=v.n*.18f;
            for(int u=0;u<steps;u++)for(int j=0;j<steps-u;j++)
                write(p+(x*(u+.333f)+y*(j+.333f))/float(steps),flux,luminous?0.f:weight);
        }
        // Coarse solid cores leave the recesses of the imported storefronts
        // open. Lanterns, interiors and refrigerated displays have area proxies.
        for(auto&o:city.objects){
            if(o.farField)continue;
            int k=int(o.kind);Frame f=o.transform.frame();
            V dim=city.parts[k].size;
            for(float x=-dim.x*.41f;x<dim.x*.45f;x+=.3f)
                for(float y=.1f;y<dim.y*.93f;y+=.3f)
                    for(float z=-dim.z*.4f;z<dim.z*(k<6?.03f:.35f);z+=.3f)
                        write(f.pt({x,y,z}),{},.72f);
            if(k<6||k==streets::Drinks||k==streets::Pod){
                V tone=k==streets::Pod||k==streets::Drinks?V{.15f,.67f,1}:V{1,.32f,.068f};
                for(int i=-3;i<=3;i++)write(f.pt({dim.x*i*.123f,dim.y*.634f,dim.z*.489f}),tone*.872f,0);
            }
        }
        for(auto&t:src){
            t.rgb=t.rgb/(1+.137f*length(t.rgb));
            t.density=sat(t.density*.65f);
        }
        for(int step=0;step<16;step++){
            for(int z=1;z<D-1;z++)for(int y=1;y<H-1;y++)for(int x=1;x<W-1;x++){
                int i=x+W*(y+H*z);
                V sum=a[i-1]+a[i+1]+a[i-W]+a[i+W]+a[i-W*H]+a[i+W*H];
                b[i]=src[i].rgb+sum*((.956f-.734f*src[i].density)/6.f);
            }
            a.swap(b);
        }
        for(int i=0;i<N;i++)src[i].rgb=a[i];
        return src;
    }
    void upload(ID3D11DeviceContext*ctx,const vector<Sample>&src){
        ctx->UpdateSubresource(data.Get(),0,nullptr,src.data(),W*sizeof(Sample),W*H*sizeof(Sample));
    }
};
