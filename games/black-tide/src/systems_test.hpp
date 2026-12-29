// SPDX-License-Identifier: MIT
#pragma once
#include "game.hpp"
#include "plant.hpp"
#include "spatial.hpp"
inline void systemsTest(){
    auto must=[](bool ok,const char* name){
        if(!ok)throw std::runtime_error(name);
        trace<<"PASS "<<name<<std::endl;
    };
    Game game;game.restore({27});game.spawn();
    {
        route::Plan target{};
        target.walls.push_back({{0,0,-3},2,2,1,route::Freight});
        V start{0,1,0};
        float distance=target.ray(start,-Z);
        must(fabsf(distance-2.5f)<.001f&&target.impactNormal(start,-Z,distance).z>.99f,
             "Determine shot-facing side of a freight container");
        game.impacts.add({0,1,-2.5f},Z,.1f,X);
        game.restore({27});game.spawn();
        must(game.impacts.marks.empty(),"Checkpoint restore clears previous decals");
    }
    auto& plan=game.plan;
    auto& s=plan.sky;
    auto path=game.routes->path(s.low,s.high);
    trace<<"Detour crossing polys "<<game.routes->polygons()<<" corners "<<path.size()<<std::endl;
    must(game.routes->polygons()>15,"Recast creates walkable polygons");
    auto approach=game.routes->path(route::point(0,1),route::point(0,19));
    must(approach.size()>=2,"Detour routes around street cover");
    auto &sim=*game.physics;
    const int persistent=int(game.items.size());
    must(persistent>0&&sim.count()==persistent,"Level props account for the initial simulation bodies");
    int id=sim.fall(Frame{V{0,0,-1}},{1,1,-1},false);
    sim.burst({0,1,-2},Y,7,1);
    kinetics::BodyPose rag;
    must(sim.count()==persistent+17&&sim.read(id,rag),"Jolt creates ten articulated bodies and seven debris pieces");
    for(int i=0;i<125;i++)sim.step(1/90.f);
    must(sim.read(id,rag),"Recover ragdoll skin palette");
    V chest=rag.bones[1].pt({0,1.345f,0});
    trace<<"Chest at "<<chest.x<<","<<chest.y<<","<<chest.z<<std::endl;
    must(chest.y>.05f&&chest.y<1.3f&&fabsf(chest.x)<5,"Rigid body hits the floor and stays finite");
    for(int i=0;i<225;i++)sim.step(1/90.f);
    must(sim.count()==persistent,"Jolt constraints and fragments retire");
    vector<Frame> keys{Frame{},Frame{}.rotateY(1.4f)};
    keys[1].p=Y*2;
    auto moving=kinetics::compress(keys,2,1,false);
    keys[1]=keys[0];auto idle=kinetics::compress(keys,2,1,false);
    Frame output[32];
    auto& pool=rift::jobs();
    pool.run(32,[&](size_t n){kinetics::evaluate(*moving,.5f,idle.get(),.2f,.5f,&output[n]);});
    bool healthy=true;for(auto &pose:output)healthy&=fabsf(pose.p.y-.5f)<.01f&&fabsf(length(pose.x)-1)<.01f;
    must(healthy,"Parallel ozz sampling and normalized animation blend");
    if(pool.enabled)must(pool.completed[0]&&pool.completed[1],"Both persistent workers execute jobs");
    Frame a,b,c;
    float amount=rift::plant(a,b,c,{0,.95f,0},{0,.54f,.15f},{0,.1f,0},Z,.14f,.1f);
    must(fabsf(amount-.14f)<.008f&&fabsf(b.pt({0,.1f,0}).y-.24f)<.01f,"Foot solver climbs a 14 cm step");
    vector<kinetics::Walker> walkers{{-X,X,X*2,{}},{X,-X,-X*2,{}}};
    kinetics::avoid(walkers);
    must(length(walkers[0].result-X*2)>.03f&&length(walkers[0].result+walkers[1].result)<.01f,"RVO2 gives reciprocal corrections");
    rift::Binaural filters;
    must(filters.load(root/"assets"/"audio"/"spatial.ir",1),"Steam Audio directional bank");
    vector<int16_t> impulse(64);impulse[0]=26000;
    auto& ear=filters.render(0,rift::Binaural::sector(X,{}),impulse);
    double l=0,r=0;for(size_t i=0;i<ear.size();i+=2){l+=double(ear[i])*ear[i];r+=double(ear[i+1])*ear[i+1];}
    must(r>l*1.25&&l>1,"A source to the right is louder in the right ear");
}
