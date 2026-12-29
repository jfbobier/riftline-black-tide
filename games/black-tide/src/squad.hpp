// SPDX-License-Identifier: MIT
// Included in Game. Gather observations before worker jobs read the plan.
    rift::sdk::Cadence commandClock;
    rift::sdk::tactics::Contact reports[3]{};
    int flankOrders=0,heldShots=0,coverOrders=0;
    void updateOrders(float dt){
        using namespace rift::sdk::tactics;
        for(auto& memory:reports)memory.elapse(dt);
        if(!commandClock.due(dt,5))return;
        for(int group=0;group<3;++group){
            auto& memory=reports[group];
            std::array<Drone*,16> actors{};
            std::array<Member,16> members{};
            std::array<Order,16> orders{};
            size_t n=0;bool observed=false,heard=false;
            for(auto& d:drones){
                if(!d.awake||d.group!=group||d.stun>0||d.hp<=0||!d.enemy())continue;
                bool human=d.kind==Merc;
                float dist=length(d.pos-player.head.p);
                bool sees=dist<21&&!(kit.blackout>0&&human&&dist>4)&&
                    plan.sight(d.pos+Y*.14f,player.head.p);
                observed|=sees;
                heard|=(sinceShot<.24f&&dist<12.f)||(d.alertAge<.31f&&dist<8.f)||
                       (dist<5.2f&&(fabsf(player.advance)+fabsf(player.strafe)>.51f));
                if(n==actors.size()||(!human&&d.kind!=Android))continue;
                actors[n]=&d;
                members[n++]={d.pos,float(d.hp)/max(1,d.maxHP),d.next+(d.kind==Android?3.4f:0),sees,d.tactic==Overwatch,
                              !d.disarmed&&!d.jam,d.order.task};
            }
            if(observed)memory.see(player.head.p);
            else if(heard){
                V soundOrigin=body();
                soundOrigin.x=roundf(soundOrigin.x/2)*2;soundOrigin.z=roundf(soundOrigin.z/2)*2;
                memory.hear(soundOrigin);
            }
            if(!n)continue;
            coordinate(memory,{members.data(),n},{orders.data(),n});
            for(size_t i=0;i<n;++i){
                auto& d=*actors[i];
                auto task=orders[i].task;
                if(task!=d.order.task){
                    if(task==Task::flankLeft||task==Task::flankRight){
                        ++flankOrders;
                        if(d.kind==Merc&&d.alertAge>2&&!kit.quiet)
                            say(task==Task::flankLeft?Line::Flank:Line::FlankR,d.pos,1);
                    }
                    if(task==Task::withdraw)++coverOrders;
                    // Replan on the next authored decision tick.
                }
                d.order=orders[i];
            }
        }
    }
    bool coordinated(Drone& d,bool sees,float distance){
        using namespace rift::sdk::tactics;
        if(d.group<0||d.group>=3||d.tactic==Overwatch||d.disarmed||d.alertAge<.23f)return false;
        const auto& contact=reports[d.group];
        auto task=d.order.task;
        if(!contact.known()||task==Task::hold){
            if(sees)return false;
            d.waypoint=d.destination=plan.stand(d.home);d.waypoint=waypoint(boots(d),d.destination);
            d.think=.32f;return true;
        }
        V here=plan.stand(boots(d)),goal=plan.stand(d.order.goal);
        auto steer=[&](V next){
            if(!plan.free(next,.35f)){
                // Avoid snapping past bulkheads into disconnected space.
                V fallback=plan.stand(contact.point);
                for(float t:{.25f,.5f,.75f,1.f}){
                    V test=plan.stand(lerp(next,fallback,t));
                    if(plan.free(test,.35f)){next=test;break;}
                }
                if(!plan.free(next,.35f))next=plan.nearest(next);
            }
            d.destination=plan.stand(next);d.waypoint=waypoint(here,d.destination);d.think=.26f;
            return true;
        };
        // The arrival corridor has a closed rear wall and two narrow
        // shoulders. Keep the assigned lane as the squad centre moves.
        if(d.group==0&&(d.tactic==Left||d.tactic==Right)&&!plan.sky&&
           contact.visual&&contact.age<.45f&&task!=Task::withdraw&&contact.point.z> -18.f){
            if(sees)return false; // authored intercept and commitment
            V lane=contact.point+V{d.tactic==Left?-2.96f:2.96f,0,1.56f};
            lane.z=min(lane.z,2.05f);
            lane.x=clamp(lane.x,-3.42f,3.42f);
            return steer(lane);
        }
        if(!sees&&d.tactic==Hidden&&route::range(here,d.home)<2.5f){
            for(float side:{d.home.x>0?-1.f:1.f,d.home.x>0?1.f:-1.f}){
                V edge=plan.stand(d.home+X*(side*1.61f)+Z*.21f);
                if(plan.free(edge,.38f)&&plan.sight(edge+Y*1.34f,contact.point))return steer(edge);
            }
        }
        if(task==Task::search||!sees)return steer(goal);
        if(distance<3.f)return false;
        if(task==Task::flankLeft||task==Task::flankRight){
            if(route::range(here,goal)<.68f)return steer(here);
            return steer(goal);
        }
        if(task==Task::withdraw||(task==Task::support&&d.next>2.75f&&d.alertAge>2.f)){
            Cover best;
            auto consider=[&](V p){
                p=plan.stand(p);
                if(!plan.free(p,.38f)||!plan.walk(here,p)||fabsf(p.y-here.y)>.55f)return;
                V eye=p+Y*1.21f;
                bool hidden=!plan.sight(eye,contact.point);
                if(!hidden)return;
                bool peek=false;
                for(float dir:{-1.f,1.f}){
                    V side=p+X*dir*.92f;
                    if(plan.free(side)&&plan.walk(p,side)&&plan.sight(side+Y*1.44f,contact.point))peek=true;
                }
                best.consider(p,here,goal,true,peek);
            };
            consider(d.home);
            for(int i=0;i<8;++i){
                float angle=pi*.25f*i;
                consider(here+V{cosf(angle),0,sinf(angle)}*2.1f);
            }
            if(best)return steer(best.position);
            if(task==Task::withdraw&&distance<8.f)return steer(goal);
        }
        if(task==Task::support&&d.kind!=Android&&distance<10.f&&d.next<1.8f)return steer(here);
        return false;
    }
    bool blockedByAlly(const Drone& shooter,V from,V aim)const{
        for(auto& other:drones){
            if(&shooter==&other||!other.enemy()||other.hp<=0)continue;
            if(rift::sdk::tactics::obstructs(from,aim,other.pos,other.radius+.11f))return true;
        }
        return false;
    }
