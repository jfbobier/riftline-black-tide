// SPDX-License-Identifier: MIT
#pragma once
#include "story.hpp"
#include "contract.hpp"
#include "route.hpp"
#include "floor.hpp"
#include <sdk/jobs.hpp>
#include <sdk/dynamics.hpp>
#include <sdk/ambient.hpp>
#include "focus.hpp"

enum class Cue { Shot, Hit, Kill, Alert, Enemy, Damage, Block, Reload, Ready, Clear, Fail, Warden, Lightgun, Foot, Boot, Magnet, TimeIn, TimeOut, Knuckle, Jet, Grapple, Pop, Cash, Servo, Till, Shutter, Count };
enum class Phase { Standby, Battle, Transit, Choice, Won, Lost };
enum Kind { Scout, Tank, Dart, Sniper, Merc, Android, Torpedo, Cargo, Mine, Panel, Fuse, Lock, Rig };
#include "controls.hpp"
#include "black_tide.hpp"
enum Tactic { Pin, Hidden, Left, Right, Overwatch };
struct TransformPart {V pos{},home{},velocity{};float radius=0;};
struct HealthPart {int hp=0,maxHP=0;float hurt=0;};
struct TacticsPart {
    rift::sdk::tactics::Order order;
    rift::sdk::tactics::Behaviour behaviour;
    float patrolDirection=1;
    Tactic tactic=Pin;
    int group=-1;
    bool awake=false,committed=false,line=false;
    float alertAge=0,think=0,stride=0;
    V waypoint{},destination{},avoidance{};
    float stun=0,jam=0,marked=0;
    bool disarmed=false;
    int warrant=-1;
    float recoil=0;
};
struct Drone:rift::sdk::Entity<TransformPart,HealthPart,TacticsPart> {
    rift::sdk::RecoilPose reaction{};
    float seed=0,next=0;
    Kind kind=Scout;
    int slot=0;
    float age=0;
    bool enemy()const{return kind<=Android || kind==Rig;}
};
struct Bolt {V pos,velocity;int dmg;};
struct Spark {V pos,velocity;float life;bool hot;float age=0;};
struct Beam {V start,end;float life;int weapon;};
enum Weapon { Warden, Machine, Prism };
inline string weaponName(int w){return w==Warden?"WARDEN":w==Machine?"MACHINE GUN":"PRISM LASER";}
struct Drop {V pos;int weapon;float life;int rigid=0;Frame frame{};};
struct Fallen {Drone actor;V direction;float age;int puppet=0;};
#include "drive.hpp"
struct Record {
    int index=0,kills=0,hits=0,shots=0,choices=0,credits=0;
    float elapsed=0;
    int carried=0,ammo=0,equipped=0;
    int mag=0,coil=0,nerve=0,brought=0,dead=0,stylePoints=0,bestCombo=0;
};
inline bool writeRecord(const fs::path&file,const Record&p){
    fs::path tmp=file;tmp+=L".tmp";
    std::ofstream f(tmp);
    f<<"BLACKTIDE2 "<<p.index<<" "<<p.kills<<" "<<p.hits<<" "<<p.shots<<" "<<p.choices<<" "<<p.credits<<" "<<p.elapsed<<" "<<p.carried<<" "<<p.ammo<<" "<<p.equipped
     <<" "<<p.mag<<" "<<p.coil<<" "<<p.nerve<<" "<<p.brought<<" "<<p.dead<<" "<<p.stylePoints<<" "<<p.bestCombo<<"\n";
    f.close();
    return f.good() && MoveFileExW(tmp.c_str(),file.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH);
}
inline bool readRecord(const fs::path&file,Record&p){
    Record r;string tag;std::ifstream f(file);
    if(!(f>>tag>>r.index>>r.kills>>r.hits>>r.shots>>r.choices>>r.credits>>r.elapsed>>r.carried>>r.ammo>>r.equipped))return false;
    if(tag=="BLACKTIDE2"){
        if(!(f>>r.mag>>r.coil>>r.nerve>>r.brought>>r.dead>>r.stylePoints>>r.bestCombo))return false;
        if(min({r.mag,r.coil,r.nerve,r.brought,r.dead,r.stylePoints,r.bestCombo})<0||
           max({r.mag,r.coil,r.nerve})>5||r.mag+r.coil+r.nerve>14||r.brought>31||r.dead>31||
           (r.brought&r.dead)||r.stylePoints>50000000||r.bestCombo>5000)return false;
    }else if(tag!="BLACKTIDE1")return false;
    if(r.index<0||r.index>story::count||r.choices<0||r.choices>7||
       r.shots<0||r.hits<0||r.shots<r.hits||r.kills<0||r.credits<0||r.credits>500000||
       r.carried<0||r.carried>2||r.ammo<0||r.ammo>130||r.equipped<0||
       (r.equipped&&r.equipped!=r.carried)||((r.ammo==0)!=(r.carried==0))||
       r.elapsed<0||!std::isfinite(r.elapsed)||r.elapsed>10000000)return false;
    p=r;return true;
}
struct Game:Record,rift::sdk::WorldServices {
    rift::sdk::Options tuning=blacktide::initialOptions;
    blacktide::Arsenal arsenal=blacktide::defaults;
    Drive kit;
    int drill=-1;
    bool wonDrill=false;
    Mode comfort=Mode::Standard;
    int choiceMod=0,voiceSerial=0;
    bool telemetry=false,voicesOn=true;
    Rng random;
    Phase phase=Phase::Standby;
    route::Plan plan;
    std::shared_ptr<const Contract> project;
    bool effects=true;
    int planned=0;
    void regroup(const Drone& lost){
        if(lost.group<0||(lost.kind!=Merc&&lost.kind!=Android))return;
        Drone* move=nullptr;float best=15;
        for(auto& ally:drones){
            if(&ally==&lost||!ally.awake||ally.group!=lost.group||ally.hp<=0||ally.stun>0||
              ally.disarmed||ally.tactic==Overwatch||(ally.kind!=Merc&&ally.kind!=Android))continue;
            float dist=length(ally.pos-lost.pos);
            if(dist<best&&plan.sight(ally.pos,lost.pos)){move=&ally;best=dist;}
        }
        if(!move)return;
        // Cover the vacant firing lane while the rest of the squad holds.
        move->tactic=lost.pos.x<body().x?Left:Right;
        move->committed=false;move->think=0;
        if(move->kind==Merc)say(move->tactic==Left?Line::Flank:Line::FlankR,move->pos,1);
    }
    rift::sdk::Cadence steering;
#include "squad.hpp"
#include "eva.hpp"
#include "interactions.hpp"
#include "life.hpp"
    void openWorld(){
        routes=kinetics::buildRoutes(plan);
        if(effects)physics=kinetics::makeWorld(plan,lowG());
        setStage();
    }
    V waypoint(V here,V to)const{
        V foot=plan.stand(here),goal=plan.stand(to);
        if(routes&&!plan.walk(foot,goal)){
            auto points=routes->path(foot,goal);
            for(auto v=points.rbegin();v!=points.rend();++v){
                V q=plan.stand(*v);
                if(route::range(q,foot)>.21f&&plan.free(q)&&plan.walk(foot,q))return q;
            }
        }
        return plan.guide(foot,goal);
    }
    V lead{},bearing{};
    float remaining=0,guideClock=0,radio=0,arrival=0,door=0,seal=0,entry=1;
    bool entered=false;
    string musicTitle;
    bool secured=false,onSite=false,alarmed=false,jammed=false,squad[3]{};
    int health=100,hull=9,delivered=0,spawned=0,chain=0;
    float sinceShot=2,time=0,delay=0,drawTime=0,cooldown=0,flash=0,damage=0,hit=0,block=0;
    float energy=1,drained=0,pulse=0,stage=0,emit=0,scan=0,feedback=0,guardAge=0;
    bool guarding=false,wasFiring=false,requireRelease=false,dirty=false;
    bool savingFailed=false,practice=false;
    int kindness()const{return int(choices&1)+int((choices>>1)&1);}
    int maxArmor()const{return 100+kindness()*20;}
    int capacity(int w)const{return (w==Prism?90:84)+12*max(0,act()-kindness());}
    float barrel()const{return equipped==Warden?.261f:equipped==Prism?.395f:.499f;}
    vector<Drop> drops;
    vector<Fallen> defeated;
    bool prevGrab=false,prevSwap=false;
    int mission()const{return min(index/5,story::missions-1);}
    int act()const{return mission()/5;}
    int slot()const{return min(index,story::count-1)%5;}
    const story::Mission& chapter()const{return project?project->storyData:story::route[mission()];}
    const story::Scene& scene()const{return chapter().scene[slot()];}
    story::Job job()const{return scene().job;}
    V offset{},escort{};
    Pilot player;
    vector<Drone> drones;
    vector<Bolt> bolts;
    rift::Impacts impacts;
    vector<Spark> sparks;
    vector<Beam> beams;
    struct Event {Cue id;float pan,gain;V at{};bool positioned=false;float level=1;bool blocked=false;};
    unsigned audioEpoch=0;
    vector<Event> sounds;
    float footfall=0;
    Record checkpoint;
    string sequence,notice;
    Game(){restore({});}
    void restore(Record r){
        if(telemetry&&fighting())report();
        ++audioEpoch;
        static_cast<Record&>(*this)=r;
        checkpoint=r;
        kit={};choiceMod=0;selectMod(0);
        random.seed=77119+index*519;
        phase=index==story::count?Phase::Won:Phase::Standby;
        steering={};commandClock={};drift={};for(auto& memory:reports)memory={};
        flankOrders=heldShots=coverOrders=0;clearWorld();life={};items.clear();sheets.clear();handItem=0;
        if(project){auto district=project->district(slot());plan.build(index,&district);}
        else plan.build(index);
        secured=onSite=alarmed=jammed=squad[0]=squad[1]=squad[2]=false;
        footfall=arrival=radio=guideClock=remaining=door=seal=0;
        entered=false;entry=1;
        health=maxArmor();drops.clear();defeated.clear();hull=9+kindness();energy=1;
        delivered=spawned=chain=0;guarding=false;
        stage=scan=feedback=delay=drained=drawTime=damage=hit=flash=cooldown=block=guardAge=0;
        sinceShot=2;offset={};impacts.clear();drones.clear();bolts.clear();sparks.clear();beams.clear();
        sequence.clear();notice.clear();requireRelease=false;
    }
    bool ended()const{return phase==Phase::Lost||phase==Phase::Won;}
    bool fighting()const{return phase==Phase::Battle;}
    bool has(Kind k)const{for(auto &d:drones)if(d.kind==k)return true;return false;}
    int hostiles()const{int n=0;for(auto &d:drones)if(d.enemy())n++;return n;}
    void sound(Cue c){sounds.push_back({c,0,1});}
    void localSound(Cue c,V source,float level=1){
        V v=source-player.head.p;
        float pan=clamp(dot(norm(v),player.head.x),-.93f,.93f);
        float gain=level/(1+.056f*length(v));
        bool blocked=!plan.sight(player.head.p,source);
        sounds.push_back({c,pan,blocked?gain*.38f:gain,source,true,level,blocked});
    }
    void hint(const string &s,float t=1.3f){notice=s;feedback=t;}
    void explode(V p,int count,float speed){
        if(physics&&count>=27)physics->burst(p,Y*1.32f,clamp(count/6,4,16),1);
        for(int i=0;i<count;i++){
            V v=random.jitter()*speed;
            sparks.push_back({p,v+Y*1.3f,random.range(.12f,.82f),i%5!=0});
        }
    }
    int selection()const{
        Frame a=player.vr?player.gun:player.head;
        int i=-1;float best=-100;
        for(int j=0;j<int(drops.size());j++){
            auto &q=drops[j];
            V delta=q.pos-a.p;
            if(length(delta)>5.87f||!plan.sight(player.head.p,q.pos))continue;
            float v=dot(-a.z,norm(delta))+.001f*q.life;
            if(v>best){i=j;best=v;}
        }
        return i;
    }
    void draw(int w){
        equipped=w;sinceShot=2;drawTime=.29f;flash=0;cooldown=.29f;beams.clear();
        sound(Cue::Reload);hint(weaponName(w),.83f);
    }
    void inventory(bool grab,bool swap){
        int i=selection();
        if(grab&&i>=0){
            carried=drops[i].weapon;ammo=capacity(carried);draw(carried);
            if(!kit.quiet&&time>15)say(Line::Loot,player.head.p);
            if(physics&&drops[i].rigid)physics->retire(drops[i].rigid);
            drops.erase(drops.begin()+i);
        }else if((swap||grab)&&carried)draw(equipped?Warden:carried);
    }
    Drone& add(Kind k,V p,int hp,float radius,int id=0){
        float seed=random.range(.01f,6.28f);
        auto& actor=drones.emplace_back();
        actor.get<TransformPart>()={p,p,{},radius};
        actor.get<HealthPart>()={hp,hp,0};
        actor.seed=seed;actor.next=2.25f+id*.49f;actor.kind=k;actor.slot=id;
        return drones.back();
    }
    V alarmPoint()const{return route::point(plan.side*2.98f,18.64f);}
    bool nearAlarm()const{return !alarmed&&!jammed&&route::range(body(),alarmPoint())<1.93f;}
    V body()const{return route::flat(player.head.p)+Y*(plan.sky?offset.y:0.f);}
    V boots(const Drone&d)const{return plan.sky?plan.stand(d.pos):d.pos;}
    string location()const{
        if(!plan.sky||body().z>-20||body().z< -plan.bay)return plan.district;
        const auto &s=plan.sky;
        if(s.slope(body()))return "STAIRS";
        if(s.bridge(body()))return offset.y>1?"SKYBRIDGE":"UNDERPASS";
        if(offset.y>s.h*1.6f)return "ROOFTOP";
        if(s.footprint(body()))return string(s.u(body())>0?"A  /  ":"B  /  ")+(offset.y>1?"UPPER":"LOBBY");
        return "STREET";
    }
    V destination()const{
        if(secured)return plan.exit;
        if(job()==story::Siege){
            for(auto &d:drones)if(d.kind==Fuse)return d.slot==1?plan.middle:d.slot==0?route::point(-.43f*plan.side,plan.approach==2?13.6f:10.17f):V{d.pos.x,0,d.pos.z+3.07f};
        }
        if(onSite&&(job()==story::Hunt||job()==story::Scan||job()==story::Trace||job()==story::Code))
            return plan.terminal;
        return onSite?route::point(0,plan.bay+4.32f):plan.terminal;
    }
    bool stationJob()const{return job()==story::Trace||job()==story::Code||job()==story::Scan;}
    bool inRange()const{return route::range(body(),plan.terminal)<5.52f;}
    string actionText()const{
        if(secured)return slot()==4?"EXTRACT":"REACH GATE";
        if(job()==story::Siege)return "FUSE";
        if(!onSite){
            V here=body();
            if(plan.sky&&fabsf(lead.y-here.y)>.17f)return lead.y>here.y?"UPSTAIRS":"DOWNSTAIRS";
            float climb=plan.sky?0:plan.ground(here+bearing*1.5f)-plan.ground(here);
            if(fabsf(climb)>.31f&&route::range(lead,here)>1.4f)return climb>0?"ASCEND":"DESCEND";
            return "ADVANCE";
        }
        if(stationJob())return inRange()?"LINK":"GET CLOSER";
        if(job()==story::Hunt)return "CAPTURE";
        return job()==story::Convoy?"ESCORT":job()==story::Salvo?"INTERCEPT":"TARGET";
    }
    void guide(){
        V goal=destination();
        lead=plan.guide(body(),goal,&remaining);
        if(remaining>500){lead=goal;remaining=route::range(body(),goal);}
        bearing=norm(route::flat(lead-body()));
        guideClock=.095f;
    }
    void makePanels(){
        bool one=job()==story::Scan;
        for(int i=0;i<(one?1:3);i++)add(Panel,{one?0.f:2.69f*(i-1),1.91f,-plan.bay-13.23f},1,.77f,i);
    }
    int totalIncoming()const{return job()==story::Convoy?12+act()*2:11+act();}
    float cadence()const{return job()==story::Convoy?1.16f-act()*.085f:.99f-act()*.065f;}
    float crossing()const{return totalIncoming()*cadence()+4.3f;}
    V shuttle(float at)const{
        float u=sat(at/crossing());return {plan.side*(u*8.12f-4.06f),1.87f+.43f*sinf(u*6.28f),-plan.bay-9.5f};
    }
    V boss()const{return {2.12f*sinf(stage*.48f),2.55f+.52f*sinf(stage*1.28f),-plan.bay-11.38f+.63f*cosf(stage*.83f)};}
    void spawn(){
        ++audioEpoch;openWorld();openShops();
        phase=Phase::Battle;stage=emit=scan=feedback=0;spawned=chain=0;
        drones.clear();bolts.clear();sequence.clear();sound(Cue::Ready);
        // Every infantryman is present from entry. A call for help wakes
        // the existing squad and never creates a soldier behind the player.
        auto post=[&](Kind k,V pos,Tactic tactic,int group){
            pos=plan.nearest(pos);pos.y=plan.ground(pos)+(k==Merc?1.24f:k==Android?1.37f:plan.covered(pos)?2.47f:3.09f);
            int power=k==Merc?14:k==Android?23:k==Tank?24:k==Sniper?11:10;
            Drone& d=add(k,pos,power+act()*2,k==Merc?.405f:k==Android?.48f:k==Tank?.73f:.54f);
            d.tactic=tactic;d.group=group;d.next=1.86f+.26f*d.seed;
            d.waypoint=pos;d.destination=pos;
        };
        float s=plan.side;
        post(Merc,plan.postA,Hidden,0);
        post(Android,plan.postB,s>0?Right:Left,0);
        post(index%4==1?Sniper:Scout,route::point(-.51f*s,11.4f),Pin,0);
        post(Merc,plan.leftHide,s>0?Left:Right,1);
        if(plan.sky){
            auto &t=plan.sky;
            post(Merc,t.window,Overwatch,1);
            post(Merc,t.roof,Overwatch,1);
            post(Merc,t.watch,Overwatch,1);
            post(Android,t.at(6.81f,8.91f),s>0?Left:Right,1);
            post(Merc,t.at(-5.38f,5.32f,2*t.h),Hidden,2);
            post(Android,t.at(-7.58f,8.95f),Hidden,2);
        }else{
            post(index%3?Merc:Android,plan.middle,s>0?Right:Left,1);
            post(index%4==2?Sniper:Merc,plan.rightHide,Hidden,1);
            if(index%3==1)post(Merc,route::point(s*6.13f,22.28f),s>0?Right:Left,1);
        }
        post(Merc,plan.anchor,Hidden,2);
        if(index>0)post(index%3?Android:Merc,route::point(4.32f*s,plan.bay+8.13f),s>0?Right:Left,2);
        if(job()==story::Hunt||job()==story::Siege||job()==story::Duel)
            post(index%2?Tank:Scout,route::point(-1.33f*s,plan.bay+10.03f),Pin,2);
        if(job()==story::Code){
            for(int i=0;i<4+act();i++){
                char c=char('1'+int(random.unit()*3));if(!sequence.empty()&&sequence.back()==c)c=char('1'+(c-'0')%3);
                sequence+=c;
            }
        }
        if(job()==story::Siege){
            add(Fuse,{-2.31f*s,2.12f,plan.approach==2?-14.03f:-12.26f},17+act()*3,.575f,0);
            add(Fuse,plan.fuse,17+act()*3,.575f,1);
            add(Fuse,{-2.49f*s,2.38f,-plan.bay-12.52f},17+act()*3,.575f,2);
        }
        if(job()==story::Duel){
            add(Rig,boss(),(index==74?194:109)+act()*13,1.01f);
            for(int i:{-1,1})add(Lock,boss()+V{1.65f*i,.2f,.32f},23+act()*3,.50f,i);
        }
        enlist();guide();
    }
    Record nextRecord()const{
        Record next=*this;next.index++;next.credits+=500;
        if(next.index==story::count&&!(choices&4))next.credits+=80000;
        return next;
    }
    void complete(){
        restore(nextRecord());dirty=true;requireRelease=true;delay=.31f;
    }
    // Both sections draw the same seven metre passage in their own local
    // coordinates. Rebase while the shutters hide the two different streets.
    // Keep the tracked space, velocity input and weapon state continuous.
    void advance(){
        V at=offset+Z*(plan.gate+10.f);
        int armor=health;
        float charge=energy,heat=cooldown,vent=drained,boots=footfall,deflect=guardAge;
        bool blockHeld=guarding,release=requireRelease;
        auto previousDrift=drift;
        float height=kit.lift;
        restore(nextRecord());offset=at;spawn();
        if(orbital()){drift=previousDrift;drift.release();kit.lift=height;}
        footfall=boots;health=min(maxArmor(),armor+39);
        energy=charge;cooldown=heat;drained=vent;guardAge=deflect;guarding=blockHeld;
        dirty=true;radio=6.3f;entry=0;requireRelease=release;
        plan.shutters(entry,0);
        hint("CHECKPOINT   /   "+string(plan.district),1.48f);
    }
    void secure(){
        if(secured)return;
        if(kit.mark>=0)say(Line::Escape,player.head.p,3);
        else if(slot()!=4)react(Line::Transfer,1);
        else if(!kit.quiet)say(Line::Relief,player.head.p);
        secured=true;sound(Cue::Clear);hint("GATE RELEASED",1.44f);
        health=min(maxArmor(),health+16);guide();
    }
    void extract(){
        bolts.clear();drones.clear();drops.clear();defeated.clear();beams.clear();
        sound(Cue::Clear);delay=.49f;guarding=false;requireRelease=true;
        if(project){phase=Phase::Won;credits+=500;return;}
        phase=Phase::Transit;
        if((index+1)%25==0){
            phase=Phase::Choice;delay=.19f;
            for(int i=0;i<2;i++)add(Panel,{player.head.p.x+(i?1.159f:-1.159f),1.86f,-plan.gate+.87f},1,.78f,i);
        }
    }
    void damagePlayer(int amount){
        if(nerve>=4&&!kit.rescue&&amount>=health){
            kit.rescue=true;kit.slow=2.6f;health=9;sound(Cue::TimeIn);hint("LAST CHANCE");return;
        }
        kit.impacts++;health=max(0,health-amount);sound(Cue::Damage);damage=.38f;pulse=1;
    }
    bool cameraBlocked()const{return player.vr&&fighting()&&((orbital()?insideStationWall(player.head.p):!kit.flight&&!plan.free(body(),.06f))||!plan.lens(player.head.p));}
#include "abilities.hpp"
#include "range.hpp"
    bool vulnerable(const Drone&d)const{return d.kind!=Rig||!has(Lock);}
    int aimed(float& dist,bool* crit=nullptr)const{return aimedFrom(player,dist,crit);}
    int aimedFrom(const Pilot& pose,float &dist,bool *crit=nullptr)const{
        Frame aim=pose.vr?pose.gun:pose.head;
        V dir=-aim.z;dist=plan.ray(aim.p,dir);int best=-1;
        if(pose.vr&&!plan.sight(pose.head.p,aim.p)){dist=0;return -1;}
        for(int i=0;i<int(drones.size());i++){
            auto &d=drones[i];
            auto sphere=[&](V center,float radius,int mode){
                V delta=center-aim.p;float along=dot(delta,dir);
                float off=max(0.f,dot(delta,delta)-along*along),rr=radius*radius;
                if(along<=0||off>rr)return;
                float t=max(.001f,along-sqrtf(rr-off));
                if(t>=dist)return;
                best=i;dist=t;if(crit)*crit=mode==2||(mode==0&&off<rr*.14f);
            };
            if(d.kind==Merc||d.kind==Android){
                sphere(d.pos,d.radius,1);
                sphere(d.pos+Y*(d.kind==Merc?.48f:.57f),d.kind==Merc?.235f:.255f,2);
                sphere(d.pos-Y*.47f,.32f,1);
                sphere({d.pos.x,plan.ground(d.pos)+.34f,d.pos.z},.29f,1);
            }else sphere(d.pos,d.radius,0);
        }
        return best;
    }
    void choose(int slotId){
        if(slotId==0)choices|=1<<act();
        else if(act()!=2)credits+=5000;
        complete();sound(Cue::Clear);
    }
    void shoot(bool tapped){
        Frame aim=player.vr?player.gun:player.head;
        bool crit=false;float dist;int target=aimed(dist,&crit);
        bool panel=target>=0&&drones[target].kind==Panel;
        if(panel&&!tapped)return;
        if(phase==Phase::Choice){
            if(panel)choose(drones[target].slot);
            else hint("AIM AT A CHOICE");
            return;
        }
        if(panel&&!inRange()){hint("MOVE CLOSER TO LINK");return;}
        if(panel&&job()==story::Scan)return;
        int w=equipped;
        if(!panel&&dist<.015f)return;
        int relay=relayHit(aim.p,-aim.z,dist);
        if(relay>=0){target=-1;dist=length(kit.relays[relay].p-aim.p);}
        int prop=panel?-1:itemHit(aim.p,-aim.z,dist);
        if(prop>=0){relay=-1;target=-1;}
        if(physics&&w!=Prism&&!panel&&plan.sight(player.head.p,player.gun.p))
            physics->burst(player.gun.pt({.04f,.041f,-.11f}),player.gun.x*1.82f+Y*1.12f+player.gun.z*.28f,1,0);
        auto& gun=arsenal.guns[w];
        gunNoise(aim.p);shots++;sinceShot=0;cooldown=panel?.16f:gun.interval;
        flash=gun.flash;pulse=gun.pulse;
        if(w!=Prism||ammo%4==0)localSound(w==Warden?Cue::Warden:w==Machine?Cue::Shot:Cue::Lightgun,muzzle());
        V impact=aim.p-aim.z*dist;
        if(w==Prism)beams.clear();
        beams.push_back({player.gun.pt({0,.027f,-barrel()}),impact,w==Prism?.072f:.052f,w});
        if(w!=Warden&&!panel&&--ammo<=0){
            carried=equipped=Warden;drawTime=cooldown=.24f;hint("WARDEN   AUTO DRAW");
        }
        for(auto& sheet:sheets)for(auto& node:sheet.nodes){
            float along=dot(node.p-aim.p,-aim.z);
            if(along>0&&along<=dist&&length(node.p-aim.p+aim.z*along)<.115f){
                sheet.impulse(node.p,-aim.z*3.81f,.38f);break;
            }
        }
        if(prop>=0){breakItem(prop,impact,-aim.z);return;}
        if(relay>=0){activateRelay(relay);return;}
        if(w==Warden&&!panel&&(target<0||drones[target].enemy())){
            float wall=plan.ray(aim.p,-aim.z,37);
            if(wall<37&&wall>.8f){
                if(int(kit.rounds.size())>=4+min(2,mag))kit.rounds.erase(kit.rounds.begin());
                kit.rounds.push_back({aim.p-aim.z*(wall-.043f),24});
            }
        }
        if(target<0){
            if(dist<89&&dist>.02f){
                V color=w==Prism?V{.1f,2.5f,4}:V{3.8f,.82f,.12f};
                impacts.add(impact,plan.impactNormal(aim.p,-aim.z,dist),
                            w==Prism?.126f:w==Warden?.098f:.072f,color);
                explode(impact,4,1.7f);
            }
            return;
        }
        auto &d=drones[target];
        if(d.kind==Panel){
            if(job()==story::Code){
                if(sequence.at(chain)==char('1'+d.slot)){
                    chain++;sound(Cue::Hit);pulse=.52f;
                    if(chain==int(sequence.size())){
                        secure();std::erase_if(drones,[](const Drone&u){return u.kind==Panel;});
                    }
                }else{chain=0;hint("WRONG DIGIT   TRY AGAIN");sound(Cue::Alert);}
            }else if(story::beacon(index,d.slot)==scene().key){
                secure();std::erase_if(drones,[](const Drone&u){return u.kind==Panel;});
            }else{hint("DECOY   READ THE CLUE");sound(Cue::Alert);}
            return;
        }
        if(d.kind==Fuse)guideClock=0;
        if(!vulnerable(d)){hint("BREAK BOTH SIDE LOCKS");sound(Cue::Block);return;}
        hits++;
        int power=w==Warden?(crit?8:3):w==Prism?(crit?3:2):(crit?3:1);
        if(crit&&d.enemy())charge(.10f);
        harm(target,power,kit.lift>.35f||kit.flight?Trick::Air:crit?Trick::Head:Trick::Lead,impact);
    }

    void launch(Drone &d,V from,V aim,int power,float speed){
        V normal=norm(aim-from);
        bolts.push_back({from,normal*speed,power});
        if(d.kind==Merc || d.kind==Rig || d.kind==Tank){
            V off=d.kind==Merc?normal*.19f:X*.095f;
            for(int s:{-1,1})bolts.push_back({from, norm(normal+off*float(s)+X*(s*.05f))*speed,power/2});
        }
        gunNoise(from);localSound(Cue::Enemy,from);
    }
    void deployIncoming(){
        bool protect=job()==story::Convoy;
        bool safe=!protect&&(spawned+index)%5==1;
        int lane=((spawned*3+index)%5)-2;
        V p={lane*2.02f,random.range(3.03f,4.31f),-plan.bay-14.91f};
        float flight=protect?3.95f:3.87f-act()*.22f;
        V dest=protect?shuttle(stage+flight):player.head.p-Y*.14f;
        if(safe)dest.y+=.28f;
        Drone&d=add(protect?Torpedo:safe?Cargo:Mine,p,protect?4:3,protect?.41f:.44f,spawned);
        d.velocity=(dest-p)/flight;d.next=flight;spawned++;
        emit=cadence();
    }
    void wake(Drone&d){
        if(d.awake)return;
        if(d.warrant>=0)say(warrants[d.warrant].intro,d.pos,3);
        else if(d.kind==Android)say((index%2)?Line::Droid:Line::Droid2,d.pos);
        else if(d.kind==Merc){
            Line alert=d.tactic==Overwatch?Line::Sniper:d.tactic==Left?Line::Flank:d.tactic==Right?Line::FlankR:
                (index%3==0?Line::Spot:index%3==1?Line::Spot2:Line::Spot3);
            say(alert,d.pos);
        }
        d.awake=true;d.alertAge=0;d.think=0;d.next=max(1.43f,d.next);
        if(d.group>=0)squad[d.group]=true;
    }
    // A flanker picks a point on its assigned side of Finch's advance.
    // Once around the shoulder it commits to an intercept, instead of
    // orbiting when Finch turns to face the threat.
    void decide(Drone&d,float dist,bool sees){
        if(drill>=0||!coordinated(d,sees,dist))planAction(d,dist,sees);
        float hz=dist>18&&tuning.distantHz>0?tuning.distantHz:tuning.decisionHz;
        if(hz>0)d.think=1.f/hz;
    }
    void planAction(Drone&d,float dist,bool sees){
        float flank=d.tactic==Left?-1.f:d.tactic==Right?1.f:0.f;
        V next=d.home;
        if(plan.sky){
            V here=boots(d);
            if(d.tactic==Overwatch){
                // Keep this sight line. The same AI can see sideways through
                // an opening and look down into the street below the bridge.
                d.destination=d.waypoint=plan.stand(d.home);d.think=.18f;return;
            }
            V to=body();
            bool level=fabsf(here.y-to.y)<.54f;
            // Keep climbing while shooting. A clear shot over a balustrade
            // shouldn't make the first soldier park in the middle of a flight.
            if(d.disarmed&&d.warrant<0&&dist>1.86f&&dist<8.f){
                V away=here+norm(route::flat(here-body()))*2.1f;
                if(plan.free(away)&&plan.walk(here,away))to=away;
            }
            if(!d.disarmed&&sees&&dist<(d.kind==Android?2.1f:4.67f)&&(!plan.sky.slope(here)||level))to=here;
            else if(flank&&level&&dist>5.12f&&dist<12){
                V shoulder=to+V{2.8f*flank,0,.85f};
                if(plan.free(shoulder)&&plan.walk(to,shoulder))to=shoulder;
            }
            d.destination=to;d.waypoint=waypoint(here,to);
            d.think=.23f+.009f*d.seed;
            return;
        }
        if(d.disarmed){d.waypoint=waypoint(d.pos,body());d.think=.22f;return;}
        if(flank){
            if(!d.committed&&(dist<1.93f||d.pos.z>body().z+.67f)){
                d.committed=true;d.think=.16f;
            }
            if(!d.committed){
                float width=body().z< -20.4f&&body().z> -plan.bay?5.23f:2.96f;
                next=body()+V{flank*width,0,1.56f};
                next.z=min(2.05f,next.z);
                next.x=clamp(next.x,-8.33f,8.33f);
                if(!plan.free(next,.38f))next=plan.nearest(next);
                if(dist>14.f||route::range(d.pos,next)<.39f){next=body();if(dist<7)d.committed=true;}
            }else next=dist<(d.kind==Android?2.19f:3.33f)&&sees?d.pos:body();
        }else{
            // Return to hard cover after firing, emerge from the free side,
            // then abandon the post if the player passes or flushes it.
            bool passed=body().z<d.home.z+.53f;
            if(passed||dist<3.7f||d.alertAge>10.f)d.committed=true;
            if(d.committed)next=sees&&dist<5.f?d.pos:body();
            else if(d.next>2.68f&&d.alertAge>2.37f)next=d.home;
            else{
                float inward=d.home.x>0?-1.f:1.f;
                for(float dir:{inward,-inward}){
                    V p=d.home+X*(dir*1.57f)+Z*.21f;
                    if(plan.free(p,.38f)&&plan.sight(p,player.head.p)){next=p;break;}
                }
                if(route::range(next,d.home)<.12f&&!sees)next=body();
            }
        }
        d.destination=plan.nearest(next);
        d.waypoint=waypoint(d.pos,d.destination);
        d.think=.24f+.015f*d.seed;
    }
    void animateEnemies(float dt){
        const bool protect=job()==story::Convoy;
        if(onSite&&!secured&&(protect||job()==story::Salvo)){
            escort=shuttle(stage);
            if(emit<=0&&spawned<totalIncoming())deployIncoming();
        }
        if(drill<0)updateOrders(dt);
        // Decisions see one immutable snapshot. Each worker writes only
        // to its own copy. Spawning, steering, aim and damage stay ordered.
        struct Intent{size_t id;Drone npc;};
        vector<Intent> due;
        for(size_t i=0;i<drones.size();i++){
            auto& d=drones[i];
            if(d.awake&&d.stun<=0&&d.think<=dt&&(d.kind==Merc||d.kind==Android))due.push_back({i,d});
        }
        rift::jobs().run(due.size(),[&](size_t i){
            Drone& d=due[i].npc;
            float dist=plan.sky||kit.lift>.1f?length(d.pos-player.head.p):route::range(d.pos,body());
            bool visible=dist<21&&plan.sight(d.pos+Y*.14f,player.head.p);
            decide(d,dist,visible&&!(kit.blackout>0&&d.kind==Merc&&dist>4));
        });
        for(auto& job:due){drones[job.id]=job.npc;planned++;}
        if(steering.due(dt,tuning.steerHz)){
            vector<size_t> ids;
            for(size_t i=0;i<drones.size();i++){
                Drone &d=drones[i];d.avoidance={};
                if(d.awake&&!d.stun&&(d.kind==Merc||d.kind==Android)&&d.tactic!=Overwatch)ids.push_back(i);
            }
            while(ids.size()>1){
                float deck=plan.ground(drones[ids.front()].pos);
                vector<size_t> floor;vector<kinetics::Walker> people;
                std::erase_if(ids,[&](size_t i){
                    auto& d=drones[i];if(fabsf(plan.ground(d.pos)-deck)>.77f)return false;
                    V v=route::flat(d.waypoint-d.pos);
                    floor.push_back(i);people.push_back({d.pos,d.velocity,norm(v)*min(2.f,length(v)*7),{}});
                    return true;
                });
                if(floor.size()<2)continue;
                kinetics::avoid(people);
                for(size_t i=0;i<floor.size();i++){
                    V delta=people[i].result-people[i].preferred;
                    drones[floor[i]].avoidance=delta*min(.84f,.95f/max(.01f,length(delta)));
                }
            }
        }
        for(auto &d:drones){
            d.reaction.advance(dt);d.hurt=max(0.f,d.hurt-dt);d.age+=dt;
            float a=d.age*(.74f+.062f*act())+d.seed;
            if(d.kind==Panel){
                if(job()==story::Scan)d.pos=d.home+V{1.39f*sinf(a*.64f),.53f*cosf(a),0};
                continue;
            }
            if(d.kind==Fuse){d.pos=d.home+V{0,.19f*sinf(a),0};continue;}
            if(d.kind==Lock){
                d.pos=boss()+V{1.65f*d.slot,.2f+.37f*sinf(a*2),.32f};continue;
            }
            if(!d.enemy()){
                d.pos+=d.velocity*dt;
                if(d.kind==Cargo){
                    if(d.age>=d.next){health=min(maxArmor(),health+7);d.hp=0;delivered++;}
                }else if(protect&&d.age>=d.next){
                    hull=max(0,hull-1);d.hp=0;explode(d.pos,28,3.f);sound(Cue::Damage);
                }else if(!protect){
                    V delta=d.pos-player.head.p;delta.y+=.14f;
                    if(length(delta)<(guarding?1.3f:.57f)){
                        d.hp=0;
                        if(guarding){block=.23f;sound(Cue::Block);pulse=.5f;}
                        else damagePlayer(18);
                    }
                }
                if(d.age>d.next+.68f)d.hp=0;
                continue;
            }
            d.recoil=max(0.f,d.recoil-dt);
            d.marked=max(0.f,d.marked-dt);d.jam=max(0.f,d.jam-dt);
            if(d.stun>0){
                d.behaviour.update(dt,true,false,false,false);
                d.next=max(.88f,d.next);
                d.stun=max(0.f,d.stun-dt);d.line=false;d.velocity={};continue;
            }
            float dist=plan.sky||kit.lift>.1f?length(d.pos-player.head.p):route::range(d.pos,body());
            bool sees=dist<21&&plan.sight(d.pos+Y*.14f,player.head.p);
            bool foot=d.kind==Merc||d.kind==Android;
            if(kit.blackout>0&&d.kind==Merc&&dist>4.f)sees=false;
            if(d.kind==Rig)d.pos=boss();
            if(!d.awake){
                bool signal=d.group>=0&&squad[d.group];
                bool proximity=dist<(d.tactic==Hidden?5.75f:7.46f);
                if(d.hurt>0||proximity||(sees&&dist<14.f)||(signal&&dist<18.1f)||(sinceShot<.13f&&dist<10.4f))
                    wake(d);
                if(!d.awake){
                    // Patrol only between reachable endpoints. An actual sighting
                    // interrupts before this step, so a guard never walks past Finch.
                    bool patrol=foot&&drill<0&&!plan.sky&&d.tactic!=Hidden&&d.tactic!=Overwatch;
                    d.behaviour.update(dt,false,false,false,patrol);
                    if(d.behaviour.current==rift::sdk::tactics::Activity::patrol){
                        V before=d.pos;
                        V end=d.home+X*(d.patrolDirection*1.18f);
                        if(!plan.walk(d.home,end)||!plan.free(end)||route::range(end,before)<.08f){
                            d.patrolDirection=-d.patrolDirection;d.velocity={};
                        }else{
                            d.pos=plan.move(before,norm(route::flat(end-before))*(.62f*dt));
                            d.velocity=route::flat(d.pos-before)/max(.0001f,dt);
                        }
                    }
                    if(foot)d.pos.y=plan.ground(d.pos)+(d.kind==Merc?1.01f:1.37f);
                    continue;
                }
            }
            d.alertAge+=dt;d.think-=dt;
            if(foot){
                if(d.think<=0)decide(d,dist,sees);
                float travel=route::range(d.waypoint,d.pos);
                V delta=norm(route::flat(d.waypoint-d.pos));
                float speed=d.kind==Merc?1.97f:1.74f;
                if(d.warrant==3)speed*=1.52f;
                if(d.tactic!=Hidden&&!d.committed)speed+=.39f;
                if(d.next<.62f&&sees)speed*=.27f;
                if(dist<1.21f&&d.tactic!=Overwatch){delta=norm(route::flat(d.pos-body()));travel=.24f;}
                // Low cost local separation in addition to the static graph.
                V push=d.avoidance;
                for(auto &other:drones)if(&other!=&d&&(other.kind==Merc||other.kind==Android)){
                    if(plan.sky&&fabsf(other.pos.y-d.pos.y)>1.35f)continue;
                    V away=route::flat(d.pos-other.pos);
                    float len=length(away);
                    if(len<.74f)push+=norm(away)*((.74f-len)*3.51f);
                }
                V prev=d.pos;
                V base=boots(d);
                d.pos=plan.move(base,delta*min(travel,speed*dt)+push*dt);
                d.velocity=route::flat(d.pos-prev)/max(.0001f,dt);
                int lastStep=int(2*d.stride);
                d.stride+=length(d.pos-base)*.723f;
                if(dist<9.31f&&int(2*d.stride)!=lastStep)localSound(Cue::Boot,d.pos,.86f);
                float y=d.kind==Merc?(d.next>2.68f&&!d.committed?1.005f:1.24f):1.37f;
                if(d.tactic==Overwatch)y=d.next>2.82f&&d.alertAge>1.14f?.88f:1.24f;
                d.pos.y=plan.ground(d.pos)+std::lerp(prev.y-plan.ground(prev),y,sat(dt*8));
            }else if(d.kind!=Rig){
                V patrol=d.home+V{.93f*sinf(a*1.28f),.39f*sinf(a*1.85f),.64f*cosf(a*1.33f)};
                if(plan.sight(d.home,patrol)&&plan.free(route::flat(patrol),.24f))d.pos=lerp(d.pos,patrol,sat(dt*3.8f));
            }
            V from=d.pos+Y*(foot?.15f:0);
            bool clear=dist<18.52f&&plan.sight(from,player.head.p-Y*.16f);
            if(d.jam>0||(d.disarmed&&dist>2.25f)||(kit.blackout>0&&d.kind==Merc&&dist>4.f))clear=false;
            if(clear&&dist<14)kit.combat=2.31f;
            d.line=clear;
            bool plannedAttack=foot&&drill<0;
            if(plannedAttack)d.behaviour.update(dt,false,clear,true,false);
            if(!clear){d.next=max(.88f,d.next-dt);continue;}
            float old=d.next;d.next=max(0.f,d.next-dt);
            bool signal=plannedAttack?(old>.76f&&d.behaviour.windup(d.next,.76f)):old>.76f&&d.next<=.76f;
            if(signal)localSound(Cue::Alert,from);
            if(!d.next){
                bool close=(d.kind==Android||d.disarmed)&&dist<3;
                V aim=player.head.p-Y*.16f;
                if(foot&&drill<0&&blockedByAlly(d,from,aim)){
                    ++heldShots;d.next=.27f;d.think=0;continue;
                }
                int power=d.kind==Sniper?17:d.kind==Rig?13:close?13:d.kind==Merc?7:9;
                if(d.warrant==1||d.warrant==4)power+=4;
                d.behaviour.fired();
                d.recoil=.21f;
                launch(d,from,aim,power,d.kind==Sniper||d.warrant==1?10.2f:5.28f+act()*.49f);
                if(d.warrant==4)launch(d,from,aim+X*.52f,power,6.72f);
                if(d.kind==Merc&&!d.disarmed&&d.alertAge>6.f&&d.next==0&&!kit.quiet){
                    int line=int(d.seed*8+d.alertAge)%4;
                    say(line==0?Line::Reload:line==1?Line::Burst:line==2?Line::Rush:Line::Run,d.pos);
                }
                d.next=d.kind==Rig?2.27f:close?2.74f:random.range(3.38f,4.54f)-act()*.18f;
            }
        }
        std::erase_if(drones,[](const Drone&d){return d.hp<=0;});
    }
    void resolve(float dt){
        for(auto &b:bolts){
            V to=b.pos+b.velocity*dt;
            if(!plan.sight(b.pos,to)){
                V direction=norm(b.velocity);
                float limit=length(to-b.pos)+.01f;
                float distance=plan.ray(b.pos,direction,limit);
                if(distance<limit)impacts.add(b.pos+direction*distance,
                    plan.impactNormal(b.pos,direction,distance),.085f,{3,.23f,.06f});
                explode(b.pos,4,1.24f);b.dmg=0;continue;
            }
            float hitRange=length(to-b.pos);V shotDirection=norm(b.velocity);
            int blocker=itemHit(b.pos,shotDirection,hitRange);
            if(blocker>=0){
                breakItem(blocker,b.pos+shotDirection*hitRange,shotDirection,true);
                b.dmg=0;continue;
            }
            b.pos=to;V delta=b.pos-player.head.p;
            delta.y+=.18f;delta.y*=.72f;
            if(length(delta)<(guarding?1.19f:.38f)&&plan.sight(b.pos,player.head.p)){
                if(guarding){
                    sound(Cue::Block);block=.24f;explode(b.pos,12,2.f);pulse=.35f;
                    if(guardAge<(coil>=2?.315f:.215f)&&!kit.catchPower){
                        kit.catchPower=float(b.dmg);kit.catchLife=3.25f;kit.parries++;charge(.20f);react(Line::Shield);
                        trick(Trick::Parry,"CAUGHT",60);pulse=.77f;
                    }
                    if(guardAge<.42f){energy=min(1.f,energy+.11f);health=min(maxArmor(),health+2);}
                }else damagePlayer(b.dmg);
                b.dmg=0;
            }
        }
        std::erase_if(bolts,[&](const Bolt &b){return b.dmg<=0||length(b.pos-player.head.p)>26;});
        if(!health || !hull){phase=Phase::Lost;delay=1.35f;bolts.clear();sound(Cue::Fail);return;}
        if(drill>=0){grade();return;}
        if(secured){
            if(slot()==4){
                if(body().z<=-plan.gate+1.66f&&fabsf(body().x)<1.63f)extract();
            }else{
                float depth=-body().z-plan.gate;
                door=sat(door+dt*1.9f);
                if(depth>1.43f)entered=true;
                if(entered)seal=sat(seal+dt*2.25f);
                plan.shutters(entry,min(door,1-seal));
                if(depth>=3.68f&&seal>=1)advance();
            }
            return;
        }
        if(!jammed&&!alarmed&&body().z< -21.1f){
            alarmed=true;squad[1]=true;hint("ALARM   /   SQUAD ALERTED");sound(Cue::Alert);
            for(auto &d:drones)if(d.group==1)wake(d);
        }
        if(!onSite&&body().z<=-plan.bay-2.47f){
            onSite=true;stage=0;emit=1.f;guideClock=0;
            if(stationJob())makePanels();
            if(job()==story::Convoy)escort=shuttle(0);
            sound(Cue::Ready);
        }
        if(!onSite)return;
        if(job()==story::Hunt){
            if(route::range(body(),plan.terminal)<2.13f)scan=min(2.6f,scan+dt);
            else scan=max(0.f,scan-dt*.48f);
            if(scan>=2.6f)secure();
        }else if(job()==story::Scan&&has(Panel)){
            float t;int q=aimed(t);
            scan=clamp(scan+(q>=0&&drones[q].kind==Panel&&inRange()?dt:-dt*.23f),0.f,5.2f);
            if(scan>=5.2f)secure();
        }else if(job()==story::Duel){
            if(!has(Rig))secure();
        }else if(job()==story::Siege){
            if(!has(Fuse))secure();
        }else if(job()==story::Convoy||job()==story::Salvo){
            if(spawned==totalIncoming()&&!has(Mine)&&!has(Cargo)&&!has(Torpedo)&&stage>=crossing()-.8f)secure();
        }
        if(secured)std::erase_if(drones,[](const Drone&d){return d.kind==Panel;});
    }
    void runSteps(rift::sdk::Steps steps,const Pilot& input){
        using StageId=rift::sdk::Phase;
        rift::Jobs::Group stepWork;
        bool active=true,grab=false,swap=false,tapped=false;
        auto locate=[&](){
            V feet=input.head.p+offset;feet.y=offset.y;
            if(!kit.flight&&(!plan.sky||plan.sky.supports(feet)))offset.y=plan.ground(feet);
            player=input;placeHands();
        };
        rift::sdk::simulate(steps,[&]{return pace();},[&](StageId id,const rift::sdk::Tick& tick){
            float dt=tick.seconds,world=tick.worldSeconds;
            auto dec=[&](float &v){v=max(0.f,v-dt);};
            if(!active&&id!=StageId::prepare&&id!=StageId::join)return;
            switch(id){
            case StageId::prepare:{
                active=true;
                impacts.advance(world);
                time+=world;sinceShot=min(2.f,sinceShot+world);
                tickKit(dt,world);
                break;
            }
            case StageId::physics:{
                if(physics)rift::jobs().fork(stepWork,[sim=physics,world]{sim->step(world);});
                break;
            }
            case StageId::bookkeeping:{
                dec(cooldown);dec(flash);dec(damage);dec(hit);dec(block);dec(delay);dec(drained);dec(feedback);emit=max(0.f,emit-world);
                tapped=input.fire&&!wasFiring&&input.tracked;
                wasFiring=input.fire;dec(drawTime);
                grab=input.grab&&!prevGrab;swap=input.swap&&!prevSwap;
                prevGrab=input.grab;prevSwap=input.swap;
                if(drill>=0&&(grab||swap||(phase==Phase::Lost&&!delay&&tapped))){
                    stepWork.join();
                    beginDrill(swap?(drill+1)%6:drill);
                    player=input;placeHands();active=false;return;
                }
                for(auto&f:defeated)f.age+=world;
                std::erase_if(defeated,[](const Fallen&f){return f.age>2.34f;});
                for(auto&d:drops)d.life-=dt;
                if(!input.fire)requireRelease=false;
                dec(radio);dec(arrival);dec(guideClock);
                locate();
                break;
            }
            case StageId::join:
                // No queries, impulses or replacement until the worker has finished.
                stepWork.join();
                break;
            case StageId::controls:{
                advanceStage(world);
                std::erase_if(drops,[](const Drop&d){return d.life<=0;});
                if(cameraBlocked()){active=false;return;}
                if(fighting()&&input.tracked){controls(input,dt);locate();}
                if(fighting()&&input.tracked){
                    V forward=norm(route::flat(-input.head.z));
                    if(length(forward)<.8f)forward=-Z;
                    V move=forward*input.advance+cross(forward,Y)*input.strafe;
                    move=move/max(1.f,length(move));
                    V before=body();
                    if(orbital()&&drift.held())move={};
                    if(kit.dash>0)move=kit.surge*(comfort==Mode::Comfort?1.68f:comfort==Mode::Extreme?4.88f:3.53f);
                    V after=kit.flight?before:plan.move(before,move*(dt*arsenal.walk));
                    if(orbital()&&kit.lift>.005f){
                        V proposed=route::flat(after)+Y*origin().y;
                        if(!fitsFlight(proposed,input.head.p.y))after=before;
                    }else if(kit.lift>.01f&&!roomAt(after,kit.lift))after=before;
                    if(slot()!=4){
                        if(door<.76f&&before.z>=-plan.gate+.32f)after.z=max(after.z,-plan.gate+.32f);
                        if(entered)after.z=min(after.z,-plan.gate-.78f);
                    }
                    if(entry<1){
                        entry=sat(entry+dt*1.78f);
                        plan.shutters(entry,door);
                        if(entry<.76f&&before.z>3.35f)after.z=max(after.z,3.35f);
                    }
                    // Do not push the user through a soldier. Small real-world head
                    // movements are left tracked independently of artificial movement.
                    for(auto &d:drones)if(d.kind==Merc||d.kind==Android){
                        if(plan.sky&&fabsf(boots(d).y-after.y)>1.38f)continue;
                        float sep=route::range(d.pos,after);
                        if(sep<.73f&&sep<route::range(d.pos,before))after=before;
                    }
                    if(orbital()&&kit.lift>.005f)kit.lift=max(0.f,origin().y-plan.ground(after));
                    offset+=after-before;locate();
                    footfall+=length(after-before);
                    if(footfall>.89f&&!orbital()&&kit.lift<.06f&&!kit.flight){footfall-=.89f;sound(Cue::Foot);}
                    if(grab&&nearAlarm()){
                        jammed=true;credits+=150;react(Line::Jam);sound(Cue::Ready);hint("ALARM CUT   +150 CR",1.52f);
                    }else inventory(grab,swap);
                }
                if(index<story::count&&phase!=Phase::Lost)elapsed+=dt;
                if(phase==Phase::Won){active=false;return;}
                if(phase==Phase::Lost){
                    if(!delay&&tapped){
                        float spent=elapsed;restore(checkpoint);elapsed=spent;requireRelease=true;locate();
                    }
                    {active=false;return;}
                }
                if(phase==Phase::Standby){
                    if(input.mod)selectMod(input.mod-1);
                    if(swap)selectMod(choiceMod+1);
                    if(!delay&&tapped&&!requireRelease){upgrade();spawn();if(has(Panel))requireRelease=true;}
                    else {active=false;return;}
                }
                if(phase==Phase::Choice){
                    if(tapped&&!delay)shoot(true);
                    locate();{active=false;return;}
                }
                if(phase==Phase::Transit){
                    if(!delay){complete();locate();if(fighting())guide();}
                    {active=false;return;}
                }
                guarding=fighting() && input.guard&&!drained&&energy>0;
                if(guarding){
                    guardAge+=dt;energy=max(0.f,energy-dt*.29f);
                    if(!energy)drained=1.45f;
                }else{guardAge=0;energy=min(1.f,energy+dt*.186f);}
                if(fighting()&&input.tracked){
                    if(input.fire&&!cooldown&&!drawTime&&!requireRelease)shoot(tapped);
                }
                break;
            }
            case StageId::actors:{
                if(fighting()){
                    if(onSite)stage+=world;
                    int oldIndex=index;
                    if(!wonDrill){animateEnemies(world);resolve(world);}
                    if(index!=oldIndex){locate();guide();}
                    if(guideClock<=0&&drill<0)guide();
                }
                break;
            }
            case StageId::effects:{
                updateLife(world);
                for(auto &s:sparks){
                    // Hot particles keep their birth state. WeatherCS evaluates their trajectories.
                    if(s.hot){s.age+=world;s.life=max(0.f,s.life-world);continue;}
                    s.velocity.y-=world*(orbital()?0.f:lowG()?1.3f:9.8f);s.pos+=s.velocity*world;s.life=max(0.f,s.life-world);
                    float y=plan.ground(s.pos)+.018f;
                    if(s.pos.y<y){s.pos.y=y;s.velocity.y=fabsf(s.velocity.y)*.48f;}
                }
                std::erase_if(sparks,[](const Spark&s){return !s.life;});
                for(auto &b:beams)dec(b.life);
                std::erase_if(beams,[](const Beam&b){return !b.life;});
                break;
            }
            }
        });
    }
    void update(float dt,const Pilot&input){
        pulse=0;sounds.clear();
        rift::sdk::Span span(rift::sdk::Stage::simulation);
        auto steps=rift::sdk::Steps::divide(dt,tuning.maxStepHz);
        dt=steps.elapsed;
        Pilot sampled=input;
        if(input.vr&&input.tracked&&kit.valid&&dt>.002f&&dt<.081f){
            V current=input.gun.p-input.head.p,prior=kit.previous.gun.p-kit.previous.head.p;
            V movement=current-prior;
            sampled.gesture=length(movement)<.19f&&dot(movement,-input.head.z)>dt*1.55f&&
                length(input.head.z-kit.previous.head.z)<.20f;
        }
        runSteps(steps,sampled);
    }
};
inline Pilot mousePilot(float yaw,float pitch,float t){
    Pilot p;
    p.head=Frame{{0,1.67f,0}}.rotateY(yaw).rotateX(pitch);
    p.gun=p.head.at({.27f,-.186f+.002f*sinf(t*2.7f),-.488f}).rotateY(.061f).rotateX(.027f);
    return p;
}
