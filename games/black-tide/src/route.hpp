// SPDX-License-Identifier: MIT
#pragma once
#include "core.hpp"
#include "districts.hpp"

// Rectangles in the authored floor plan are also the collision, visibility
// and navigation data. +depth in the plan is -Z in the right-handed world.
namespace route {
inline V flat(V p){p.y=0;return p;}
inline float range(V a,V b){return length(flat(a-b));}
inline V point(float x,float depth){return {x,0,-depth};}
enum Piece { Edge, Rail, Barrier, Freight, Room, Pier, Terminal, Back, Building, Pit, Counter, Guard, Jamb, Duct, Cap, Shutter, Curb, Facade, Slab, Step, Sill, Lintel, Well, Parapet, Casework, Bulkhead, Stringer };
struct Block {
    V p;
    float w,h,d;
    Piece type;
    bool inside(V q,float pad)const{
        return fabsf(q.x-p.x)<w*.5f+pad&&fabsf(q.z-p.z)<d*.5f+pad;
    }
    // Slab intersection against a segment or a ray. Movement expands only
    // the XZ footprint. Shots use the actual vertical extent.
    float hit(V from,V dir,float limit,float pad=0,bool path=false)const{
        float first=0,last=limit;
        auto axis=[&](float a,float v,float r){
            if(fabsf(v)<1e-6f)return fabsf(a)<=r;
            float x=(-r-a)/v,y=(r-a)/v;
            first=max(first,min(x,y));last=min(last,max(x,y));return last>=first;
        };
        if(!axis(from.x-p.x,dir.x,.5f*w+pad)||!axis(from.z-p.z,dir.z,.5f*d+pad))return limit;
        if(!path&&!axis(from.y-p.y-.5f*h,dir.y,.5f*h))return limit;
        return first;
    }
};
#include "crossing.hpp"
struct Cell {
    char code;
    V p;
    float w,d,base;
    V uphill;
    bool stair()const{return uphill.x!=0||uphill.z!=0;}
    bool inside()const{return code=='i'||code=='I'||code=='c'||code=='a'||code=='b';}
    bool solid()const{return code=='#'||code=='o';}
    float run()const{return uphill.x?w:d;}
};
struct Portal {V p,front;float span;};
struct Plan {
    static constexpr float radius=.31f;
    static constexpr float unit=2.56f,run=4.8f,first=24.f,half=unit*3.5f,lock=7.f;
    Towers sky;
    V exit{},middle{},postA{},postB{},fuse{};
    float bay=0,gate=0,rise=0;
    int section=0,approach=0;
    size_t fixedShell=0;
    bool gallery=false;
    const char* district="";
    vector<Block> walls,shell;
    vector<Cell> cells;
    vector<Portal> doors;
    int lookup[6][7]{};
    int rows=0;
    const Cell* cell(V p)const{
        if(sky||p.z> -first||p.z<=-bay||fabsf(p.x)>=half)return nullptr;
        return &cells[lookup[min(rows-1,int((-p.z-first)/run))][min(6,int((p.x+half)/unit))]];
    }
    float ground(V p)const{
        if(sky)return sky.floorAt(p);
        const Cell *a=cell(p);
        if(!a||!a->stair())return a?a->base:0;
        return rise*sat(.5f+dot(p-a->p,a->uphill)/a->run());
    }
    V stand(V p)const{p.y=ground(p);return p;}
    bool covered(V p)const{
        if(sky&&sky.covered(p))return true;
        if(auto a=cell(p))return a->inside();
        return p.z>3.f||p.z<-gate||(gallery&&p.z< -bay-2)||(approach==2&&p.z>-13.58f)||
            (approach==1&&(fabsf(p.z+3.8f)<1.26f||fabsf(p.z+11.52f)<1.26f));
    }
    bool lens(V p)const{
        if(!sky&&p.y<ground(p)+.06f)return false;
        if(sky)for(auto&b:sky.pieces)if(p.y>b.p.y&&p.y<b.p.y+b.h&&b.inside(p,.018f))return false;
        for(auto&b:shell)if(p.y>b.p.y&&p.y<b.p.y+b.h&&b.inside(p,.02f))return false;
        return true;
    }
    vector<V> nodes;
    vector<float> costs;
    int layout=0;
    float side=1;
    V terminal{},leftHide{},rightHide{},anchor{};
    bool free(V q,float pad=radius)const{
        if(fabsf(q.x)>half||q.z>10.f||q.z< -gate-lock)return false;
        if(sky&&!sky.free(q,pad))return false;
        for(auto &b:walls)if(b.inside(q,pad))return false;
        return true;
    }
    float ray(V p,V dir,float limit=90.f)const{
        for(auto &b:walls)limit=b.hit(p,dir,limit);
        for(auto &b:shell)limit=b.hit(p,dir,limit);
        for(auto &b:sky.pieces)limit=b.hit(p,dir,limit);
        if(dir.y<-.0001f)limit=min(limit,max(0.f,-p.y/dir.y));
        return limit;
    }
    V impactNormal(V from,V dir,float distance)const{
        V p=from+dir*distance,normal=Y;
        float best=fabsf(p.y);
        auto test=[&](const Block& b){
            if(fabsf(b.hit(from,dir,distance+.1f)-distance)>.002f)return;
            V v=p-b.p-Y*(.5f*b.h);
            auto face=[&](float delta,float size,V axis){
                V n=delta<0?-axis:axis;
                float gap=fabsf(fabsf(delta)-size*.5f);
                if(dot(n,dir)<0&&gap<best){normal=n;best=gap;}
            };
            face(v.x,b.w,X);face(v.y,b.h,Y);face(v.z,b.d,Z);
        };
        for(auto& b:walls)test(b);
        for(auto& b:shell)test(b);
        for(auto& b:sky.pieces)test(b);
        return normal;
    }
    bool sight(V p,V q)const{
        for(auto &b:walls)if(b.hit(p,q-p,1)<.999f)return false;
        for(auto &b:shell)if(b.hit(p,q-p,1)<.999f)return false;
        for(auto &b:sky.pieces)if(b.hit(p,q-p,1)<.999f)return false;
        if(q.y<0)return false;
        return true;
    }
    bool walk(V p,V q,float pad=radius)const{
        for(auto &b:walls)if(b.hit(p,q-p,1,pad,true)<.99999f)return false;
        if(sky&&!sky.walk(p,q,pad))return false;
        return true;
    }
    V move(V p,V delta,float pad=radius)const{
        int steps=1+int(length(delta)/.112f);
        for(int j=0;j<steps;j++){
            V x=p+X*(delta.x/steps);if(free(x,pad))p=sky?stand(x):x;
            V z=p+Z*(delta.z/steps);if(free(z,pad))p=sky?stand(z):z;
        }
        return p;
    }
    float cost(V a,V b)const{return sky?length(a-b):range(a,b);}
    V nearest(V p)const{
        if(free(p,radius+.026f))return p;
        V closest={};float best=1e5f;
        for(auto n:nodes)if(cost(n,p)<best){best=cost(n,p);closest=n;}
        return closest;
    }
    void navigation(){
        nodes.clear();
        for(auto &b:walls)for(int x:{-1,1})for(int z:{-1,1}){
            V p=b.p+V{x*(b.w*.5f+radius+.12f),0,z*(b.d*.5f+radius+.12f)};
            p.y=0;
            if(!free(p,radius+.03f))continue;
            bool duplicate=false;
            for(auto n:nodes)if(range(n,p)<.06f){duplicate=true;break;}
            if(!duplicate)nodes.push_back(p);
        }
        if(sky)for(auto a:sky.anchors){
            if(!free(a,radius+.01f))continue;
            bool duplicate=false;
            for(auto p:nodes)if(length(a-p)<.045f){duplicate=true;break;}
            if(!duplicate)nodes.push_back(a);
        }
        int n=int(nodes.size());costs.assign(n*n,1e5f);
        for(int i=0;i<n;i++){
            costs[i*n+i]=0;
            for(int j=0;j<i;j++)if(walk(nodes[i],nodes[j]))
                costs[i*n+j]=costs[j*n+i]=cost(nodes[i],nodes[j]);
        }
        for(int k=0;k<n;k++)for(int i=0;i<n;i++)if(costs[i*n+k]<1e5f)for(int j=0;j<n;j++)
            costs[i*n+j]=min(costs[i*n+j],costs[i*n+k]+costs[k*n+j]);
    }
    // Connect transient endpoints to a precomputed corner visibility graph.
    V guide(V from,V goal,float *distance=nullptr)const{
        if(walk(from,goal)){
            if(distance)*distance=cost(from,goal);
            return sky?goal:flat(goal);
        }
        int n=int(nodes.size());
        V best=sky?from:flat(from);float shortest=1e5f;
        vector<float> tail(n,1e5f);
        for(int j=0;j<n;j++)if(walk(nodes[j],goal))tail[j]=cost(nodes[j],goal);
        for(int i=0;i<n;i++){
            float step=cost(nodes[i],from);
            if(step<.026f||step>=shortest||!walk(from,nodes[i]))continue;
            for(int j=0;j<n;j++){
                float d=step+costs[i*n+j]+tail[j];
                if(d<shortest){shortest=d;best=nodes[i];}
            }
        }
        if(distance)*distance=shortest;
        return best;
    }
    void put(V p,float w,float h,float d,Piece type){walls.push_back({p,w,h,d,type});}
    void strip(V p,V span,float w,float h,float depth,Piece type){
        put(p,span.x?w:depth,h,span.x?depth:w,type);
    }
    void ceiling(V p,float w,float d,float h=.19f){shell.push_back({p,w,h,d,Cap});}
    void architecture(int index,const District& districtData){
        district=districtData.name;
        cells.clear();doors.clear();rows=0;
        const char *line=districtData.rows;
        while(*line){
            for(int j=0;j<7;j++){
                char k=line[j];
                float width=unit;
                bool crossLane=k=='>'||k=='<';
                if(crossLane)width*=2;
                V p=point((j-3)*unit+(crossLane?unit*.5f:0),first+(rows+.5f)*run);
                V up=k=='^'||k=='a'?-Z:k=='v'||k=='b'?Z:k=='>'?X:k=='<'?-X:V{};
                float base=k=='+'||k=='I'?rise:0;
                lookup[rows][j]=int(cells.size());
                if(crossLane){j++;lookup[rows][j]=int(cells.size());}
                cells.push_back({k,p,width,run,base,up});
            }
            line+=7;if(*line)line++;rows++;
        }
        bay=first+rows*run;gate=bay+15.84f;
        // At mismatched floor edges the solid fascia stops bullets and the
        // parapet blocks feet. Along a stair the side cannot be stepped off.
        auto border=[&](V p,V normal,float span,int ai,int bi){
            if(ai==bi)return;
            Cell road{'.',{},unit,run,0,{}};
            auto &a=ai<0?road:cells[ai];
            auto &b=bi<0?road:cells[bi];
            V across=cross(Y,normal);
            if(a.code=='#'||b.code=='#')return;
            if(a.code=='o'&&b.code=='o')return;
            auto height=[&](const Cell&c){
                return c.stair()?rise*sat(.5f+dot(p-c.p,c.uphill)/c.run()):c.base;
            };
            float ay=height(a),by=height(b);
            bool sideA=a.stair()&&fabsf(dot(a.uphill,normal))<.5f;
            bool sideB=b.stair()&&fabsf(dot(b.uphill,normal))<.5f;
            if(sideA&&sideB&&dot(a.uphill,b.uphill)>.99f)return;
            bool above=sideA||sideB;
            if(above||fabsf(ay-by)>.05f||a.solid()||b.solid()){
                if(a.inside()||b.inside()){
                    strip(p,across,span,(above?rise:max(ay,by))+3.5f,.18f,Building);
                }else if(above){
                    auto &c=sideA?a:b;
                    constexpr int count=8;
                    V dir=dot(across,c.uphill)>0?across:-across;
                    // A single walking barrier. Shot geometry follows the railing.
                    strip(p-Y,across,span,.4f,.14f,Curb);
                    for(int j=0;j<count;j++){
                        float u=(j+.5f)/count;
                        V q=p+dir*((u-.5f)*span);
                        shell.push_back({q,across.x?span/count:.12f,rise*u+.86f,across.x?.12f:span/count,Guard});
                    }
                }else strip(p,across,span,max(ay,by)+.86f,.145f,Guard);
                return;
            }
            if(a.inside()==b.inside())return;
            // Portal normal points out of the building.
            float leaf=(span-1.96f)*.5f;
            doors.push_back({p+Y*ay,a.inside()?normal:-normal,span});
            for(int k:{-1,1})strip(p+Y*ay+across*(k*(span-leaf)*.5f),across,leaf,3.51f,.23f,Jamb);
            shell.push_back({p+Y*(ay+2.61f),across.x?1.96f:.23f,.89f,across.x?.23f:1.96f,Jamb});
        };
        for(int j=0;j<7;j++){
            for(int i=0;i<=rows;i++){
                border(point((j-3)*unit,first+i*run),-Z,unit,i?lookup[i-1][j]:-1,i==rows?-1:lookup[i][j]);
                if(i<rows&&j)border(point((j-3.5f)*unit,first+(i+.5f)*run),X,run,lookup[i][j-1],lookup[i][j]);
            }
        }
        for(auto &a:cells){
            if(a.code=='#')put(a.p,a.w,4.54f+float((index+int(a.p.x+64))%4)*1.23f,a.d,Room);
            if(a.code=='o')put(a.p-Y*1.4f,a.w,1.18f,a.d,Pit);
            if(a.code=='c')put(a.p+X*.438f+Z*1.04f,1.25f,1.05f,.84f,Counter);
            if(a.stair()){
                float u=a.run()/16.f;
                for(int i=0;i<16;i++){
                    V q=a.p+a.uphill*((i-7.5f)*u);
                    shell.push_back({q,a.uphill.x?u:a.w,(i+.5f)*rise/16.f,a.uphill.x?a.d:u,Terminal});
                }
            }else if(a.base>0)shell.push_back({a.p,a.w,a.base,a.d,Terminal});
            if(a.inside())ceiling(a.p+Y*(3.51f+(a.stair()?rise:a.base)),a.w,a.d);
        }
    }
    void airlock(float depth){
        for(float s:{-1.f,1.f})put(point(1.99f*s,depth+lock*.5f),.32f,3.34f,lock,Duct);
        ceiling(point(0,depth+lock*.5f)+Y*3.21f,3.96f,lock);
    }
    void shutters(float incoming,float outgoing){
        shell.resize(fixedShell);
        if(section!=4&&outgoing<1)shell.push_back({point(0,gate)+Y*(outgoing*3.23f),3.71f,3.23f,.2f,Shutter});
        if(section!=0&&incoming<1)shell.push_back({point(0,-3)+Y*(incoming*3.23f),3.71f,3.23f,.2f,Shutter});
    }
    void build(int index,const District* custom=nullptr){
        index=min(74,index);
        walls.clear();shell.clear();
        section=index%5;layout=index/5;
        approach=section==0?0:1+(section-1+(layout%5==0?0:layout*3))%4;
        if(index==26)approach=1;
        side=(index*3+layout/2)%5<3?1.f:-1.f;
        rise=2.56f+.16f*((index+layout)%4);
        gallery=(index%5==2||index%5==1||layout==3||layout==8||layout==11);
        sky={};
        if(auto s=custom?nullptr:crossing(index)){
            district=atlas[index].name;cells.clear();doors.clear();rows=0;
            sky.build(*s);rise=sky.h;
            bay=sky.base+route::Towers::rear+1.65f;gate=bay+15.84f;
        }else architecture(index,custom?*custom:atlas[index]);
        bool firstStage=section==0,last=section==4;
        for(float s:{-1.f,1.f}){
            put(point(4.32f*s,5.4f),.84f,2.41f,17.96f,Edge);
            put(point(3.92f*s,17.15f),.64f,1.04f,6.5f,Rail);
            put(point(6.63f*s,20.63f),6.06f,2.48f,.46f,Barrier);
            put(point((half+.36f)*s,(bay+22.51f)*.5f),.72f,7.15f,bay-18.43f,Edge);
            put(point(8.02f*s,bay+1.96f),2.78f,3.47f,.56f,Room);
            put(point(6.98f*s,bay+9.06f),.70f,gallery?5.9f:4.05f,14.68f,Edge);
            if(!firstStage)put(point(3*s,-3.13f),2.36f,3.64f,.32f,Building);
            if(!last)put(point(4.41f*s,gate),5.16f,5.24f,.42f,Building);
        }
        if(approach==2)ceiling(point(0,5.3f)+Y*3.83f,8.11f,16.58f,.25f);
        if(approach==1)for(float d:{3.8f,11.52f})ceiling(point(0,d)+Y*4,9.74f,2.52f,.30f);
        if(firstStage)put(point(0,-2.86f),8.66f,2.48f,.4f,Back);
        else{
            airlock(-10);
            put(point(0,-10.1f),3.96f,3.4f,.2f,Shutter);
        }
        if(last)put(point(0,gate+.45f),14,4.78f,.76f,Back);
        else{
            airlock(gate);
            put(point(0,gate+lock+.1f),3.96f,3.4f,.2f,Shutter);
            ceiling(point(0,gate)+Y*3.21f,4.26f,.51f,2.01f);
        }
        if(gallery)ceiling(point(0,(bay+gate)*.5f+1)+Y*5.75f,13.69f,gate-bay-2,.32f);
        // Vary cover, entry direction, ambush distances and objective placement.
        float lead=5.54f+.68f*((index*7)%5);
        postA=point(-2.16f*side,lead+1.19f);
        postB=point(2.18f*side,10.08f+.48f*(layout%4));
        put(postA+Z*1.19f,1.79f,2.21f,1.14f,Freight);
        put(postB+Z*1.34f,1.82f,section==3?2.17f:1.09f,1.07f,Freight);
        if(approach==2){
            put(point(side*1.22f,3.28f),3.74f,1.07f,.96f,Barrier);
            put(point(-side*1.54f,11.86f),3.51f,2.17f,.74f,Barrier);
        }else if(approach==3){
            put(point(.08f,5.48f),1.41f,2.44f,2.23f,Pier);
            put(point(-side*1.07f,12.84f),1.73f,1.08f,.91f,Freight);
        }else if(approach==4){
            put(point(-side*1.32f,2.37f),3.73f,2.07f,.86f,Barrier);
            put(point(side*.73f,12.6f),2.81f,1.13f,.89f,Barrier);
        }
        put(point(-side*1.45f,15.63f),2.48f,1.04f,.83f,Barrier);
        put(point(-side*4.74f,22.06f),1.54f,2.21f,1.08f,Freight);
        put(point(-side*4.47f,bay+5.28f),1.65f,2.23f,1.31f,Freight);
        put(point(side*4.4f,bay+6.84f),2.36f,1.07f,.78f,Barrier);
        for(float s:{-1.f,1.f})put(point(s*5.83f,bay+11.94f),1.38f,3.95f,1.36f,Pier);
        exit=point(0,last?gate-1.1f:gate+4.5f);
        terminal=point(((index+layout*3)%5-2)*.98f,bay+8.73f);
        leftHide=point(-4.74f*side,23.11f);
        anchor=point(-4.47f*side,bay+6.61f);
        navigation();
        if(sky){
            middle=sky.high;rightHide=sky.window;
            fixedShell=shell.size();shutters(1,0);
            fuse=middle+Y*1.72f;
            return;
        }
        // Choose reachable upper or indoor positions, with at least one guard
        // ahead on the player's route and one behind lateral cover.
        V start=point(0,22);
        float high=-1e5f,front=-1e5f;
        for(auto &a:cells)if(!a.stair()&&!a.solid()&&a.code!='c'&&free(a.p)){
            float dist;guide(start,a.p,&dist);if(dist>200)continue;
            float value=a.base*15.f+float(a.inside())-fabsf(a.p.z+(first+bay)*.5f)-fabsf(a.p.x+side*1.63f)*.42f;
            if(value>high){high=value;middle=a.p;}
            float nearEnd=-a.p.z+a.p.x*side*.46f;
            if(nearEnd>front){front=nearEnd;rightHide=a.p;}
        }
        fixedShell=shell.size();
        shutters(1,0);
        fuse=stand(middle)+Y*1.7f-Z*1.41f;
    }
};
}
