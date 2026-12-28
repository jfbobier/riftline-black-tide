// SPDX-License-Identifier: MIT
#pragma once
#include "game.hpp"
// Stable machine output. No window, XR runtime or graphics device needed.
// Query the game's actual collision, sight and path code, not a tile proxy.
inline int analyze(const fs::path& out,std::shared_ptr<const Contract> project,bool play){
    std::ofstream json(out/"levels.json");
    if(!json)throw std::runtime_error("Cannot write levels.json");
    int count=project?5:75,bad=0;
    json<<"{\"schema\":1,\"levels\":[";
    auto vec=[&](V p){json<<'['<<p.x<<','<<p.y<<','<<p.z<<']';};
    Game g;g.effects=false;g.project=project;
    for(int i=0;i<count;i++){
        g.restore({i+(project?project->base:0)});g.spawn();
        auto& p=g.plan;
        V start{},objective=p.stand(p.terminal);
        float a=0,b=0;p.guide(start,objective,&a);p.guide(objective,p.exit,&b);
        bool accessible=a<165&&b<165&&p.free(objective)&&p.free(p.exit);
        int isolated=0,steps=0,interiors=0,visible=0,cover=0;
        for(auto& cell:p.cells){
            steps+=cell.stair();interiors+=cell.inside();
            if(cell.solid()||cell.code=='c'||!p.free(cell.p))continue;
            float dist=0;p.guide(start,p.stand(cell.p),&dist);
            if(dist>=175)isolated++;
        }
        if(i)json<<',';
        json<<"{\"stop\":"<<i+1<<",\"name\":\""<<p.district<<"\",\"actorPositions\":[";
        bool first=true;
        for(auto& d:g.drones)if(d.enemy()){
            visible+=p.sight(Y*1.67f,d.pos);
            if(!first)json<<',';first=false;vec(d.pos);
        }
        json<<"],\"objective\":";vec(objective);json<<",\"exit\":";vec(p.exit);
        json<<",\"solids\":[";first=true;
        for(auto&s:kinetics::collision(p)){
            if(!first)json<<',';first=false;
            json<<'[';vec(s.center);json<<',';vec(s.size);json<<','<<int(s.floor)<<']';
        }
        auto route=g.routes->path(start,objective);
        json<<"],\"detour\":[";first=true;
        for(auto q:route){if(!first)json<<',';first=false;vec(q);}
        // Exposure per metre of the actual approach. Compare knee and
        // eye rays to flag useful low cover and uninterrupted crossfire.
        json<<"],\"samples\":[";first=true;
        int peak=0;
        for(int z=0;z<=int(p.bay)+9;z++)for(int x=-8;x<=8;x++){
            V q=p.stand(route::point(float(x),float(z)));if(!p.free(q))continue;
            int threats=0;bool protectedKnees=false;
            for(auto& d:g.drones)if(d.enemy()&&length(q-d.pos)<18.5f&&p.sight(q+Y*1.62f,d.pos)){
                threats++;if(!p.sight(q+Y*.74f,d.pos))protectedKnees=true;
            }
            if(!first)json<<',';first=false;
            json<<'['<<x<<','<<z<<','<<threats<<','<<int(protectedKnees)<<']';
            cover+=protectedKnees;peak=max(peak,threats);
        }
        if(!accessible||isolated)bad++;
        json<<"],\"reachable\":"<<(accessible?"true":"false")<<",\"isolatedRooms\":"<<isolated<<",\"walkMetres\":"<<a+b
            <<",\"navPolygons\":"<<g.routes->polygons()<<",\"stairs\":"<<steps<<",\"rooms\":"<<interiors
            <<",\"entrySightlines\":"<<visible<<",\"peakCrossfire\":"<<peak<<",\"coverSamples\":"<<cover<<'}';
    }
    json<<"],\"rejected\":"<<bad<<",\"replay\":";
    int status=0;
    if(play&&!bad){status=replay::run(.46f,true,project);json<<(status?"false":"true");}else json<<"null";
    json<<"}\n";json.close();
    trace<<"Level inspection "<<count<<" stops, rejected "<<bad<<", replay status "<<status<<std::endl;
    return bad||status||!json.good()?1:0;
}
