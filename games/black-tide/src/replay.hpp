// SPDX-License-Identifier: MIT
#pragma once
#include "game.hpp"

namespace replay {
#include "drive_checks.hpp"
// This test uses normal movement, collision, ammunition, guard and trigger logic.
// It reads the level data, so its aim and knowledge of clues exceed a human's.
inline int select(const Game&g){
    float best=10000;int selected=-1;
    for(int i=0;i<int(g.drones.size());i++){
        auto &d=g.drones[i];
        if(d.kind==Cargo||!g.vulnerable(d))continue;
        if(!g.plan.sight(g.player.head.p,d.pos))continue;
        if(d.enemy()&&route::range(g.body(),d.pos)>16.f)continue;
        if(d.kind==Panel){
            if(g.phase!=Phase::Choice&&!g.inRange())continue;
            if(g.phase==Phase::Choice&&d.slot!=0)continue;
            if(g.phase!=Phase::Choice&&g.job()==story::Trace&&story::beacon(g.index,d.slot)!=g.scene().key)continue;
            if(g.phase!=Phase::Choice&&g.job()==story::Code&&g.sequence.at(g.chain)!='1'+d.slot)continue;
        }
        float score=100-min(d.age,50.f)+d.slot*.02f;
        if(d.kind==Panel)score+=80.f;
        if(d.kind==Mine||d.kind==Torpedo)score-=90.f;
        if(d.kind==Fuse||d.kind==Lock)score-=12;
        if(d.kind==Android)score-=7;
        if(score<best){best=score;selected=i;}
    }
    return selected;
}
inline int run(float reaction,bool verbose,std::shared_ptr<const Contract> project={}){
    Game g;g.effects=false;g.project=project;if(project)g.restore({project->base});Pilot p=mousePilot(0,0,0);
    p.vr=true;float t=0,age=0,last=-1,wait=0;int ix=0,retries=0;
    float durations[3]={};Phase phase=g.phase;
    Rng jitter{42};
    int count=0;float walked=0;int cuts=0;
    for(int n=0;n<60*120*60 && g.phase!=Phase::Won;n++){
        float dt=1.f/60.f;
        if(g.index!=ix){
            if(verbose)trace<<"Stop "<<ix+1<<" time "<<t<<"s, retries "<<retries<<std::endl;
            durations[ix/25]+=t;t=0;retries=0;ix=g.index;
        }
        if(phase!=g.phase){phase=g.phase;age=0;}
        t+=dt;age+=dt;wait-=dt;
        p.fire=false;p.guard=false;p.grab=false;p.strafe=p.advance=0;
        if(t>240 || retries>4){
            trace<<"STALLED stop "<<ix+1<<" phase "<<int(phase)<<" at "<<g.body().x<<","<<g.body().z<<" lead "<<g.lead.x<<","<<g.lead.z<<" onSite "<<g.onSite<<" secured "<<g.secured<<" targets "<<g.drones.size()<<" hull "<<g.hull<<" HP "<<g.health<<" shots "<<g.shots<<" posY "<<g.player.head.p.y<<" blocked "<<g.cameraBlocked()<<" target "<<select(g)<<" free "<<g.plan.free(g.body())<<std::endl;
            for(auto&d:g.drones)trace<<"Entity "<<int(d.kind)<<" pos "<<d.pos.x<<","<<d.pos.z<<" hp "<<d.hp<<" see "<<g.plan.sight(g.player.head.p,d.pos)<<std::endl;
            return 1;
        }
        if(phase==Phase::Standby)p.fire=age>(reaction?6.5f:1.f)&&!g.wasFiring;
        if(phase==Phase::Lost){
            p.fire=g.delay<=0&&!g.wasFiring;
            if(p.fire&&phase==Phase::Lost)retries++;
        }
        if(phase==Phase::Battle||phase==Phase::Choice){
            for(auto &b:g.bolts)if(length(b.pos-g.player.head.p)<1.75f)p.guard=true;
            if(reaction&&g.ammo<12&&g.selection()>=0&&!g.drawTime&&!g.has(Panel)&&!g.prevGrab)p.grab=true;
            int i=select(g);
            if(g.nearAlarm())p.grab=!g.prevGrab;
            bool advancing=i<0&&phase==Phase::Battle&&(!g.onSite||g.secured||g.job()==story::Hunt||g.job()==story::Siege||(g.stationJob()&&!g.inRange()));
            if(advancing){
                V goal=g.destination();
                if(reaction&&!g.jammed&&!g.alarmed&&g.body().z< -14.5f&&g.body().z> -20.4f)goal=g.alarmPoint();
                V dir=norm(route::flat(g.plan.guide(g.body(),goal)-g.body()));
                p.strafe=dir.x;p.advance=-dir.z;
            }
            if(i>=0){
                auto &d=g.drones[i];
                if(last!=d.seed){last=d.seed;wait=reaction;}
                V pt=d.pos;
                if(d.kind==Android||d.kind==Merc)pt+=Y*(d.kind==Merc?.48f:.57f);
                if(reaction && d.kind!=Panel && jitter.unit()<.69f)pt=d.pos+V{.175f,0,0};
                if(!g.plan.sight(g.player.head.p,pt))pt=d.pos;
                if(wait<0){
                    p.gun=facing(p.head.p,p.head.p+g.offset-pt);
                    p.fire=!g.drawTime&&!g.cooldown&&g.delay<=0 && !g.wasFiring;
                }
            }
        }
        V old=g.body();bool wasCut=g.jammed;
        g.update(dt,p);
        if(g.jammed&&!wasCut)cuts++;
        if(g.index==ix&&phase==Phase::Battle)walked+=route::range(g.body(),old);
        if(g.phase==Phase::Lost&&phase!=Phase::Lost)count++;
    }
    durations[2]+=t;
    trace<<"Replay reaction "<<reaction<<" s, acts "<<durations[0]<<" / "<<durations[1]<<" / "<<durations[2]
        <<" s, walked "<<walked<<" m, cuts "<<cuts<<", total "<<g.elapsed/60<<" minutes, shots "<<g.shots<<", losses "<<count<<", final "<<g.index<<std::endl;
    if(project)return g.phase==Phase::Won&&g.index==project->base+4&&walked>260?0:1;
    return g.phase==Phase::Won&&g.index==75&&g.choices==7&&walked>3900?0:1;
}
inline int tests(){
    auto expect=[](bool ok,const char* what){
        if(!ok)throw std::runtime_error(what);
        trace<<"PASS "<<what<<std::endl;
    };
    {
        auto scene=std::make_unique<Game>();auto& g=*scene;
        g.tuning.activity=true;g.effects=false;
        g.restore({25});g.spawn();g.drones.clear();
        auto advance=[&](float seconds){
            for(int i=0;i<int(90*seconds);i++){g.time+=1/90.f;g.updateLife(1/90.f);}
        };
        expect(g.life.people.size()==4&&g.hostiles()==0,"Civilians are outside the hostile roster");
        auto seed=g.random.seed;advance(7);
        expect(g.life.sales>=2&&!g.life.warnings&&seed==g.random.seed,"Market trades without combat or combat RNG");
        g.gunNoise({0,1,-58});
        expect(!g.life.warnings,"Distant fire leaves stalls undisturbed");
        auto& threat=g.add(Merc,{2.38f,1.36f,-2.83f},14,.48f);threat.awake=threat.line=true;
        advance(.27f);
        expect(g.life.warnings>0&&g.hostiles()==1,"A visible attacker interrupts a transaction");
        g.gunNoise({1,1,-2});advance(2);
        expect(g.life.shutter[0]>.98f&&g.life.people.front().mind.travel==1,"People take cover and close the shop");
        g.drones.clear();advance(12);
        expect(!g.life.shutter[0]&&!g.life.people.front().mind.travel,"Shop reopens after all clear");
        g.restore({0});g.spawn();
        expect(g.life.people.empty()&&g.trafficCount()>0&&length(g.aircar(0,0).p-g.aircar(0,1).p)>4,"Upper city traffic moves independently");
        g.tuning.activity=false;g.restore({25});g.spawn();
        expect(!g.robotCount()&&!g.trafficCount()&&g.life.people.empty(),"Background activity can be disabled");
    }
    {
        Game station;station.effects=false;
        station.project=Contract::read(root/"contracts"/"tidal-lock.rift");
        station.restore({50});station.spawn();station.drones.clear();
        rift::sdk::ControllerFrame sample;sample.head.p={0,1.67f,0};sample.tracked=sample.offHand=true;
        sample.left.p={-.74f,1.21f,-.25f};sample.right.p={.74f,1.21f,-.25f};
        sample.buttons.sample(7,true,true);
        auto tick=[&]{station.update(.01f,blacktide::fromXR(sample,true));};
        tick();sample.buttons.sample(7,false,true);float speed=station.drift.velocity.z;tick();
        expect(speed<0&&station.drift.velocity.z==speed&&station.offset.z<0,"Y thrust persists after release");
        sample.buttons.sample(blacktide::grapple,true,true);tick();
        expect(station.drift.held()&&length(station.drift.velocity)==0,"Port hand stops on the rail");
        sample.left.p.x+=.028f;tick();
        expect(station.offset.x<-.02f,"Rail pulls tracking origin opposite the hand");
        sample.buttons.sample(blacktide::grapple,false,true);
        sample.right.z=-Y;sample.buttons.sample(8,true,true);sample.buttons.sample(blacktide::boost,true,true);
        tick();tick();
        expect(station.kit.lift>.025f&&station.kit.boosts==1,"B thrust and one edge-triggered boost");
        sample.buttons.sample(8,false,true);sample.buttons.sample(blacktide::recall,true,true);tick();
        expect(station.drift.held()&&!station.player.recall&&!station.player.swap,"Starboard grip cancels drift without recall or holster");
        sample.buttons.sample(blacktide::recall,false,true);
        sample.buttons.sample(blacktide::boost,false,true);
        sample.left.p={-.22f,1.44f,-.3f};sample.right.p={.22f,1.44f,-.3f};
        tick();station.drift.velocity=Z*2.5f;
        sample.buttons.sample(blacktide::grapple,true,true);
        sample.buttons.sample(blacktide::recall,true,true);tick();
        expect(!station.drift.held()&&length(station.drift.velocity)==0,"Two free grips brake in open space");
        sample.buttons.sample(blacktide::grapple,false,true);
        sample.buttons.sample(blacktide::recall,false,true);
        station.drift.velocity=Y*4;
        for(int n=0;n<165;++n)tick();
        expect(station.kit.lift>5.19f&&station.kit.lift<=5.25f&&station.drift.velocity.y==0,"Station ceiling arrests vertical velocity");
        expect(!station.fitsFlight({0,3.f,-station.plan.gate-1.f},1.67f),"Flying above the bulkhead cannot bypass a locked stop");
        V cargo=station.plan.postA+Z*1.19f;
        expect(station.insideStationWall(cargo+Y*1.2f)&&!station.insideStationWall(cargo+Y*3.f),"Head contact respects the height of cover");
    }
    {
        auto box=std::make_unique<Game>();auto& g=*box;
        g.project=Contract::read(root/"contracts"/"tidal-lock.rift");
        g.tuning.cloth=true;g.restore({50});g.spawn();g.drones.clear();
        auto findItem=[&](Game::Fixture type){
            for(int i=0;i<int(g.items.size());i++)if(g.items[i].type==type)return i;
            throw std::runtime_error("Missing interactive prop");
        };
        auto step=[&]{g.time+=1/90.f;g.physics->step(1/90.f);g.advanceStage(1/90.f);};
        auto& crate=g.items[findItem(Game::Case)];
        float altitude=crate.pose.pose.p.y;
        for(int i=0;i<23;++i)step();
        expect(crate.pose.pose.p.y>altitude&&g.sheets.size()==3,"Cargo conserves upward drift in vacuum");
        Pilot hand;hand.offHand=true;hand.left.p=crate.pose.pose.p+Z*.36f;hand.gripLeft=true;
        g.player=hand;
        expect(g.carryItem(hand,.011f)&&g.handItem==crate.key,"Port grip takes cargo");
        hand.gripLeft=false;
        expect(g.carryItem(hand,.011f)&&!g.handItem&&crate.thrown>0,"Port release throws cargo");
        step();expect(crate.pose.velocity.z<-2,"Thrown cargo enters simulation");
        for(auto type:{Game::GlassPane,Game::Cylinder}){
            int j=findItem(type);auto& item=g.items[j];V at=item.pose.pose.p;
            float limit=.7f;
            expect(g.itemHit(at+Z*.55f,-Z,limit)==j,"Shot reaches breakable fixture");
            g.breakItem(j,at,-Z);step();
            kinetics::PropPose p;
            expect(!item.alive&&!g.physics->pose(item.key,p),"Destroyed collision body retired");
        }
        auto& bot=g.add(Android,{0,1.35f,-3.2f},22,.46f);
        g.harm(0,9,Trick::Lead,bot.pos+X*.25f);
        bot.reaction.advance(.02f);
        expect(fabsf(bot.reaction.angle.y)>.001f,"Off-centre hit twists a living android");
        g.harm(0,40,Trick::Lead,bot.pos);
        step();
        expect(g.drops.size()==1&&g.drops.front().rigid&&g.drops.front().pos.y>1,
               "Dislodged weapon remains in free flight");
        g.project=Contract::read(root/"contracts"/"ash-dividend.rift");
        g.restore({g.project->base});g.spawn();g.drones.clear();
        auto& ram=g.items[findItem(Game::Stamp)];float start=ram.pose.pose.p.y;
        for(int i=0;i<75;i++)step();
        expect(fabsf(start-ram.pose.pose.p.y)>.37f,"Foundry press drives a kinematic body");
    }
    Game g;Pilot p=mousePilot(0,0,0);
    p.tracked=false;p.fire=true;g.update(.02f,p);
    expect(g.phase==Phase::Standby&&!g.shots,"Tracking interlock");
    p.tracked=true;p.fire=false;g.update(.02f,p);p.fire=true;g.update(.02f,p);
    expect(g.has(Merc)&&g.has(Android)&&g.has(Scout),"Three enemy classes");
    p.fire=false;p.guard=true;g.bolts.push_back({p.head.p-Z*.8f,Z*5,10});g.update(.01f,p);
    expect(g.block>0&&g.health==100,"Shield intercept");
    p.guard=false;
    for(int i=0;i<1800&&g.phase!=Phase::Lost;i++)g.update(.025f,p);
    expect(g.phase==Phase::Lost,"Damage and defeat");
    for(int i=0;i<120;i++)g.update(.02f,p);
    p.fire=true;g.update(.02f,p);
    expect(g.phase==Phase::Standby&&g.health==100,"Checkpoint retry");
    g.restore({24});g.choose(1);expect(g.capacity(Machine)==96&&g.maxArmor()==100,"Contract reward");
    g.restore({24});g.choose(0);expect(g.capacity(Machine)==84&&g.maxArmor()==120,"Rescue reward");
    g.player=mousePilot(0,0,0);
    g.add(Merc,{0,1.67f,-6},3,.42f);
    g.shoot(true);
    expect(g.drones.empty()&&g.drops.size()==1&&g.drops[0].weapon==Machine,"Mercenary drops a machine gun");
    expect(g.defeated.size()==1&&g.defeated[0].actor.kind==Merc,"Mercenary fall starts without a live hitbox");
    g.inventory(true,false);
    expect(g.equipped==Machine&&g.ammo==84&&g.drops.empty(),"Recover captured machine gun");
    g.inventory(false,true);expect(!g.equipped&&g.ammo==84,"Keep captured ammo while holstered");
    g.add(Android,{0,1.67f,-6},3,.48f);
    g.shoot(true);
    expect(g.drones.empty()&&g.drops.size()==1&&g.drops[0].weapon==Prism,"Android drops a laser");
    g.inventory(true,false);
    expect(g.equipped==Prism&&g.ammo==90,"Replace machine gun with laser");
    expect(g.defeated.size()==2&&g.defeated.back().actor.kind==Android,"Android fall coexists with pickup");
    g.ammo=57;g.complete();
    expect(g.defeated.empty(),"Fallen models cleared at checkpoint");
    expect(g.equipped==Prism&&g.carried==Prism&&g.ammo==57&&g.checkpoint.ammo==57,"Captured weapon persists between stops");
    g.ammo=1;g.shoot(true);expect(!g.equipped&&!g.ammo&&!g.carried,"Empty weapon returns to pistol");
    for(int i=0;i<500;i++)g.shoot(true);
    expect(g.equipped==Warden&&!g.ammo,"Unlimited pistol");
    g.restore({74});g.choose(1);expect(g.credits==80500&&g.phase==Phase::Won,"Paid ending");
    Record r;fs::path file=fs::current_path()/("save-test-"+std::to_string(GetCurrentProcessId())+".tmp");
    expect(writeRecord(file,g)&&readRecord(file,r)&&r.credits==g.credits&&r.index==75,"Save round trip");
    {std::ofstream f(file);f<<"BLACKTIDE1 27 30 4 9 1 5200 153 1 34 0";}
    expect(readRecord(file,r)&&r.index==27&&r.ammo==34&&r.mag==0&&r.brought==0,"Read previous edition checkpoint");
    r.nerve=2;r.coil=3;r.mag=0;r.brought=1;r.bestCombo=7;r.stylePoints=17611;
    Record roundtrip;
    expect(writeRecord(file,r)&&readRecord(file,roundtrip)&&roundtrip.nerve==2&&roundtrip.coil==3&&roundtrip.brought==1&&roundtrip.bestCombo==7&&roundtrip.stylePoints==17611,"Retain discipline ranks, warrants and style in checkpoint");
    r.dead=1;
    expect(writeRecord(file,r)&&!readRecord(file,roundtrip),"Reject conflicting outcomes for a single warrant");
    {std::ofstream f(file);f<<"BLACKTIDE1 81 1 0 2 0 0 5";}
    expect(!readRecord(file,r),"Invalid checkpoint rejection");
    fs::remove(file);
    Game test;
    test.spawn();test.drones.clear();Pilot move=mousePilot(0,0,0);
    for(int k=0;k<240;k++)test.update(.025f,move);
    expect(test.fighting()&&!test.secured&&test.index==0,"Kills cannot advance the objective");
    move=mousePilot(-pi*.5f,0,0);move.advance=1;test.update(.1f,move);
    expect(test.body().x>.24f&&fabsf(test.body().z)<.001f,"Heading-relative locomotion");
    test.restore({});test.spawn();test.drones.clear();
    test.player=mousePilot(0,0,0);test.player.head.p.x=-2.16f;
    test.add(Merc,{-2.16f,1.24f,-7},3,.42f);
    float distance=0;
    expect(test.aimed(distance)<0&&distance<5.1f,"Cover blocks hitscan");
    test.bolts.push_back({{-2.16f,1.6f,-6.21f},Z*8,30});test.resolve(.33f);
    expect(test.health==100&&test.bolts.empty(),"Cover intercepts moving bolts");
    test.drones.clear();move=mousePilot(0,0,0);move.advance=1;
    test.offset.x=-2.16f;
    for(int k=0;k<90;k++)test.update(.033f,move);
    expect(test.body().z> -4.75f&&test.body().z< -4.45f,"Cannot walk through a freight stack");
    test.restore({});test.spawn();move=mousePilot(0,0,0);
    bool hidden=!test.plan.sight(test.drones[0].pos,move.head.p);
    bool exposed=false,flank=false;
    for(int k=0;k<330;k++){
        move.guard=k%80<32;test.update(.033f,move);
        exposed|=test.drones[0].line;
        flank|=test.drones[1].pos.z>-.66f&&fabsf(test.drones[1].pos.x)>1.48f;
    }
    if(!exposed||!flank)for(int id=0;id<3;++id){
        auto& a=test.drones[id];trace<<"Post "<<id<<" awake "<<a.awake<<" order "<<int(a.order.task)
            <<" pos "<<a.pos.x<<","<<a.pos.z<<" goal "<<a.destination.x<<","<<a.destination.z<<" shots "<<a.next<<std::endl;
    }
    expect(hidden&&exposed,"Ambusher leaves hard cover for a sightline");
    expect(flank,"Flanker traverses a side lane to the player's shoulder");
    test.restore({26});test.spawn();test.drones.clear();
    move=mousePilot(0,0,0);test.offset=test.alarmPoint();move.grab=true;
    test.update(.03f,move);move.grab=false;test.update(.03f,move);
    test.offset=route::point(0,21.42f);test.update(.02f,move);
    expect(test.jammed&&!test.alarmed&&test.credits==150,"Optional alarm bypass prevents yard signal");
    test.restore({26});test.spawn();test.offset=route::point(0,21.42f);test.update(.02f,move);
    expect(test.alarmed&&test.squad[1]&&test.drones[5].awake,"Alarm wakes existing squad behind cover");
    test.drones.clear();
    test.offset=test.plan.terminal;
    for(int i=0;i<60;i++)test.update(.05f,move);
    expect(test.secured&&test.index==26,"Holding target opens exit without teleporting");
    test.offset=test.plan.exit;
    for(int i=0;i<13;i++)test.update(.05f,move);
    expect(test.index==27&&test.fighting()&&test.checkpoint.index==27&&test.dirty,"Crossing gate saves and starts next assignment");
    test.restore({0});test.spawn();test.drones.clear();
    move=mousePilot(0,0,0);move.vr=true;move.head.p={-2.16f,1.67f,-5.54f};move.fire=true;
    test.update(.02f,move);
    expect(test.cameraBlocked()&&test.shots==0,"Tracked head inside hard cover cannot shoot");
    test.restore({0});test.spawn();test.drones.clear();
    move=mousePilot(0,0,0);move.vr=true;move.gun.p={-2.16f,1.7f,-6.88f};
    test.player=move;
    expect(test.aimed(distance)<0&&distance==0,"Cannot reach through a crate to shoot");
    test.restore({0});test.spawn();test.drones.clear();move=mousePilot(0,0,0);
    for(int k:{-1,1}){
        Drone&d=test.add(Merc,{k*3.27f,1.24f,-9.96f},15,.404f);
        d.tactic=k<0?Left:Right;
        test.wake(d);
    }
    float widest=0;bool valid=true;
    for(int k=0;k<322;k++){
        test.update(1.f/60,move);
        for(auto&d:test.drones)valid&=test.plan.free(d.pos,.308f);
        auto&a=test.drones.front();auto&b=test.drones.back();
        if(a.line&&b.line)widest=max(widest,acosf(clamp(dot(norm(route::flat(a.pos)),norm(route::flat(b.pos))),-1.f,1.f)));
    }
    trace<<"Crossfire angle "<<widest*180/pi<<" degrees"<<std::endl;
    expect(valid&&widest>2.26f,"Opposite flanks achieve crossfire without entering cover geometry");
    int flights=0,doors=0,rooms=0;
    for(int k=0;k<75;k++){
        test.restore({k});test.spawn();
        auto &floorplan=test.plan;
        auto path=[&](V from,V to){
            float metres; floorplan.guide(from,to,&metres);
            if(metres>=180||!floorplan.free(to)){
                trace<<"No path at stop "<<k+1<<" to "<<to.x<<","<<to.z<<std::endl;
                throw std::runtime_error("Unreachable floor");
            }
        };
        for(int j=0;j<k;j++)if(string(route::atlas[k].rows)==route::atlas[j].rows)
            throw std::runtime_error("Duplicated floor plan");
        path({},floorplan.terminal);path(floorplan.terminal,floorplan.exit);
        if(floorplan.sky){path({},floorplan.sky.balcony);path({},floorplan.sky.high);path({},floorplan.sky.roof);}
        if(floorplan.ground(floorplan.middle)<2.55f)throw std::runtime_error("No elevated ambush");
        for(auto &a:floorplan.cells){
            if(a.solid())continue;
            V probe=a.p;
            if(a.code=='c')probe-=Z*1.08f;
            path({},probe);
            if(a.inside())rooms++;
            if(!a.stair())continue;
            flights++;
            V lo=a.p-a.uphill*(a.run()*.5f+.1f);
            V hi=a.p+a.uphill*(a.run()*.5f+.1f);
            if(!floorplan.walk(lo,hi)||floorplan.ground(lo)>.01f||floorplan.ground(hi)<floorplan.rise-.01f)
                throw std::runtime_error("Bad stair landing");
            float last=0;
            for(int j=0;j<=64;j++){
                V at=lerp(lo,hi,j/64.f);float h=floorplan.ground(at);
                if(h<last-.001f||h>last+.056f||!floorplan.lens(at+Y*(1.67f+h)))throw std::runtime_error("Stair discontinuity or clearance");
                last=h;
            }
        }
        for(auto &d:floorplan.doors){
            doors++;
            if(!floorplan.walk(d.p-d.front*.46f,d.p+d.front*.46f))throw std::runtime_error("Blocked doorway");
        }
        if(test.job()==story::Siege)for(auto &e:test.drones)if(e.kind==Fuse){
            V base=e.slot==0?test.destination():e.slot==1?floorplan.middle:e.pos+Z*3.07f;
            if(!floorplan.sight(floorplan.stand(base)+Y*1.67f,e.pos))throw std::runtime_error("Hidden fuse");
        }
    }
    trace<<"PASS All 75 unique floor plans, goals, exits and walkable cells"<<std::endl;
    trace<<"PASS "<<flights<<" stair flights and landings, "<<doors<<" doorway crossings and "<<rooms<<" covered cells"<<std::endl;
    test.restore({26});test.spawn();test.drones.clear();
    move=mousePilot(0,0,0);move.advance=1;move.vr=true;
    test.offset=route::point(0,28.47f);
    float top=test.plan.rise;
    V grip=move.gun.p-move.head.p;
    for(int j=0;j<129;j++)test.update(1.f/60,move);
    expect(fabsf(test.player.head.p.y-1.67f-top)<.001f&&length(test.player.gun.p-test.player.head.p-grip)<.001f,
        "Continuous stair ascent keeps tracked grip and eye height");
    expect(test.plan.ray(test.player.head.p,-Y)<1.68f&&!test.plan.sight(test.player.head.p,test.body()+Y*.5f),
        "Upper deck intercepts incoming and outgoing fire");
    move.advance=-1;
    for(int j=0;j<129;j++)test.update(1.f/60,move);
    expect(fabsf(test.player.head.p.y-1.67f)<.002f,"Walk back down to street level");
    move.advance=0;
    test.offset=route::point(0,37.91f);
    auto &guard=test.add(Merc,{0,1.24f,-27.61f},18,.4f);
    guard.committed=true;test.wake(guard);
    for(int i=0;i<377;i++)test.update(.016f,move);
    trace<<"Guard position "<<test.drones.front().pos.z<<" height "<<test.drones.front().pos.y<<" sight "<<test.drones.front().line<<std::endl;
    expect(test.drones.front().pos.y>top+.73f&&test.drones.front().line,"Guard can pursue up an interior staircase");
    test.drones.clear();
    float gate=test.plan.gate;
    expect(!test.plan.sight({0,1.3f,-gate+1},{0,1.3f,-gate-1}),"Sealed transfer door blocks fire");
    test.secure();test.offset=route::point(.32f,gate-.74f);
    for(int j=0;j<45;j++)test.update(.017f,move);
    expect(test.plan.sight({0,1.3f,-gate+1},{0,1.3f,-gate-1}),"Raised shutter clears the passage");
    test.carried=test.equipped=Machine;test.ammo=28;move.advance=1;
    float jump=0,lastDepth=gate-.74f;
    bool uninterrupted=true;
    for(int j=0;j<140;j++){
        test.update(.017f,move);
        float depth=-test.body().z+(test.index==27?gate+10.f:0);
        jump=max(jump,fabsf(depth-lastDepth));lastDepth=depth;
        uninterrupted&=test.fighting()&&!test.cameraBlocked()&&test.arrival==0;
    }
    expect(test.index==27&&uninterrupted&&jump<.045f&&fabsf(test.body().x-.32f)<.001f&&test.equipped==Machine&&test.ammo==28,
        "Walk-through handoff keeps position, sight, input and inventory");
    expect(test.credits==500&&test.checkpoint.credits==500&&test.checkpoint.ammo==28,"Walk-through reward and ammunition saved exactly once");
    int circuits=0;
    for(auto &spec:route::crossings){
        test.restore({spec.stop-1});
        auto &map=test.plan;
        auto &s=map.sky;
        V a=s.low+Y*1.67f,b=s.high+Y*1.67f;
        if(!map.free(s.low)||!map.free(s.high)||map.walk(s.low,s.high)||
           map.sight(a,b)||map.sight(b,a)||map.ray(a,Y)>s.h-1.66f||map.ray(b,-Y)>1.68f)
            throw std::runtime_error("Deck collision or fire penetration");
        V lobby=s.at(4.7f,-1.66f);
        for(int i=0;i<3;i++){
            V q=lobby+Y*(s.h*i);
            if(!map.free(q)||!map.lens(q+Y*1.67f)||(i&&map.sight(q+Y*1.67f,q+Y*(1.67f-s.h))))
                throw std::runtime_error("Room stack is obstructed or penetrable");
        }
        V street=route::point(0,22.f),feet=street;
        auto traverse=[&](V goal,int order){
            int marks=0;
            for(int i=0;i<2200&&length(feet-goal)>.094f;){
                V corner=map.guide(feet,goal);
                if(length(corner-feet)<.01f)break;
                for(int j=0;j<9&&length(corner-feet)>.025f;j++,i++){
                    V before=feet;
                    V delta=route::flat(corner-feet);
                    feet=map.move(feet,norm(delta)*min(.103f,length(delta)));
                    if(fabsf(feet.y-before.y)>.08f||!map.lens(feet+Y*1.67f))throw std::runtime_error("Unsafe stair traversal");
                    if(s.bridge(feet))marks|=feet.y<1?1:2;
                    if(feet.y>2*s.h-.03f)marks|=s.u(feet)<0?4:8;
                }
            }
            if(length(feet-goal)>.098f||(marks&order)!=order){
                trace<<"Bad route at stop "<<spec.stop<<", markers "<<marks<<" expected "<<order<<" pos "<<feet.x<<","<<feet.y<<","<<feet.z<<std::endl;
                throw std::runtime_error("Failed stacked walking route");
            }
        };
        traverse(map.terminal,7);traverse(street,7);
        traverse(s.balcony,9);traverse(street,9);
        circuits++;
    }
    expect(circuits==15,"15 return walks via underpass, bridge, roof and exit, plus both directions to optional roofs");
    trace<<"PASS 30 buildings, 75 new stair flights, separate indoor floors and bridge ballistics"<<std::endl;
    for(int i=0;i<2;i++){
        test.restore({27});test.spawn();
        V post=i?test.plan.sky.roof:test.plan.sky.window;
        auto guardAt=std::find_if(test.drones.begin(),test.drones.end(),[&](auto &d){
            return d.tactic==Overwatch&&length(test.boots(d)-post)<.11f;
        });
        if(guardAt==test.drones.end())throw std::runtime_error("Missing guard at aperture");
        Drone sentry=*guardAt;test.drones={sentry};
        move=mousePilot(0,0,0);move.guard=true;
        test.offset=route::point(0,15.7f);
        test.wake(test.drones[0]);test.drones[0].next=.053f;
        for(int j=0;j<9;j++)test.update(.016f,move);
        bool fired=!test.bolts.empty()&&test.bolts[0].velocity.y<-.44f;
        expect(fired&&test.plan.sight(test.player.head.p,test.drones[0].pos+Y*.26f),
            i?"Roof gunner shoots down into street and can take return fire":"Window gunner shoots down into street and can take return fire");
    }
    test.restore({27});test.spawn();test.drones.clear();
    auto &sky=test.plan.sky;
    auto &high=test.add(Merc,sky.high+Y*1.24f,18,.4f);high.tactic=Overwatch;test.wake(high);
    test.offset=sky.at(0,-2);move.advance=1;
    for(int i=0;i<96;i++)test.update(1.f/60,move);
    expect(sky.v(test.body())>1.9f&&test.offset.y==0&&test.bolts.empty()&&test.drones[0].pos.y>sky.h,
        "Walk directly beneath an armed soldier with no collision or fire through bridge");
    test.restore({27});test.spawn();test.drones.clear();
    test.offset=sky.at(4.6f,-2,sky.h);move.advance=0;
    auto &pursuer=test.add(Merc,sky.at(7.5f,8.7f,1.24f),18,.4f);
    pursuer.committed=true;test.wake(pursuer);
    for(int j=0;j<465;j++)test.update(.016f,move);
    expect(test.drones[0].pos.y>sky.h+.7f&&test.drones[0].line,"Street patrol climbs to the window gallery to pursue Finch");
    driveChecks();
    expect(run(0,false)==0,"Complete campaign with fast aim");
    expect(run(.46f,true)==0,"Complete campaign with reaction delay");
    return 0;
}
}
