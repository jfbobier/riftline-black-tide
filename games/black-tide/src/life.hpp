// SPDX-License-Identifier: MIT
// Included in Game. The ambient routines never consume combat RNG.
    struct Resident {
        rift::sdk::ambient::Witness mind;
        V home{},shelter{};
        bool clerk;
        int stall,skin;
        float seed,steps=0;
        V here()const{return lerp(home,shelter,mind.travel);}
    };
    struct StreetLife {
        vector<Resident> people;
        rift::sdk::Cadence vision{};
        float shutter[2]{},purchase[2]{};
        int sales=0,warnings=0;
    } life;
    bool streetLife()const{return tuning.activity&&drill<0;}
    bool cityLife()const{return streetLife()&&!smelter()&&act()!=2;}
    static float stallZ(int shop){return -2.17f-4.83f*shop;}
    int marketSide(int shop)const{return (index+shop)%2?1:-1;}
    bool tradingPost(int row,int side)const{
        return cityLife()&&act()==1&&(row==1||row==2)&&side==marketSide(row-1);
    }
    float trade(int shop)const{
        return rift::sdk::ambient::phase(time,5.8f+shop*.94f,shop*.47f+slot()*.135f);
    }
    void openShops(){
        life={};
        if(!cityLife()||act()!=1)return;
        for(int j=0;j<2;j++){
            float s=float(marketSide(j));
            life.purchase[j]=trade(j);
            for(int person=0;person<2;person++){
                bool clerk=!person;
                V home={s*4.78f+(clerk?.052f:-.052f),.016f,stallZ(j)+(clerk?-.535f:.535f)};
                V cover={s*4.61f,.016f,stallZ(j)+(clerk?-1.55f:1.55f)};
                int skin=clerk?(j?1:0):2;
                if(j&&slot()%2==0)skin=clerk?2:1;
                life.people.push_back({{},home,cover,clerk,j,skin,.14f*(j+person*2)+.041f*slot()});
            }
        }
    }
    static V shopEar(V p){
        // Street edge of the non-walkable shop apron.
        p.x=copysignf(3.84f,p.x);p.y=1.53f;return p;
    }
    void warnResident(Resident& r,V from){
        if(r.mind.notice(from,.34f+r.seed*.57f,5.4f+r.seed*3)){
            ++life.warnings;
            if(r.clerk)localSound(Cue::Shutter,shopEar(r.home),.68f);
        }
    }
    void gunNoise(V source){
        for(auto& r:life.people){
            V ear=shopEar(r.home);
            if(length(ear-source)<(plan.sight(ear,source)?14.f:6.f))warnResident(r,source);
        }
    }
    int trafficCount()const{return cityLife()?(tuning.low?4:7):0;}
    Frame aircar(int j,float at)const{
        float sign=j%2?-1.f:1.f,span=j==0?19.f:40.f;
        float y=j==0?(act()==1?5.97f:6.54f):(plan.sky?13.65f:9.1f)+(j%3)*2.06f;
        float z=j==0?-11.83f:j<4?-18.9f-3.6f*j:-plan.bay-4.3f*(j-4);
        float lap=(2*span)/(5.8f+j*.73f);
        rift::sdk::ambient::Lane lane{{-sign*span,y,z},{sign*span,y+1.57f,z-1.51f},
                  {0,-1.12f,.37f},lap,lap,j*.37f+(j?.21f:.28f)+.117f*slot()};
        auto transit=lane.sample(at);
        return facing(transit.position,norm(transit.velocity)).rotateZ(.07f*sinf(at*.87f+j));
    }
    V servicePoint(int j)const{
        float sign=j%2?-plan.side:plan.side;
        return {sign*3.72f,j==0&&!orbital()?.025f:2.32f,j==0?-4.48f:j==1?-10.9f:-plan.bay-7.71f};
    }
    int robotCount()const{return streetLife()?3:0;}
    float taskPhase(int j,float at)const{
        return rift::sdk::ambient::phase(at,7.35f+j*1.31f,j*.43f+.037f*index);
    }
    float welding(int j)const{
        float t=taskPhase(j,time);
        return rift::sdk::ambient::window(t,.32f,.35f,.55f,.57f)*(.6f+.4f*sinf(45*time+4*j));
    }
    void updateLife(float dt){
        namespace live=rift::sdk::ambient;
        if(!streetLife()||!fighting()||!(dt>0))return;
        bool see=!life.people.empty()&&life.vision.due(dt,tuning.low?6.f:10.f);
        for(auto& r:life.people){
            if(see){
                V eye=shopEar(r.here()),gaze=norm(V{-copysignf(.48f,eye.x),0,r.clerk?1.f:-1.f});
                for(auto& d:drones){
                    if(!d.enemy()||!d.awake||d.hp<=0||d.stun>.5f)continue;
                    if(live::perceives(eye,gaze,d.pos,d.line?9.f:6.2f,d.line?-.12f:.32f,
                        [&](V a,V b){return plan.sight(a,b);})){
                        warnResident(r,d.pos);break;
                    }
                }
            }
            float before=r.mind.travel,meters=length(r.home-r.shelter);
            r.mind.step(dt,meters,2.59f,.88f);
            r.steps+=fabsf(before-r.mind.travel)*meters;
        }
        for(int i=0;i<int(life.people.size());i+=2){
            auto& a=life.people[i];auto& b=life.people[i+1];
            int j=a.stall;
            // Once one person flinches, their partner hears the warning even
            // when the counter or a crate blocks the second line of sight.
            auto signal=[&](Resident& from,Resident& to){
                if(from.mind.state==live::Activity::Escape&&to.mind.state==live::Activity::Work)
                    warnResident(to,from.mind.danger);
            };
            signal(a,b);signal(b,a);
            float target=min(a.mind.travel,b.mind.travel);
            auto& shutter=life.shutter[j];
            shutter+=clamp(target-shutter,-dt*.74f,dt*1.78f);
            float u=trade(j);
            if(a.mind.state==live::Activity::Work&&b.mind.state==live::Activity::Work&&
               life.purchase[j]<.47f&&u>=.47f){
                ++life.sales;localSound(Cue::Till,shopEar(a.home),.58f);
            }
            life.purchase[j]=u;
        }
        if(trafficCount()){
            V now=aircar(0,time).p,previous=aircar(0,time-dt).p;
            if(previous.x< -3&&now.x>=-3&&length(now-player.head.p)<20)
                localSound(Cue::Flyby,now,.82f);
        }
        for(int i=0;i<robotCount();i++){
            V p=servicePoint(i);
            float start=i||orbital()?.32f:.08f;
            if(length(p-player.head.p)<12&&taskPhase(i,time-dt)<start&&taskPhase(i,time)>=start)
                localSound(Cue::Servo,p,.49f);
        }
    }
