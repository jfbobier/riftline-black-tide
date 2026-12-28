// SPDX-License-Identifier: MIT
#pragma once
// Included in namespace route after Block. Units are metres. A position used
// by the walker is at sole height. Never infer its deck from XZ alone.
struct Crossing {
    int stop;
    float hand,depth,story,wide,door;
    int fit;
};
constexpr Crossing crossings[]={
    // One paired building in each mission. The sign selects the entry bank.
    // The other fields mark the centre of the bridge, storey height, span
    // width along the street, lateral entrance position and obstacles.
    { 2, 1,33.6f,3.82f,3.36f,8.7f,0}, { 7,-1,35.0f,4.02f,2.86f,8.4f,1},
    {13, 1,34.8f,4.10f,2.62f,9.2f,2}, {17,-1,34.1f,3.66f,3.78f,9.1f,3},
    {22,-1,33.5f,3.92f,3.12f,8.8f,4}, {28, 1,34.6f,3.82f,3.52f,8.6f,5},
    {32,-1,35.1f,4.04f,3.06f,8.3f,2}, {38, 1,33.7f,3.74f,3.72f,9.3f,4},
    {42, 1,34.4f,3.68f,2.92f,8.6f,3}, {47,-1,33.9f,4.12f,3.65f,9.4f,1},
    {52, 1,35.3f,3.86f,3.03f,8.4f,4}, {58,-1,34.7f,3.81f,3.72f,8.9f,0},
    {64,-1,33.8f,4.07f,2.82f,9.4f,5}, {68, 1,35.2f,3.87f,3.14f,8.7f,1},
    {74,-1,34.4f,4.13f,3.68f,9.1f,2}
};
inline const Crossing *crossing(int index){
    for(auto &spec:crossings)if(spec.stop==index+1)return &spec;
    return nullptr;
}
struct Flight {
    V start,end;
    float width;
    float t(V p)const{return (p.z-start.z)/(end.z-start.z);}
    bool contains(V p,float plus=0)const{
        return fabsf(p.x-start.x)<width*.5f+plus&&
            p.z>min(start.z,end.z)-plus&&p.z<max(start.z,end.z)+plus;
    }
    float height(V p)const{return std::lerp(start.y,end.y,sat(t(p)));}
};
struct Towers {
    static constexpr float inner=3.24f,divider=6.10f,outer=8.96f,front=-8.22f,rear=16.91f;
    static constexpr int steps=22;
    static constexpr float lane=(divider-inner)*.5f;
    const Crossing *spec=nullptr;
    float hand=1,base=0,h=0,width=0,entrance=0;
    V low{},high{},window{},roof{},balcony{},endDoor{},watch{};
    vector<Flight> stairs;
    vector<Block> pieces;
    vector<V> anchors;
    explicit operator bool()const{return spec!=nullptr;}
    // Local u is positive on the entry bank. v is depth relative to the span.
    V at(float u,float v,float y=0)const{return {hand*u,y,-base-v};}
    float v(V p)const{return -p.z-base;}
    float u(V p)const{return hand*p.x;}
    int deck(V p)const{return clamp(int(p.y/h+.5f),0,2);}
    bool bridge(V p)const{return fabsf(p.x)<inner&&fabsf(v(p))<width*.5f;}
    bool footprint(V p)const{return fabsf(p.x)>=inner&&fabsf(p.x)<=outer&&v(p)>=front&&v(p)<=rear;}
    bool covered(V p)const{
        return (footprint(p)&&p.y<2*h-.23f)||(bridge(p)&&p.y<h-.23f);
    }
    // Floor queries take a reference elevation. A stair replaces just its
    // two connected surfaces. Rooms beneath a higher flight remain usable.
    const Flight* slope(V p)const{
        for(auto &s:stairs)if(s.contains(p)&&p.y>s.start.y-1.75f&&p.y<s.end.y+1.75f)return &s;
        return nullptr;
    }
    float floorAt(V p)const{
        if(!spec)return 0;
        if(auto f=slope(p))return f->height(p);
        int level=deck(p);
        if(level==0||footprint(p)||(level==1&&bridge(p)))return level*h;
        return 0;
    }
    bool supports(V p)const{return fabsf(p.y-floorAt(p))<.18f;}
    static bool obstacle(const Block &b){
        return b.type!=Slab&&b.type!=Step&&b.type!=Lintel;
    }
    static bool blocks(const Block &b,float y){
        return obstacle(b)&&y<b.p.y+b.h-(b.type==Stringer?.29f:.021f)&&y+1.82f>b.p.y+.01f;
    }
    bool free(V p,float pad)const{
        if(!supports(p))return false;
        for(auto &b:pieces)if(b.inside(p,pad)&&blocks(b,p.y))return false;
        return true;
    }
    bool walk(V p,V q,float pad)const{
        if(fabsf(q.y-p.y)>.002f){
            // Never connect a point below an overpass directly to the top.
            // The stair and its two landings are the only sloped graph edges.
            bool connected=false;
            for(auto &s:stairs)if(s.contains(p,.57f)&&s.contains(q,.57f)&&
                    fabsf(p.y-s.height(p))<.02f&&fabsf(q.y-s.height(q))<.02f){
                connected=true;break;
            }
            if(!connected)return false;
        }else{
            for(auto &s:stairs){
                if(p.y<s.start.y-.01f||p.y>s.end.y+.01f)continue;
                Block cut{(s.start+s.end)*.5f,s.width-.015f,1,fabsf(s.end.z-s.start.z)-.015f,Step};
                if(cut.hit(p,q-p,1,0,true)<.99999f){
                    if(!s.contains(p,.04f)||!s.contains(q,.04f))return false;
                }
            }
        }
        for(auto &b:pieces){
            if(!obstacle(b))continue;
            // The top riser closes off the room below the landing. A walker
            // travelling up this flight passes over it as the tread rises.
            if(b.type==Stringer&&max(p.y,q.y)>=b.p.y+b.h-.29f)continue;
            if(max(p.y,q.y)+1.82f<=b.p.y||min(p.y,q.y)>=b.p.y+b.h-.021f)continue;
            Block solid=b;solid.p.y-=1.805f;solid.h+=1.779f;
            if(solid.hit(p,q-p,1,pad)<.99999f)return false;
        }
        return true;
    }
    void solid(float x1,float x2,float z1,float z2,float y,float tall,Piece type){
        if(x2<=x1||z2<=z1||tall<=0)return;
        pieces.push_back({at((x1+x2)*.5f,(z1+z2)*.5f,y),x2-x1,tall,z2-z1,type});
    }
    void along(float x,float a,float b,float y,float t,Piece type=Facade){
        solid(x-.096f,x+.096f,a,b,y,t,type);
    }
    void across(float v0,float a,float b,float y,float t,Piece type=Facade){
        solid(a,b,v0-.096f,v0+.096f,y,t,type);
    }
    void node(float x,float d,float y){anchors.push_back(at(x,d,y));}
    void flight(float x,float z0,float z1,float y){
        Flight f{at(x,z0,y),at(x,z1,y+h),2*lane};
        stairs.push_back(f);
        float a=min(z0,z1),b=max(z0,z1),dir=z1>z0?1.f:-1.f;
        // Keep the stair shaft physically separated from both rooms.
        along(x-lane,a,b,y,h+.96f,Well);along(x+lane,a,b,y,h+.96f,Well);
        across(z0,x-lane,x+lane,y+h,.91f,Parapet);
        across(z1,x-lane,x+lane,y,h-.02f,Stringer);
        for(int j=0;j<steps;j++){
            float dz=(b-a)/steps;
            float lo=dir>0?a+j*dz:b-(j+1)*dz;
            solid(x-lane,x+lane,lo,lo+dz,y,h*(j+.5f)/steps,Step);
        }
        node(x,z0-dir*.45f,y);node(x,z1+dir*.45f,y+h);
    }
    void deckSlabs(float x,float level){
        float z=front;
        for(auto &s:stairs)if(fabsf(s.start.x-x*hand)<.2f&&fabsf(s.end.y-level)<.01f){
            float a=-max(s.start.z,s.end.z)-base,b=-min(s.start.z,s.end.z)-base;
            solid(x-lane,x+lane,z,a,level-.231f,.231f,Slab);
            z=b;
        }
        solid(x-lane,x+lane,z,rear,level-.231f,.231f,Slab);
    }
    void build(const Crossing &s){
        spec=&s;hand=s.hand;base=s.depth;h=s.story;width=s.wide;entrance=s.door;
        constexpr float in=inner+lane,out=divider+lane;
        low=at(0,0);high=at(0,0,h);
        window=at(inner+.64f,front+.56f,h);
        roof=at(-inner-.72f,front+.53f,h*2);
        balcony=at(5.1f,front+1.23f,h*2);
        watch=at(-inner-.48f,-3.03f,h);
        endDoor=at(-out,rear,0);
        // First flight doubles back toward the street. The inner flight
        // above the lobby is optional and leads to the near observation roof.
        flight(out,6.91f,-.51f,0);
        flight(in,2.52f,9.66f,h);
        // Far bank. Enter the rooftop at the front, traverse it, then
        // descend two separate flights to reach the back of the building.
        flight(-out,2.36f,-4.92f,h);
        flight(-out,13.30f,6.27f,h);
        flight(-in,6.16f,13.36f,0);
        for(float x:{in,out,-in,-out})for(float level:{h,2*h})deckSlabs(x,level);
        solid(-inner,inner,-width*.5f,width*.5f,h-.29f,.29f,Slab);
        for(float sign:{-1.f,1.f}){
            across(sign*width*.5f,-inner,inner,h,.865f,Parapet);
            float x=sign*inner,l=sign>0?inner:-outer,r=sign>0?outer:-inner;
            // Real apertures. Only sills, lintels and mullions block fire.
            across(front,l,r,0,h,Facade);
            across(front,l,r,h,.81f,Sill);across(front,l,r,h+2.78f,h-2.78f,Lintel);
            for(float t:{l+.13f,sign*divider,r-.13f})across(front,t-.122f,t+.122f,h,h,Pier);
            across(front,l,r,2*h,.74f,Parapet);
            across(rear,l,r,h,h);across(rear,l,r,2*h,.99f,Parapet);
            along(x,front,rear,2*h,.81f,Parapet);
            along(sign*outer,front,rear,0,2*h+.99f,Facade);
            along(x,front,-width*.5f,h,.84f,Sill);
            along(x,front,-width*.5f,h+2.68f,h-2.68f,Lintel);
            along(x,-width*.5f-.25f,-width*.5f,h,h,Pier);
            along(x,width*.5f,width*.5f+.25f,h,h,Pier);
            along(x,-width*.5f,width*.5f,h+2.79f,h-2.79f,Lintel);
            along(x,width*.5f,5.6f,h,.86f,Sill);
            along(x,width*.5f,5.6f,h+2.68f,h-2.68f,Lintel);
            along(x,5.6f,rear,h,h);
            along(x,front,3.21f,0,.94f,Sill);
            along(x,front,3.21f,2.59f,h-2.59f,Lintel);
            for(float t:{front+.14f,-3.42f,1.94f})along(x,t-.114f,t+.114f,0,h,Pier);
            along(x,3.21f,sign>0?entrance-1.22f:rear,0,h);
            for(float y:{0.f,h,2*h}){
                for(float t:{front+1.f,-1.43f,0.f,3.49f,5.35f,7.56f,10.56f,14.56f,rear-.84f}){
                    node(sign*in,t,y);node(sign*out,t,y);
                }
            }
            node(sign*(inner+.82f),0,h);
        }
        // First bank can only be entered beyond the bridge. The far bank's
        // exit is behind the retaining wall. Both can be retraced on foot.
        along(inner,entrance+1.22f,rear,0,h);
        along(inner,entrance-1.22f,entrance+1.22f,2.78f,h-2.78f,Lintel);
        across(rear,inner,outer,0,h);
        across(rear,-divider,-inner,0,h);
        across(rear,-outer,-divider,2.8f,h-2.8f,Lintel);
        across(12.18f,-inner,inner,0,3.72f,Bulkhead);
        across(4.37f,-outer,-inner,h,h,Bulkhead);
        // Cover and offset counters vary by district and floor.
        float shift=(s.fit%3)*.39f;
        solid(-2.91f,-1.74f,-4.4f+shift,-2.55f+shift,0,s.fit%2?1.96f:1.11f,Casework);
        solid(1.48f,2.96f,1.91f+shift,2.97f+shift,0,1.15f,Casework);
        solid(3.67f,5.03f,4.11f,5.95f,0,1.12f,Casework);
        solid(6.88f,8.49f,10.91f+shift,12.24f+shift,0,2.22f,Casework);
        solid(5.21f,6.55f,-5.61f+shift,-4.72f+shift,h,1.04f,Casework);
        solid(-5.42f,-4.23f,-3.76f,-2.65f,h,1.04f,Casework);
        solid(-5.03f,-3.61f,7.71f+shift,9.24f+shift,2*h,1.13f,Casework);
        solid(-8.51f,-6.78f,14.10f+shift,15.27f+shift,2*h,1.1f,Casework);
        solid(5.42f,7.28f,-1.17f,1.37f,2*h,1.12f,Casework);
        if(s.fit%2)solid(-7.47f,-5.43f,3.22f,3.94f,2*h,1.61f,Casework);
        if(s.fit==1||s.fit==3)solid(-.33f,.91f,-width*.48f,-width*.48f+.83f,h,1.04f,Casework);
        if(s.fit==2||s.fit==4)solid(-.83f,.73f,width*.47f-.84f,width*.47f,h,1.02f,Casework);
        node(0,0,0);node(0,0,h);node(0,entrance,0);
        node(in,entrance,0);node(inner-.77f,entrance,0);
        node(-out,rear+.86f,0);node(-out,rear-1.17f,0);
        node(-out,5.29f,h);node(-in,5.31f,h);
        node(-out,14.41f,h);node(-in,14.41f,h);
        for(auto &b:pieces)if(b.type==Casework){
            for(float x:{-1.f,1.f})for(float z:{-1.f,1.f})
                anchors.push_back(b.p+V{x*(b.w*.5f+.46f),0,z*(b.d*.5f+.46f)});
        }
    }
};
