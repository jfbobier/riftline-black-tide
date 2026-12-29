// SPDX-License-Identifier: MIT
// Game owns the semantics of each prop. Read poses only after join.
    enum Fixture {Case,GlassPane,Cylinder,Stamp};
    struct Item {
        int key;Fixture type;V size;kinetics::PropPose pose;
        float thrown=0;bool alive=true;
    };
    vector<Item> items;
    int handItem=0;
    float pressDelay=0;
    V lastPalm{};
    vector<rift::sdk::Fabric> sheets;
    V fieldGravity()const{return orbital()?V{}:Y*(lowG()?-3.75f:-9.81f);}
    static float stampY(float time){return 1.72f+1.38f*cosf(time*1.47f);}
    void setStage(){
        items.clear();sheets.clear();handItem=0;pressDelay=0;
        if(!physics||drill>=0)return;
        physics->gravity(fieldGravity());
        auto place=[&](Fixture kind,V at,V size,float mass){
            if(!plan.free(at,.43f)){
                at=plan.move({0,0,at.z},route::flat(at));
                if(!plan.free(at,.43f))return;
                at.y=kind==Stamp?stampY(time):kind==GlassPane?1.05f:orbital()?1.34f:size.y*.52f;
            }
            int key=physics->prop(at,size,mass,kind==GlassPane||kind==Stamp);
            items.push_back({key,kind,size,{{at},{}}});
        };
        float side=plan.side;
        place(Case,{-side*1.42f,orbital()?1.19f:.24f,-1.79f},{.57f,.45f,.42f},4.1f);
        place(Cylinder,{side*2.89f,orbital()?1.34f:.48f,-6.13f},{.38f,.9f,.38f},5.1f);
        place(GlassPane,{-side*3.25f,1.05f,-9.93f},{.76f,2.1f,.066f},3.8f);
        place(Case,{-side*2.86f,orbital()?1.5f:.24f,-18.35f},{.57f,.45f,.42f},4.1f);
        place(Cylinder,{side*2.67f,orbital()?1.05f:.48f,-plan.bay-4.f},{.38f,.9f,.38f},5.1f);
        if(smelter())place(Stamp,{side*2.58f,stampY(time),-12.5f},{1.44f,.42f,1.31f},150);
        for(auto& q:items)if(orbital()&&q.type!=GlassPane)
            physics->kick(q.key,q.pose.pose.p+Y*.07f,{side*.043f,.033f,-.095f});
        if(tuning.cloth){
            for(float z:{-6.76f,-18.8f,-plan.bay-8.6f}){
                V upper={side*3.35f,3.32f,z};
                sheets.emplace_back().reset(upper,X*(-side*.74f),-Y*1.31f,tuning.low?5:8,tuning.low?7:11);
                side=-side;
            }
        }
    }
    // Slab intersection in local space works on tumbling objects too.
    int itemHit(V from,V dir,float& distance)const{
        int best=-1;
        for(int j=0;j<int(items.size());j++){
            const Item& item=items[j];if(!item.alive)continue;
            auto& f=item.pose.pose;V d=from-f.p;
            float a=.001f,b=distance;
            auto slab=[&](V axis,float size){
                float o=dot(d,axis),v=dot(dir,axis);
                if(fabsf(v)<.00001f)return fabsf(o)<=size*.5f;
                float t=-o/v,r=size*.5f/fabsf(v);
                a=max(a,t-r);b=min(b,t+r);return a<b;
            };
            if(slab(f.x,item.size.x)&&slab(f.y,item.size.y)&&slab(f.z,item.size.z)){
                best=j;distance=a;
            }
        }
        return best;
    }
    void breakItem(int slotIndex,V hitAt,V dir,bool hostile=false){
        auto& item=items[slotIndex];
        if(!item.alive||!physics)return;
        if(item.type==Stamp||item.type==Case){
            if(item.type==Case)physics->kick(item.key,hitAt,dir*(hostile?.71f:2.25f));
            explode(hitAt,6,1.72f);return;
        }
        item.alive=false;physics->retire(item.key);if(handItem==item.key)handItem=0;
        bool blast=item.type==Cylinder;
        physics->burst(hitAt,dir*2,blast?11:17,blast?2:1);
        explode(hitAt,blast?49:24,4.2f);localSound(Cue::Pop,hitAt);
        if(blast){
            kit.flare=hitAt;kit.glow=.51f;
            for(auto& other:items){
                V delta=other.pose.pose.p-hitAt;
                if(other.alive&&other.type==Case&&length(delta)<4)
                    physics->kick(other.key,other.pose.pose.p+Y*.08f,norm(delta)*6);
            }
            // Damage can spawn projectiles, so only resolve an offensive blast
            // in the player's shot phase, outside the projectile traversal.
            if(!hostile)for(int i=int(drones.size())-1;i>=0;i--){
                V p=drones[i].pos;
                if(drones[i].enemy()&&length(p-hitAt)<3.9f&&plan.sight(hitAt,p))
                    harm(i,24,Trick::Blast,p);
            }
            if(length(player.head.p-hitAt)<1.83f)damagePlayer(12);
        }
    }
    bool carryItem(const Pilot& input,float dt){
        if(!physics||!fighting())return false;
        bool held=orbital()?input.gripLeft:input.pull;
        bool first=orbital()?!kit.previous.gripLeft:!kit.previous.pull;
        V at=gauntlet().p;
        V dir=-gauntlet().z;
        if(held&&first&&!handItem&&!drift.held()&&kit.carriedCell<0&&(!orbital()||!input.gripRight)){
            float limit=orbital()?.72f:2.75f;
            for(auto& item:items)if(item.alive&&(item.type==Case||item.type==Cylinder)){
                V diff=item.pose.pose.p-at;float d=length(diff);
                if(d<limit&&(d<.63f||dot(norm(diff),dir)>.89f)&&plan.sight(at,item.pose.pose.p)){
                    handItem=item.key;limit=d;lastPalm=at;
                }
            }
        }
        if(!handItem)return false;
        for(auto& item:items)if(item.key==handItem){
            auto& p=item.pose.pose.p;
            if(!item.alive||length(at-p)>3.15f||(input.vr&&!input.offHand)){
                handItem=0;return false;
            }
            V velocity=(at-lastPalm)/max(dt,.005f);lastPalm=at;
            if(!held){
                V throwVel=dir*6.f+velocity*min(1.f,4.f/max(.01f,length(velocity)));
                physics->kick(item.key,p,throwVel-item.pose.velocity);
                item.thrown=.79f;handItem=0;pulse=.36f;return true;
            }
            V v=(at+dir*.49f-p)*9.6f;
            physics->kick(item.key,p,(v-item.pose.velocity)*sat(25*dt)-fieldGravity()*dt);
            return true;
        }
        handItem=0;return false;
    }
    void advanceStage(float dt){
        if(!physics||!fighting())return;
        for(auto& d:drops)if(d.rigid){
            kinetics::PropPose pose;if(physics->pose(d.rigid,pose)){d.pos=pose.pose.p;d.frame=pose.pose;}
            if(d.life<=0)physics->retire(d.rigid);
        }
        pressDelay=max(0.f,pressDelay-dt);
        for(auto& q:items)if(q.alive){
            if(!physics->pose(q.key,q.pose))continue;
            V p=q.pose.pose.p;
            if(q.type==Stamp){
                physics->drive(q.key,{p.x,stampY(time+.0111f),p.z},1/90.f);
                if(p.y<1.02f&&!pressDelay){
                    pressDelay=1.07f;
                    if(route::range(p,player.head.p)<.83f&&player.head.p.y<2.35f)damagePlayer(17);
                    for(int i=int(drones.size())-1;i>=0;i--)
                        if(drones[i].enemy()&&route::range(p,drones[i].pos)<.85f&&drones[i].pos.y<2)
                            harm(i,38,Trick::Finish,drones[i].pos);
                }
            }
            if(q.thrown>0){
                q.thrown-=dt;
                if(length(q.pose.velocity)>2.4f)for(int i=0;i<int(drones.size());i++){
                    auto& d=drones[i];
                    if(!d.enemy()||length(d.pos-p)>.76f||!plan.sight(p,d.pos))continue;
                    q.thrown=0;d.stun=.82f;harm(i,12,Trick::Strike,d.pos);break;
                }
            }
        }
        for(auto& sheet:sheets){
            V top=sheet.nodes[0].p;
            if(length(top-player.head.p)>18.f)continue;
            V wind=Z*(2.1f*sinf(time*3.14f+top.z)+1.3f*cosf(time*4.27f+top.x));
            sheet.advance(dt,fieldGravity(),wind,tuning.low?2:4,[&](V p){
                auto project=[&](V center,float r){V v=p-center;if(length(v)<r)p=center+norm(v)*r;};
                project(player.head.p,.28f);
                for(auto& d:drones)if(d.enemy())project(d.pos,.49f);
                for(auto& q:items)if(q.alive)project(q.pose.pose.p,.46f);
                p.y=max(p.y,.03f);return p;
            });
        }
    }
