// SPDX-License-Identifier: MIT
#pragma once
#include "streets.hpp"

// Cache low frequency illumination in a 40 cm world grid. Rasterize lamp area
// and blocker coverage at stop changes only, then spread RGB energy between
// adjacent cells. This is a diffuse approximation, separate from direct lights.
#include "irradiance.hpp"
struct LightField:rift::Irradiance {
    static Volume bake(const Mesh&world,const streets::City&city){
        vector<Sample> src(N);
        vector<V> albedo(N);
        auto write=[&](V p,V energy,float density,V color=V{.27f,.29f,.32f}){
            V q=(p-corner)/cell;
            if(q.x<1||q.y<1||q.z<1||q.x>=W-1||q.y>=H-1||q.z>=D-1)return;
            int i=int(q.x)+W*(int(q.y)+H*int(q.z));
            Sample&t=src[i];albedo[i]+=color*density;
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
                write(p+(x*(u+.333f)+y*(j+.333f))/float(steps),flux,luminous?0.f:weight,
                      {v.c.x*v.c.x,v.c.y*v.c.y,v.c.z*v.c.z});
        }
        // Coarse solid cores leave the recesses of the imported storefronts
        // open. Lanterns, interiors and refrigerated displays have area proxies.
        for(auto&o:city.objects){
            if(o.farField)continue;
            int k=int(o.kind);Frame f=o.transform.frame();
            V dim=city.parts[k].size;
            if(k==streets::Teishoku||k==streets::Downpipe||k==streets::Extinguisher)continue;
            bool open=k==streets::Bazaar||k==streets::Shutters;
            for(float x=-dim.x*.41f;x<dim.x*.45f;x+=.3f)
                for(float y=.1f;y<dim.y*.93f;y+=.3f)
                    for(float z=-dim.z*.4f;z<dim.z*(open?-.19f:k<6?.03f:.35f);z+=.3f)
                        write(f.pt({x,y,z}),{},.72f);
            if(k<6||k==streets::Bazaar||k==streets::Drinks||k==streets::Pod){
                V tone=k==streets::Pod||k==streets::Drinks?V{.15f,.67f,1}:V{1,.32f,.068f};
                for(int i=-3;i<=3;i++)write(f.pt({dim.x*i*.123f,dim.y*.634f,dim.z*.489f}),tone*.872f,0);
            }
        }
        for(int i=0;i<N;i++){
            auto& t=src[i];
            albedo[i]=albedo[i]/max(.001f,t.density);
            t.rgb=t.rgb/(1+.137f*length(t.rgb));
            t.density=sat(t.density*.65f);
        }
        auto result=integrate(std::move(src),albedo);
        auto lamps=rift::panels(world,Lamp,256);
        std::erase_if(lamps,[](const auto& lamp){
            V p=lamp.p;
            return fabsf(p.x)>10||p.y>10||p.z>10||p.z< -76;
        });
        if(lamps.size()>40)lamps.resize(40);
        result.lamps.insert(result.lamps.begin(),lamps.begin(),lamps.end());
        return result;
    }
};