// SPDX-License-Identifier: MIT
// Included inside Game. The player's clock and enemy simulation clock are distinct.
    V origin()const{return offset+Y*kit.lift;}
    void placeHands(){placeHands(player);}
    void placeHands(Pilot& pose)const{
        pose.head.p+=origin();pose.gun.p+=origin();
        if(pose.offHand)pose.left.p+=origin();
        else pose.left=pose.head.at({-.246f,-.205f,-.421f});
    }
    Frame gauntlet()const{return player.offHand?player.left:player.head;}
    V muzzle()const{return player.gun.pt({0,.027f,-barrel()});}
    float pace()const{return kit.slow>0?arsenal.reflex:1.f;}
    bool lowG()const{return orbital()||index>=70||(act()==2&&plan.sky);}
    int warrant()const{
        if(project)return slot()==2?0:-1;
        for(int i=0;i<5;i++)if(warrants[i].stop==index+1&&!((brought|dead)&(1<<i)))return i;
        return -1;
    }
    bool canMod()const{return !project&&!slot()&&index>0&&index<75&&mag+coil+nerve<mission();}
    int rank(int n)const{return n==0?mag:n==1?coil:nerve;}
    void selectMod(int n){
        if(!canMod())return;
        for(int i=0;i<3;i++)if(rank((n+i)%3)<5){choiceMod=(n+i)%3;return;}
    }
    void upgrade(){
        if(!canMod()||rank(choiceMod)>=5)return;
        int *levels[]={&mag,&coil,&nerve};
        ++*levels[choiceMod];
        checkpoint=static_cast<Record&>(*this);dirty=true;
        hint(string(modName(choiceMod))+"   MK "+std::to_string(rank(choiceMod)+1));
    }
    void report()const{
        trace<<"Play stop "<<index+1<<" elapsed "<<elapsed<<" shots "<<shots<<" kills "<<kills
          <<" best "<<bestCombo<<" style "<<stylePoints<<" recalls "<<kit.recalls<<" parries "<<kit.parries
          <<" melee "<<kit.swings<<" boosts "<<kit.boosts<<" dashes "<<kit.dashes<<" pulls "<<kit.snares
          <<" flanks "<<flankOrders<<" retreat orders "<<coverOrders<<" held shots "<<heldShots
          <<" reflex "<<kit.stops<<" damage events "<<kit.impacts<<" live mask "<<brought<<std::endl;
    }
    void say(Line line,V where,int priority=1){
        if(!voicesOn||int(line)==kit.lastLine||phase==Phase::Won)return;
        V delta=where-player.head.p;
        float distance=length(delta);
        if(priority<2&&(distance>20||kit.quiet>0||radio>0))return;
        if(kit.caption>0||kit.quiet>0){
            if(priority>=2&&priority>=kit.priority){kit.pending=int(line);kit.priority=priority;kit.end=where;}
            return;
        }
        kit.spoke=kit.lastLine=int(line);kit.speechId=++voiceSerial;
        kit.caption=clamp(1.08f+.043f*float(strlen(phrases[kit.spoke].text)),1.55f,3.24f);
        kit.quiet=kit.caption+(priority>1?.64f:1.56f);
        kit.pan=clamp(dot(norm(delta),player.head.x),-.78f,.78f);
        kit.volume=1.21f/(1+.022f*distance);
    }
    void react(Line line,int priority=2){
        int who=-1;float nearDist=24;
        for(int j=0;j<int(drones.size());j++){
            auto &d=drones[j];
            float distance=length(d.pos-player.head.p);
            if(d.kind==Merc&&d.hp>0&&d.awake&&distance<nearDist){nearDist=distance;who=j;}
        }
        if(who>=0)say(line,drones[who].pos,priority);
    }
    // Throw a snared cell where the gauntlet points. Keep the explosion
    // on the near side of the first wall, even when aiming through a door.
    void throwCell(){
        int i=kit.carriedCell;kit.carriedCell=-1;
        if(i<0||i>=int(kit.relays.size()))return;
        Frame f=gauntlet();
        auto &cell=kit.relays[i];V src=player.left.p;
        if(!plan.sight(player.head.p,src)){cell.spent=false;return;}
        V v=-f.z;
        int j=lockOn(f,18.f,.954f);
        V to=j>=0?drones[j].pos:src+v*14.f;
        v=norm(to-src);
        float travel=plan.ray(src,v,length(to-src));
        cell.p=src+v*max(.07f,travel-.18f);
        trail(src,cell.p,1,.3f);cell.spent=false;activateRelay(i);
    }
    void enlist(){
        kit.mark=warrant();
        if(kit.mark>=0){
            // The lieutenant replaces one of the squad rather than spawning
            // behind Finch. Silk occupies the first office window.
            int seen=0;
            for(auto &d:drones)if(d.kind==Merc&&d.group==1){
                if(kit.mark==1&&d.tactic!=Overwatch)continue;
                if(kit.mark==2&&seen++<1)continue;
                d.warrant=kit.mark;d.hp=d.maxHP=kit.mark==0?38:kit.mark==4?34:26;
                d.next=1.39f;break;
            }
            if(kit.mark==2)add(Scout,route::point(-plan.side*1.82f,23.35f)+Y*3.34f,11,.55f);
        }
        kit.relays.clear();
        auto addProp=[&](V p,int kind){kit.relays.push_back({p,kind});};
        // Volatile coolant, power and arc packs sit on the exposed sides of cover.
        addProp(route::point(-plan.side*2.97f,14.84f)+Y*.66f,0);
        addProp(route::point(plan.side*3.44f,13.86f)+Y*1.57f,1);
        addProp(route::point(-plan.side*3.59f,21.93f)+Y*.68f,2);
        addProp(route::point(-plan.side*3.34f,plan.bay+5.03f)+Y*.62f,0);
        addProp(route::point(plan.side*5.87f,plan.bay+9.15f)+Y*1.11f,2);
        addProp(route::point(-plan.side*4.17f,plan.bay+2.75f)+Y*1.39f,3);
        if(auto &s=plan.sky;s){
            addProp(s.at(-2.87f,-6,.64f),0);
            addProp(s.at(2.98f,3.91f,1.47f),1);
            addProp(s.at(-5.21f,-3.07f,s.h+1.43f),2);
            addProp(s.at(-5.47f,1.65f,2*s.h+.66f),0);
        }
        if(index==0&&!project)say(Line::Start,player.head.p,2);
        if(index==74)say(Line::Last,player.head.p,3);
        else if(lowG())say(Line::Breach,player.head.p,2);
        else if(kit.mark>=0)say(Line::Marked,player.head.p,2);
    }
    void charge(float amount){if(!kit.slow)kit.reflex=sat(kit.reflex+amount*(1+nerve*.048f));}
    void trick(Trick type,string name,int points){
        auto &s=kit.style;
        if(!s.timer){s.chain=0;s.repeats=0;}
        bool different=!s.chain||type!=s.last;
        if(different){s.chain=min(8,s.chain+1);s.repeats=0;}
        else s.repeats++;
        if(s.repeats>=2)s.chain=1;
        s.last=type;s.show=1.47f;s.timer=4.26f;
        int value=points*s.chain/(s.repeats>1?2:1);
        s.label=name+"   +"+std::to_string(value);
        stylePoints+=value;bestCombo=max(bestCombo,s.chain);
        if(s.chain>=4&&different)say(Line::Chain,player.head.p,2);
    }
    void cash(const Drone&d,bool alive){
        int w=d.warrant;if(w<0)return;
        int money=warrants[w].price/(alive?1:3);
        (alive?brought:dead)|=1<<w;credits+=money;kit.mark=-1;
        hint(string(warrants[w].name)+(alive?"   ALIVE   +":"   DEAD   +")+std::to_string(money)+" CR",2.73f);
        if(alive){sound(Cue::Cash);trick(Trick::Cuff,"LIVE CARGO",750);charge(.5f);say(index%2?Line::Cash:Line::Cash2,player.head.p,4);}
        else react(Line::Down);
    }
    void harm(int i,int power,Trick kind,V impact){
        if(i<0||i>=int(drones.size()))return;
        auto &d=drones[i];
        if(!vulnerable(d)||d.kind==Panel)return;
        if(d.warrant==0&&kind==Trick::Lead)power=max(1,power/2);
        if(d.marked>0&&d.enemy())power+=2;
        if(d.kind==Merc||d.kind==Android){
            V arm=impact-d.pos,forward=norm(route::flat(player.head.p-d.pos));
            if(length(forward)<.5f)forward=Z;
            Frame actor=facing(d.pos,forward);
            d.reaction.hit({dot(actor.x,arm),arm.y,dot(actor.z,arm)},Z*min(4.6f,.8f+.194f*power));
        }
        hit=.115f;d.hurt=.09f;d.hp-=power;
        explode(impact,7,3.6f);sound(Cue::Hit);
        if(d.hp>0)return;
        if(d.kind==Cargo){damagePlayer(9);hint("BLUE IS FRIENDLY");}
        else{
            kills++;sound(Cue::Kill);pulse=.64f;
            if(d.kind==Rig)explode(d.pos,125,6);
            if(d.enemy()){
                if(nerve==5&&kit.slow)kit.slow=min(6.f,kit.slow+.43f);
                health=min(maxArmor(),health+3);cash(d,false);
                switch(kind){
                case Trick::Head:trick(kind,"DEAD CENTRE",120);break;
                case Trick::Return:trick(kind,"RETURN TRIP",240);charge(.20f);break;
                case Trick::Parry:trick(kind,"SPECIAL DELIVERY",270);charge(.20f);break;
                case Trick::Strike:trick(kind,"LIGHTS OUT",180);charge(.25f);break;
                case Trick::Finish:trick(kind,"CLOSE ACCOUNT",320);charge(.25f);break;
                case Trick::Blast:trick(kind,"BOIL OVER",195);charge(.15f);break;
                case Trick::Arc:trick(kind,"SHORT CIRCUIT",210);charge(.18f);break;
                case Trick::Air:trick(kind,"AIR MAIL",230);charge(.25f);break;
                case Trick::Pull:trick(kind,"SCRAP METAL",180);charge(.14f);break;
                case Trick::Pin:trick(kind,"RICOCHET",190);break;
                default:trick(kind,"BOUNTY",55);charge(.042f);break;
                }
                regroup(d);
                int witnesses=0;
                for(auto &u:drones)if(u.kind==Merc&&u.awake&&u.hp>0)witnesses++;
                if(witnesses==1)react(Line::Alone,1);
                else if(d.kind<=Sniper)react(Line::DroneKill,1);
                else if(d.tactic==Overwatch)react(Line::Fall,2);
                else if(kind==Trick::Head)say(Line::Head,player.head.p);
            }
        }
        if(d.kind==Merc||d.kind==Android){
            if(defeated.size()>=4)defeated.erase(defeated.begin());
            V away=norm(route::flat(d.pos-player.head.p));
            if(length(away)<.5f)away=Z;
            int id=0;
            if(physics){
                V v=away*(kind==Trick::Finish?5.21f:kind==Trick::Return?-2.6f:2.34f);
                if(kind==Trick::Blast)v=norm(d.pos-kit.flare)*4.28f;
                id=physics->fall(facing(plan.stand(d.pos),-away),v+Y*(orbital()?0.f:1.15f)+d.velocity*.42f,
                    d.kind==Android,kinetics::Strike{impact,v});
            }
            defeated.push_back({d,player.head.p-d.pos,0,id});
        }
        if(!d.disarmed&&(d.kind==Merc||d.kind==Android||d.kind==Sniper)){
            if(drops.size()>=4){
                if(physics&&drops.front().rigid)physics->retire(drops.front().rigid);
                drops.erase(drops.begin());
            }
            V foot=boots(d);
            if(d.kind==Sniper)foot.y=0;
            V loot=plan.move(foot,norm(route::flat(body()-d.pos))*.46f);
            loot.y=plan.ground(loot)+.65f;
            drops.push_back({loot,d.kind==Merc?Machine:Prism,19.f});
            if(orbital()&&physics){
                auto& q=drops.back();q.pos=q.frame.p=d.pos;
                q.rigid=physics->prop(q.pos,{.41f,.13f,.18f},2.f);
                physics->kick(q.rigid,q.pos+Y*.016f,norm(player.head.p-q.pos)*.52f);
            }
        }
        explode(d.pos,42,5.1f);drones.erase(drones.begin()+i);
    }
    void trail(V a,V b,int kind,float duration=.21f){
        if(kit.trails.size()>=32)kit.trails.erase(kit.trails.begin());
        kit.trails.push_back({a,b,duration,kind});
    }
    int relayHit(V p,V dir,float limit)const{
        int which=-1;
        for(int i=0;i<int(kit.relays.size());i++){
            auto &b=kit.relays[i];if(b.spent)continue;
            V a=b.p-p;float s=dot(a,dir);
            if(s<=0||s>=limit||length(a-dir*s)>.325f||!plan.sight(p,b.p))continue;
            which=i;limit=s;
        }
        return which;
    }
    void activateRelay(int idx){
        auto &node=kit.relays[idx];if(node.spent)return;
        node.spent=true;kit.flare=node.p;kit.glow=.41f;
        localSound(Cue::Pop,node.p);explode(node.p,73,6.25f);
        if(node.kind==1){
            kit.blackout=8;react(index%2?Line::Box:Line::Light);
            hint("GRID DOWN   /   THERMAL SIGHT",1.8f);
            return;
        }
        if(node.kind==3){
            kit.shock=10;kit.sentry=node.p;kit.autoFire=.04f;hint("SENTRY   /   FRIENDLY   10 S");return;
        }
        bool arc=node.kind==2;
        if(!arc&&length(player.head.p-node.p)<2.7f&&plan.sight(player.head.p,node.p)&&!guarding)damagePlayer(8);
        for(int j=int(drones.size())-1;j>=0;j--){
            auto &d=drones[j];
            float dist=length(d.pos-node.p);
            if(!d.enemy()||dist>(arc?6.87f:5.05f)||!plan.sight(node.p,d.pos))continue;
            V at=d.pos;
            if(arc){d.stun=2.34f;trail(node.p,at,2,.38f);}
            harm(j,arc?(d.kind==Android?31:12):int(39.f-4.4f*dist),arc?Trick::Arc:Trick::Blast,at);
        }
        if(arc)say(Line::Shock,node.p,2);else react(Line::Panic);
    }
    // Use the same clipped segment for the preview and the damage query.
    V returnEnd(V p)const{
        V aim=muzzle()-p;return p+norm(aim)*plan.ray(p,norm(aim),length(aim));
    }
    bool returnHit(const Drone&d,V p,V q)const{
        V v=q-p;float t=sat(dot(d.pos-p,v)/max(.0001f,dot(v,v)));
        V delta=p+v*t-d.pos;
        if(d.kind==Merc||d.kind==Android)delta.y*=.54f;
        return length(delta)<d.radius+.089f&&plan.sight(p+v*t,d.pos);
    }
    void recall(){
        if(kit.rounds.empty()||!plan.sight(player.head.p,muzzle()))return;
        int before=kills;kit.recalls++;pulse=.62f;sound(Cue::Magnet);
        react(kit.recalls%2?Line::Return:Line::Return2);
        for(auto &a:kit.rounds){
            V p=a.p,q=returnEnd(p);
            trail(p,q,0);explode(q,4,1.4f);
            for(int j=int(drones.size())-1;j>=0;j--){
                auto &d=drones[j];
                if(!d.enemy()||!returnHit(d,p,q))continue;
                bool heavy=(d.kind==Android||d.warrant==0);
                if(mag>=4)d.stun=max(.72f,d.stun);
                harm(j,11+mag+(mag>=3&&heavy?6:0),Trick::Return,d.pos);
            }
            if(mag>=5){
                explode(p,14,2.62f);
                for(int j=int(drones.size())-1;j>=0;j--){
                    auto &d=drones[j];
                    if(d.enemy()&&length(d.pos-p)<2.72f&&plan.sight(p,d.pos))harm(j,8,Trick::Blast,d.pos);
                }
            }
            int box=relayHit(p,norm(q-p),length(q-p));
            if(box>=0)activateRelay(box);
        }
        kit.rounds.clear();
        if(kills-before>=2){trick(Trick::Pin,"DOUBLE BACK",355);charge(.4f);}
        if(kills>before&&!kit.quiet)say(Line::Recall,player.head.p);
    }
    int lockOn(Frame hand,float reach,float cone=.955f)const{
        float best=1000;int target=-1;
        if(!plan.sight(player.head.p,hand.p))return -1;
        for(int j=0;j<int(drones.size());j++){
            auto &d=drones[j];V v=d.pos-hand.p;
            float distance=length(v),alignment=dot(norm(v),-hand.z);
            if(!d.enemy()||!vulnerable(d)||distance>reach||alignment<cone||
                !plan.sight(hand.p,d.pos)||!plan.sight(player.head.p,d.pos))continue;
            float k=distance+(1-alignment)*98;
            if(k<best){best=k;target=j;}
        }
        return target;
    }
    void sendBack(){
        Frame f=gauntlet();V start=player.left.p;
        if(!plan.sight(player.head.p,start))return;
        int j=lockOn(f,27,.90f);
        V stop=j<0?start-f.z*plan.ray(start,-f.z,23):drones[j].pos;
        if(!plan.sight(start,stop))stop=start+norm(stop-start)*plan.ray(start,norm(stop-start),length(stop-start));
        else if(j>=0)harm(j,17+int(kit.catchPower)+coil,Trick::Parry,stop);
        trail(start,stop,2);explode(stop,14,3.46f);sound(Cue::Lightgun);
        kit.catchPower=0;kit.catchLife=0;pulse=.68f;react(Line::Reverse);
    }
    void magnet(){
        if(kit.tether>0)return;
        Frame hand=gauntlet();V palm=player.left.p;
        if(!plan.sight(player.head.p,palm)||!plan.sight(player.head.p,hand.p))return;
        int j=lockOn(hand,10.75f+coil*1.55f,.948f);
        float dmax=j<0?19.f:length(drones[j].pos-hand.p);
        int drop=-1;
        for(int i=0;i<int(drops.size());i++){
            V q=drops[i].pos-hand.p;
            if(length(q)<min(12.f+coil,dmax)&&dot(norm(q),-hand.z)>.975f&&plan.sight(palm,drops[i].pos)){
                drop=i;dmax=length(q);
            }
        }
        if(drop>=0){
            trail(drops[drop].pos,palm,1,.37f);
            carried=drops[drop].weapon;ammo=capacity(carried);draw(carried);
            if(physics&&drops[drop].rigid)physics->retire(drops[drop].rigid);
            drops.erase(drops.begin()+drop);kit.tether=.56f;kit.snares++;say(Line::Loot,player.head.p);
            return;
        }
        float limit=plan.ray(hand.p,-hand.z,11.f+coil);
        int box=relayHit(hand.p,-hand.z,limit);
        if(box>=0&&length(kit.relays[box].p-hand.p)<dmax){
            auto &item=kit.relays[box];trail(palm,item.p,1,.29f);kit.tether=1;
            if(item.kind==1||item.kind==3)activateRelay(box);
            else {
                sound(Cue::Grapple);kit.carriedCell=box;kit.snares++;item.spent=true;
                hint("RELEASE   /   THROW",1.3f);
            }
            return;
        }
        if(j<0){
            if(!launchRoute())hint("AIM AT A GUN   /   DRONE   /   DROP",1.05f);
            return;
        }
        auto &d=drones[j];V at=d.pos;
        if(!plan.sight(palm,at))return;
        trail(at,palm,1,.315f);sound(Cue::Grapple);kit.snares++;pulse=.43f;kit.tether=max(.45f,1.18f-.13f*coil);
        if(d.kind==Rig){d.marked=2.85f;harm(j,5,Trick::Pull,at);return;}
        wake(d);
        if(d.warrant>=0&&(d.stun>0||d.hp*2<=d.maxHP)&&length(at-player.head.p)<5.62f){
            cash(d,true);explode(at,31,2.7f);drones.erase(drones.begin()+j);return;
        }
        d.stun=2.47f+.17f*coil;d.line=false;d.next=1.23f;
        if(coil>=4)for(auto &u:drones)if(&u!=&d&&u.enemy()&&length(u.pos-at)<3&&plan.sight(at,u.pos)){
            u.stun=1.44f;trail(at,u.pos,2);
        }
        if(d.kind==Merc&&!d.disarmed){
            d.disarmed=true;carried=Machine;ammo=capacity(carried);draw(carried);
            trick(Trick::Pull,"REPOSSESSION",135);
            say(index%2?Line::Steal:Line::Steal2,at,3);
            if(d.warrant>=0&&drill<0)hint("GET WITHIN 5 M   /   PULL AGAIN TO CUFF",2.38f);
            return;
        }
        if(d.kind<=Sniper){
            // Pull the drone clear of its patrol, then discharge its battery.
            V q=at+norm(palm-at)*min(3.72f,max(0.f,length(palm-at)-1.32f));
            d.pos=q;harm(j,d.hp,Trick::Pull,q);explode(q,31,4);
            for(int i=int(drones.size())-1;i>=0;i--){
                auto &u=drones[i];if(!u.enemy()||length(u.pos-q)>3.72f||!plan.sight(q,u.pos))continue;
                trail(q,u.pos,2);harm(i,15,Trick::Arc,u.pos);
            }
            return;
        }
        V base=boots(d),toward=norm(route::flat(body()-base));
        V close=plan.move(base,toward*min(3.3f,max(0.f,route::range(body(),base)-1.2f)));
        d.pos=plan.stand(close)+Y*(d.kind==Android?1.37f:1.24f);
        d.jam=3.05f;d.marked=3.1f;
        if(d.warrant>=0)say(Line::Stun,at,3);
        else say(d.kind==Android?Line::Shock:Line::Unarmed,at);
        trick(Trick::Pull,"OFF BALANCE",80);
    }
    void strike(){
        if(kit.knock>0)return;
        Frame hand=player.vr?player.gun:player.head;
        int j=lockOn(hand,player.vr?1.45f:2.09f,.29f);
        if(j<0&&player.offHand)j=lockOn(player.left,1.38f,.27f);
        kit.swing=.324f;kit.knock=.57f;kit.swings++;
        if(j<0){sound(Cue::Foot);return;}
        auto &d=drones[j];V hitPoint=d.pos;
        bool finishing=d.hp*2<=d.maxHP||d.stun>0;
        if(d.warrant>=0&&finishing){cash(d,true);explode(hitPoint,31,2);drones.erase(drones.begin()+j);return;}
        if(d.kind==Merc||d.kind==Android){
            V boot=boots(d);V next=plan.move(boot,norm(route::flat(boot-body()))*1.18f);
            d.pos=plan.stand(next)+Y*(d.kind==Merc?1.24f:1.37f);
            d.stun=1.28f;d.line=false;
        }
        d.marked=1.75f;energy=sat(energy+(coil>=3?.59f:.26f));sound(Cue::Knuckle);pulse=.91f;
        harm(j,finishing&&d.kind!=Rig?d.hp:10,finishing?Trick::Finish:Trick::Strike,hitPoint);
        if(finishing){
            say(index%2?Line::Kick:Line::Close,player.head.p,2);
            if(coil>=5)for(int i=int(drones.size())-1;i>=0;i--){
                auto &u=drones[i];
                if(!u.enemy()||length(u.pos-hitPoint)>4.26f||!plan.sight(hitPoint,u.pos))continue;
                trail(hitPoint,u.pos,2);harm(i,14,Trick::Arc,u.pos);
            }
        }
    }
    bool roomAt(V foot,float h)const{
        V base=plan.stand(foot);
        return plan.ray(base+Y*.25f,Y,2.1f+h)>1.66f+h&&plan.lens(base+Y*(1.83f+h));
    }
    static float ease(float x){x=sat(x);return x*x*(3-2*x);}
    V itinerary(float t)const{
        float top=max(kit.start.y,kit.finish.y)+1.31f;
        float blend=ease((t-.31f)/.42f);
        V p=lerp(kit.start,kit.finish,blend);
        p.y=std::lerp(kit.start.y,top,ease(t/.31f))+(kit.finish.y-top)*ease((t-.73f)/.27f);
        if(kit.flight==3)p.y+=.1f*sinf(t*pi*4);
        return p;
    }
    bool launchRoute(){
        auto &s=plan.sky;
        if(!s||comfort==Mode::Comfort||kit.fuel<.52f||kit.flight||kit.lift>.05f)return false;
        V here=body(),goal{};
        float v=s.v(here);
        if(here.y<.1f&&v>-10.65f&&v< -s.width*.5f-.71f&&fabsf(here.x)<1.46f)goal=s.high;
        else if(s.bridge(here)&&fabsf(here.y-s.h)<.1f&&fabsf(here.x)<2.39f){
            float side=dot(-player.head.z,X)*s.hand;
            goal=s.at(side>.18f?4.46f:-4.48f,-1.12f,2*s.h);
        }else if(here.y>s.h*1.99f&&fabsf(here.x)<5.51f&&fabsf(v)<3.74f)goal=s.high;
        else return false;
        if(!plan.free(goal))return false;
        for(auto &d:drones)if(d.enemy()&&length(boots(d)-goal)<.72f)return false;
        kit.start=here;kit.finish=goal;kit.progress=0;
        kit.flight=act()+2;
        // Sweep the whole route before takeoff, including the parapet and
        // the upright player's head. A bad line leaves the pack available.
        for(int i=0;i<=72;i++){
            V q=itinerary(i/72.f);
            for(auto &piece:s.pieces)if(piece.inside(q,.178f)&&q.y+.043f<piece.p.y+piece.h&&q.y+1.81f>piece.p.y){
                kit.flight=0;return false;
            }
            if(!plan.lens(q+Y*1.72f)){kit.flight=0;return false;}
        }
        kit.duration=act()==1?3.03f:1.79f;
        if(comfort==Mode::Extreme)kit.duration*=.73f;
        kit.fuel-=.52f;kit.boosts++;sound(Cue::Jet);kit.vy=kit.dash=0;
        if(act()==1)say(kit.boosts==1?Line::Chase:Line::Taxi,player.head.p,3);
        else if(act()==0&&!kit.broken){
            kit.broken=true;kit.shatter=2.6f;kit.breakAt=s.at(0,4.61f,s.h+4.25f);
            say(Line::Break,player.head.p,2);localSound(Cue::Pop,kit.breakAt);
            explode(kit.breakAt,59,6);
        }
        else react(Line::Jet);
        return true;
    }
    void movePack(const Pilot &in,float dt){
        if(kit.flight){
            float u=sat(kit.progress+=dt/kit.duration);
            V last=itinerary(u);
            offset+=last-body();
            if(u>=1){kit.flight=0;kit.progress=0;sound(Cue::Boot);guideClock=0;}
            return;
        }
        if(in.jet&&!kit.previous.jet&&!kit.lift&&kit.fuel>=.28f){
            if(launchRoute())return;
            if(comfort==Mode::Comfort){hint("COMFORT   /   DASH ONLY");return;}
            kit.vy=lowG()?3.98f:comfort==Mode::Extreme?9.05f:6.71f;
            kit.fuel-=.28f;kit.boosts++;sound(Cue::Jet);react(Line::Jet);
        }
        if(kit.lift>0||kit.vy>0){
            float grav=lowG()?3.75f:11.31f;
            kit.vy-=grav*dt;
            if(in.jet&&kit.vy<=0&&kit.fuel>0){
                kit.vy=0;kit.fuel=max(0.f,kit.fuel-dt*(lowG()?.16f:.448f));
            }
            float h=max(0.f,kit.lift+dt*kit.vy);
            if(h>kit.lift&&!roomAt(body(),h)){kit.vy=0;h=kit.lift;}
            if(h<=0){sound(Cue::Boot);kit.vy=0;}
            kit.lift=h;
        }else kit.fuel=sat(kit.fuel+dt*.242f);
        if(in.dash&&!kit.previous.dash&&kit.fuel>=.23f&&!kit.dash){
            V f=norm(route::flat(-player.head.z));
            V dir=f*in.advance+cross(f,Y)*in.strafe;
            kit.surge=length(dir)<.1f?f:norm(dir);kit.dash=.347f;
            kit.fuel-=.23f;kit.dashes++;sound(Cue::Jet);
        }
    }
    void controls(const Pilot &in,float dt){
        bool carrying=carryItem(in,dt);
        if(orbital())weightless(in,dt);else movePack(in,dt);
        if(in.reflex&&!kit.previous.reflex&&!kit.slow){
            if(kit.reflex>=.499f){
                kit.slow=(3.86f+nerve*.42f)*kit.reflex;
                kit.reflex=0;kit.stops++;sound(Cue::TimeIn);pulse=.64f;
                if(!kit.quiet)say(Line::Speed,player.head.p);
            }else hint("REFLEX   /   EARN 50 PCT");
        }
        if(!in.guard&&kit.catchPower)sendBack();
        if(!in.recall&&kit.previous.recall){
            if(!kit.rounds.empty())recall();else kit.spin=.56f;
        }
        if(!carrying&&in.pull&&!kit.previous.pull)magnet();
        if(!in.pull&&kit.carriedCell>=0)throwCell();
        if((in.smash&&!kit.previous.smash)||in.gesture)strike();
        if(plan.sky){
            if(!kit.open&&plan.sky.bridge(body())&&offset.y<1){kit.open=true;react(Line::Window);}
            if(!kit.arrived&&offset.y>plan.sky.h*1.97f&&!kit.flight){kit.arrived=true;react(Line::Roof);}
        }
        kit.valid=true;kit.previous=in;
    }
    void tickKit(float dt,float world){
        auto decay=[dt](float &q){q=max(0.f,q-dt);};
        float previous=kit.shatter;
        kit.shatter=max(0.f,kit.shatter-world);
        if(fighting()&&previous>1.22f&&kit.shatter<=1.22f){
            V street=kit.breakAt;street.y=1.1f;
            localSound(Cue::Pop,street);explode(street,50,4.75f);
            for(int i=int(drones.size())-1;i>=0;i--){
                auto &d=drones[i];if(!d.enemy()||length(d.pos-street)>4.f||!plan.sight(street,d.pos))continue;
                harm(i,29,Trick::Blast,d.pos);
            }
        }
        if(kit.shock>0){
            kit.shock=max(0.f,kit.shock-world);kit.autoFire-=world;
            if(fighting()&&kit.autoFire<=0){
                kit.autoFire=.42f;
                for(int i=0;i<int(drones.size());i++){
                    auto &d=drones[i];
                    if(!d.enemy()||length(d.pos-kit.sentry)>14||!plan.sight(kit.sentry,d.pos))continue;
                    trail(kit.sentry,d.pos,2);localSound(Cue::Lightgun,kit.sentry);
                    harm(i,6,Trick::Arc,d.pos);break;
                }
            }
        }
        decay(kit.style.timer);decay(kit.style.show);decay(kit.combat);
        decay(kit.caption);decay(kit.quiet);decay(kit.glow);decay(kit.blackout);
        decay(kit.tether);decay(kit.swing);decay(kit.spin);decay(kit.knock);decay(kit.dash);decay(kit.catchLife);
        if(!kit.catchLife)kit.catchPower=0;
        if(kit.slow){decay(kit.slow);if(!kit.slow)sound(Cue::TimeOut);}
        for(auto &a:kit.rounds)a.life-=world;
        for(auto &a:kit.trails)a.life-=dt;
        std::erase_if(kit.rounds,[](auto &a){return a.life<=0;});
        std::erase_if(kit.trails,[](auto &a){return a.life<=0;});
        if(kit.pending>=0&&!kit.quiet){
            int p=kit.pending;kit.pending=-1;kit.priority=0;say(Line(p),kit.end,2);
        }
    }
