// SPDX-License-Identifier: MIT
// Included in Game. Plan positions are world-space. Tracking data stays local.
    rift::sdk::flight::Body drift;
    bool orbital()const{return project&&project->orbital;}
    bool smelter()const{return project&&project->foundry;}
    bool railPresent(V p)const{
        return !(p.z>4&&slot()==0)&&!(p.z< -plan.gate&&slot()==4);
    }
    bool touchSurface(V hand)const{
        auto nearBox=[&](const route::Block& b){
            return b.inside(hand,.17f)&&hand.y>b.p.y-.17f&&hand.y<b.p.y+b.h+.17f;
        };
        if(fabsf(hand.y-plan.ground(hand))<.18f)return true;
        for(auto& b:plan.walls)if(nearBox(b))return true;
        for(auto& b:plan.shell)if(nearBox(b))return true;
        // Yellow grab bars along the arrival deck and service airlocks.
        for(auto& bar:grabRails())if(railPresent(bar)){
            if(fabsf(hand.z-bar.z)<.86f&&hypotf(hand.x-bar.x,hand.y-bar.y)<.22f)return true;
        }
        return false;
    }
    std::array<V,12> grabRails()const{
        std::array<V,12> rails{};size_t n=0;
        for(float side:{-1.f,1.f}){
            rails[n++]={side*.74f,1.21f,-.25f};
            for(float z:{-3.1f,-8.7f,-13.4f})rails[n++]={side*3.76f,1.31f,z};
            rails[n++]={side*1.66f,1.21f,-plan.gate-1.63f};
            rails[n++]={side*1.66f,1.21f,6.2f};
        }
        return rails;
    }
    bool insideStationWall(V head)const{
        for(auto& b:plan.walls)
            if(b.inside(head,.035f)&&head.y>b.p.y-.035f&&head.y<b.p.y+b.h+.035f)return true;
        return false;
    }
    bool fitsFlight(V feet,float height)const{
        if(fabsf(feet.x)>plan.half-.19f||feet.z>9.7f||feet.z< -plan.gate-plan.lock+.2f)return false;
        if(feet.y<plan.ground(feet)-.004f||feet.y>5.25f)return false;
        if(slot()==0&&feet.z>2.4f)return false;
        if(feet.z>3.24f&&slot()>0&&fabsf(feet.x)>1.58f)return false;
        if(feet.z< -plan.gate&&slot()==4)return false;
        if(feet.z> -14.1f&&feet.z<=3.24f&&fabsf(feet.x)>3.69f)return false;
        if(feet.z> -20.4f&&feet.z<= -14.1f&&fabsf(feet.x)>3.37f)return false;
        if(feet.z< -plan.bay-2.f&&fabsf(feet.x)>6.36f)return false;
        if(feet.z< -plan.gate+.25f&&slot()!=4&&(!secured||door<.76f||fabsf(feet.x)>1.58f))return false;
        if(entered&&feet.z> -plan.gate-.78f)return false;
        if(entry<.76f&&feet.z<3.35f)return false;
        auto blocked=[&](const route::Block& b){
            return b.inside(feet,.23f)&&feet.y+.09f<b.p.y+b.h&&feet.y+height+.13f>b.p.y;
        };
        for(auto& b:plan.walls)if(blocked(b))return false;
        for(auto& b:plan.shell)if(blocked(b))return false;
        for(auto& d:drones)if((d.kind==Merc||d.kind==Android)&&feet.y<d.pos.y+.5f&&route::range(d.pos,feet)<.52f)return false;
        return true;
    }
    void weightless(const Pilot& in,float dt){
        namespace fly=rift::sdk::flight;
        fly::Input cmd;
        cmd.hands[0]={in.left.p,-in.left.z,in.port,in.gripLeft&&!handItem,in.offHand};
        cmd.hands[1]={in.gun.p,-in.gun.z,in.starboard,in.gripRight,in.tracked};
        cmd.forward=-in.head.z;cmd.boost=in.jet;
        cmd.brake=in.brake||(in.gripLeft&&in.gripRight);
        fly::Limits limits;
        if(comfort==Mode::Comfort)limits={1.6f,2.15f,3.25f,1.4f,1.6f,1.7f};
        bool wasHeld=drift.held();
        V base={player.head.p.x,origin().y,player.head.p.z};
        V delta=drift.step(dt,cmd,limits,[&](size_t,V p){return touchSurface(p+origin());},
                          [&](V p){return fitsFlight(base+p,in.head.p.y);});
        if(!wasHeld&&drift.held()){pulse=.3f;sound(Cue::Boot);}
        if(drift.boosted){sound(Cue::Jet);pulse=.52f;++kit.boosts;}
        if((in.port&&!kit.previous.port)||(in.starboard&&!kit.previous.starboard))sound(Cue::Jet);
        V next=base+delta;
        offset.x+=delta.x;offset.z+=delta.z;
        offset.y=plan.ground(next);
        kit.lift=max(0.f,next.y-offset.y);
    }
