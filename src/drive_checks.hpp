// SPDX-License-Identifier: MIT
// Included from replay.hpp inside namespace replay.
inline void driveChecks(){
    auto require=[](bool test,const char *label){
        if(!test)throw std::runtime_error(label);
        trace<<"PASS "<<label<<std::endl;
    };
    Game g;
    Pilot p;
    auto reset=[&](){
        g.restore({27});g.spawn();g.drones.clear();g.kit={};
        p=mousePilot(0,0,0);g.player=p;g.placeHands();
    };
    auto steps=[&](int n){for(int i=0;i<n;i++)g.update(1.f/90,p);};
    reset();p.reflex=true;p.advance=1;float now=g.time;
    g.bolts.push_back({{1,1.6f,-4},Z*4,10});steps(45);
    require(g.time-now<.09f&&g.body().z<-1.24f&&g.bolts.front().pos.z< -3.6f&&g.kit.stops==1,"Reflex separates movement, projectiles and world time");
    p.advance=0;steps(364);
    require(!g.kit.slow&&g.kit.stops==1&&g.kit.reflex==0,"Reflex cannot retrigger on hold");
    reset();
    for(int j=0;j<6;j++){g.player.head=Frame{{0,1.67f,0}}.rotateX(-.57f);g.shoot(true);}
    require(g.kit.rounds.size()==4&&g.shots==6&&g.equipped==Warden,"Four anchors from actual Warden shots with unlimited ammunition");
    reset();g.kit.rounds.push_back({{0,1.57f,-3.95f},10});
    g.add(Merc,{0,1.24f,-2.5f},8,.4f).stun=1;
    p.recall=true;steps(6);
    require(g.kills==0&&g.kit.rounds.size()==1,"Held recall previews without damage");
    p.recall=false;steps(2);
    require(g.kills==1&&g.kit.rounds.empty()&&g.stylePoints>=200&&g.shots==0,"Recalled projectile kills and scores once");
    reset();
    auto &sky=g.plan.sky;
    g.offset=sky.low;steps(1);g.kit.rounds.push_back({sky.high+Y*2.51f,10});
    g.add(Merc,sky.low+Y*2.25f,10,.41f);
    g.recall();
    require(g.drones.front().hp==10&&g.kit.trails.back().b.y>=sky.h-.01f,"Bridge deck clips returning ammunition");
    reset();g.add(Merc,{0,1.24f,-3.48f},13,.42f);
    g.bolts.push_back({p.head.p-Z*.75f,Z*4,8});p.guard=true;steps(1);
    require(g.health==100&&g.kit.catchPower==8,"Timed block stores a round");
    p.guard=false;steps(1);
    require(!g.kit.catchPower&&g.drones.empty(),"Releasing the shield returns the captured round");
    reset();p.guard=true;steps(33);
    g.bolts.push_back({p.head.p-Z*.75f,Z*4,8});steps(1);
    require(!g.kit.catchPower&&g.health==100,"Sustained shielding does not parry");
    reset();auto &captain=g.add(Merc,{0,1.24f,-3.28f},20,.42f);
    captain.warrant=1;g.kit.mark=1;
    p.pull=true;steps(3);p.pull=false;steps(112);
    require(g.equipped==Machine&&g.ammo==g.capacity(Machine)&&g.drones[0].disarmed,"Magnetic disarm transfers a usable rifle");
    p.pull=true;steps(2);
    require(g.credits==12000&&g.brought==2&&g.kills==0&&g.drones.empty(),"A second grapple takes Silk alive");
    reset();g.add(Merc,{0,1.24f,-2.9f},10,.42f).warrant=1;g.harm(0,15,Trick::Lead,{});
    require(g.dead==2&&g.credits==4000&&g.brought==0,"Dead warrant pays one third");
    reset();g.add(Android,{0,1.34f,-1.44f},20,.5f);
    p.smash=true;steps(1);
    require(g.drones[0].stun>0&&g.drones[0].hp<20,"Melee staggers and disables an android");
    reset();p.vr=true;p.offHand=true;p.left=p.head.at({-.22f,-.13f,-.33f});p.left=p.left.rotateY(.43f);
    g.add(Merc,p.left.p-p.left.z*3,20,.4f);p.pull=true;steps(2);
    require(g.equipped==Machine,"Independent left-hand aim drives the grapple");
    reset();p.vr=true;steps(1);p.gun.p.z-=.043f;steps(1);
    require(g.kit.swings==1,"Tracked forward jab triggers a single swing");
    reset();g.kit.relays.push_back({{0,1.67f,-3.45f},0});
    g.add(Merc,{1,1.24f,-3.34f},18,.41f);
    p.fire=true;steps(1);
    require(g.kit.relays[0].spent&&g.drones.empty(),"Shooting the coolant pack deals splash damage");
    reset();g.kit.relays.push_back({{0,1.67f,-3.45f},1});p.fire=true;steps(1);p.fire=false;steps(1);
    require(g.kit.blackout>7,"Power relay enables thermal sight");
    reset();p.dash=true;steps(33);
    require(g.body().z< -2.31f&&g.body().z> -2.81f&&g.kit.dashes==1,"Dash stops at the approach barrier");
    reset();g.offset=sky.at(0,-9.f);p.dash=true;steps(33);
    require(sky.v(g.body())> -6.f&&g.kit.dashes==1,"Clear dash travels three metres");
    reset();g.comfort=Mode::Comfort;p.jet=true;steps(15);
    require(g.kit.lift==0&&!g.kit.flight,"Comfort disables airborne motion");
    reset();g.comfort=Mode::Standard;p.jet=true;steps(67);
    require(g.kit.lift>1.45f&&g.player.head.p.y>3.f,"Boost and peak hover raise head and gun");
    p.jet=false;steps(101);require(!g.kit.lift&&g.offset.y==0,"Boost lands back on original floor");
    for(auto &c:route::crossings){
        reset();g.restore({c.stop-1});g.spawn();g.drones.clear();p.vr=true;
        g.offset=sky.at(0,-6.27f);p.jet=true;steps(1);p.jet=false;
        auto ride=[&](V goal){
            bool tookOff=g.kit.flight!=0;
            for(int i=0;i<340&&g.kit.flight;i++){
                float y=g.player.head.p.y;steps(1);
                if(g.cameraBlocked()||fabsf(g.player.head.p.y-y)>.21f)throw std::runtime_error("Clipped or jumped on jet route");
            }
            if(!tookOff||length(g.body()-goal)>.045f){
                trace<<"Bad jump "<<c.stop<<" feet "<<g.body().x<<","<<g.body().y<<","<<g.body().z<<" target "<<goal.y<<std::endl;
                throw std::runtime_error("Jet landing missing");
            }
        };
        ride(sky.high);
        steps(28);p.jet=true;steps(1);p.jet=false;ride(sky.at(-4.48f,-1.12f,2*sky.h));
    }
    require(true,"All 15 street to bridge and bridge to roof launches clear the head and land on the correct floor");
    reset();g.kit.relays.push_back({{0,1.67f,-2.1f},2});p.pull=true;steps(2);
    require(g.kit.carriedCell==0&&g.kit.relays[0].spent,"Magnet lifts a live arc cell");
    g.add(Android,{0,1.37f,-2.86f},21,.45f);p.pull=false;steps(2);
    require(g.kit.carriedCell<0&&g.drones.empty(),"Released arc cell discharges against android");
    reset();g.kit.relays.push_back({{0,1.5f,-1.8f},3});g.add(Merc,{0,1.28f,-2.66f},5,.45f);
    g.activateRelay(0);steps(9);
    require(g.kit.shock>9&&g.drones.empty(),"Friendly sentry selects and fires on a visible enemy");
    reset();g.nerve=4;g.damagePlayer(140);
    require(g.kit.rescue&&g.health>0&&g.kit.slow>2,"Last chance diverts fatal damage into Reflex");
    g.damagePlayer(12);require(g.health==0,"Last chance cannot repeat in one encounter");
    reset();Record full;full.index=30;full.mag=5;g.restore(full);
    require(g.choiceMod==1,"Briefing skips completed disciplines");
    for(int n=0;n<5;n++){
        reset();g.restore({warrants[n].stop-1});g.spawn();
        int found=0;
        for(auto &d:g.drones)if(d.warrant==n&&d.kind==Merc&&d.hp>0)found++;
        if(found!=1)throw std::runtime_error(string("Missing or duplicate lieutenant ")+warrants[n].name);
    }
    require(true,"All five campaign warrants assigned to unique active lieutenants");
    reset();g.restore({5});p.mod=3;p.fire=true;steps(1);
    require(g.nerve==1&&g.checkpoint.nerve==1&&g.dirty,"Briefing choice persists exactly once");
    g.restore(g.checkpoint);steps(2);
    require(g.nerve==1,"Retry cannot double-buy an upgrade");
    reset();g.say(Line::Jet,{},2);g.say(Line::Window,{},2);
    require(g.kit.spoke==int(Line::Jet)&&g.kit.pending==int(Line::Window),"Dialogue scheduler defers a second reaction");
    reset();g.trick(Trick::Air,"AIR",100);g.trick(Trick::Head,"HEAD",100);g.trick(Trick::Return,"RETURN",100);
    require(g.stylePoints==600&&g.bestCombo==3,"Different techniques raise score multiplier");
}
