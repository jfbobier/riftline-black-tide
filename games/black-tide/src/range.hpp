// SPDX-License-Identifier: MIT
// A no-save practice range. Only starting arrangements are scripted.
// All six exercises run through the same Game::step, weapon and damage paths.
    const char* drillName()const{
        static const char*list[]={"RETURN TRIP","SPECIAL DELIVERY","ALIVE PAYS BETTER","SHORT CIRCUIT","ROOF RUN","CLOSE ACCOUNT"};
        return list[drill];
    }
    string lesson(bool vr)const{
        if(wonDrill)return vr?"PASSED    Y NEXT    A REPEAT":"PASSED    Q NEXT    E REPEAT";
        if(drones.empty()&&drill!=4)return vr?"A   RESET     Y   NEXT":"E   RESET     Q   NEXT";
        switch(drill){
        case 0:return vr?"SHOOT TWICE THEN HOLD AND RELEASE R GRIP":"FIRE TWICE THEN HOLD AND RELEASE R";
        case 1:return kit.catchPower?(vr?"AIM LEFT HAND AND RELEASE":"AIM AND RELEASE RMB"):
          (vr?"TAP LEFT TRIGGER AS THE BOLT ARRIVES":"TAP RMB JUST BEFORE IMPACT");
        case 2:return vr?"LEFT GRIP TWICE   /   WITHIN 5 M":"G TO DISARM THEN G WITHIN 5 M";
        case 3:return vr?"R CLICK   /   SHOOT THE ARC CELL":"F FOR REFLEX THEN SHOOT THE ARC CELL";
        case 4:return comfort==Mode::Comfort?"TAKE THE STAIRS TO THE ROOF":
           (vr?"L CLICK TO BRIDGE THEN L CLICK TO ROOF":"C TO BRIDGE THEN C TO ROOF");
        default:return vr?"RIGHT STICK UP   /   STRIKE TWICE":"V TO STAGGER THEN STRIKE AGAIN";
        }
    }
    void beginDrill(int id){
        drill=id;practice=true;wonDrill=false;
        restore({27});openWorld();phase=Phase::Battle;jammed=true;kit={};kit.mark=-1;
        const auto &s=plan.sky;
        offset=s.at(0,-6.3f);player=Pilot{};
        player.head.p=offset+Y*1.67f;player.gun=player.head;
        auto post=[&](Kind k,V pos,int hp,float first)->Drone&{
            auto &d=add(k,pos,hp,k==Merc?.435f:.48f);
            d.tactic=Overwatch;d.next=first;d.awake=true;d.group=-1;
            return d;
        };
        switch(id){
        case 0:
            post(Merc,s.at(0,-.13f,1.24f),20,4.8f);
            say(Line::Spot2,s.low,2);
            break;
        case 1:
            post(Scout,s.at(0,.07f,1.6f),12,1.11f);
            say(Line::Droid,s.low,2);break;
        case 2:
            post(Merc,s.at(.2f,-2.51f,1.24f),26,2.4f).warrant=1;kit.mark=1;
            say(Line::Silk,s.low,2);break;
        case 3:
            post(Android,s.at(-.86f,-.44f,1.37f),24,2.03f);
            post(Android,s.at(.91f,1.42f,1.37f),24,2.23f);
            kit.relays.push_back({s.at(0,-1.32f,.65f),2});
            say(Line::Droid2,s.low,2);break;
        case 4:
            post(Merc,s.window+Y*1.24f,13,3.06f);
            post(Merc,s.roof+Y*1.24f,16,6.13f);
            say(Line::Sniper,s.roof,2);break;
        case 5:
            post(Android,s.at(0,-4.87f,1.37f),23,3);
            say(Line::Droid,s.low,2);break;
        }
        sound(Cue::Ready);
        requireRelease=true;
    }
    void grade(){
        if(wonDrill)return;
        bool clear=drones.empty();
        auto move=kit.style.last;
        switch(drill){
        case 0:wonDrill=clear&&move==Trick::Return;break;
        case 1:wonDrill=clear&&kit.parries&&move==Trick::Parry;break;
        case 2:wonDrill=brought==2;break;
        case 3:wonDrill=clear&&kit.stops>0&&move==Trick::Arc;break;
        case 4:wonDrill=!kit.flight&&offset.y>plan.sky.h*1.98f;break;
        case 5:wonDrill=clear&&move==Trick::Finish;break;
        }
        if(wonDrill){sound(Cue::Cash);bolts.clear();}
    }
