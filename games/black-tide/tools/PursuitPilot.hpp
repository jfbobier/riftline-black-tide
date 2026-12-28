// SPDX-License-Identifier: MIT
#pragma once
#include "../src/game.hpp"
// Uses the six playable lessons through ordinary Pilot events. Only the
// trainer changes the arena. No AI, shot, score or position overrides.
struct Take {
    Game g;
    float age=0,yaw=0,pitch=0;
    int completed=0;
    bool done()const{return completed==6;}
    Take(){g.beginDrill(0);}
    void tick(float dt){
        age+=dt;
        float t=age;
        int lesson=g.drill;
        float end[]={6.42f,5.96f,6.86f,6.4f,10.63f,5.27f};
        bool next=t>=end[lesson];
        if(next){
            trace<<"Drill "<<lesson+1<<" passed "<<g.wonDrill<<" at "<<t<<" score "<<g.stylePoints<<std::endl;
            if(g.wonDrill)completed++;
            else throw std::runtime_error("Missed exercise "+std::to_string(lesson+1));
            if(done())return;
            age=0;
        }
        float a=0,b=-.046f;
        if(lesson==0)b=t<.94f?.137f:t<3?-.061f:-.025f;
        if(lesson==1&&!g.drones.empty()){
            V v=g.drones[0].pos-g.player.head.p;
            a=atan2f(-v.x,-v.z);b=atan2f(v.y,hypotf(v.x,v.z));
        }
        if(lesson==2){a=-.046f;b=t<4.5f?-.097f:-.17f;}
        if(lesson==3){b=t<1.9f?.068f:t<4?-.204f:.07f;}
        if(lesson==4){
            a=t<1.3f?-.41f:t<4.5f?.07f:t<8.8f?.56f:2.32f;
            b=t<1.3f?.411f:t<2.6f?.18f:t<5.f?-.15f:t<7.f?.11f:-.38f;
        }
        if(lesson==5)b=-.238f;
        yaw+=clamp((a-yaw)*.179f,-dt*1.75f,dt*1.75f);
        pitch+=clamp((b-pitch)*.213f,-dt*1.33f,dt*1.33f);
        auto p=mousePilot(yaw,pitch,g.time);
        auto at=[&](float start){return t>=start&&t<start+.096f;};
        if(next)p.swap=true;
        else switch(lesson){
        case 0:p.fire=at(1.66f)||at(2.34f);p.recall=t>2.91f&&t<4.36f;break;
        case 1:p.guard=g.kit.catchPower?g.kit.catchLife>2.19f:!g.bolts.empty()&&length(g.bolts.front().pos-g.player.head.p)<1.82f;break;
        case 2:p.pull=at(1.72f)||at(3.71f);break;
        case 3:p.reflex=at(1.57f);p.fire=at(3.33f);break;
        case 4:p.jet=at(1.53f)||at(5.27f);break;
        case 5:p.smash=at(1.24f)||at(2.75f);p.advance=t>1.7f&&t<2.27f?.77f:0;break;
        }
        g.update(dt,p);
    }
};
