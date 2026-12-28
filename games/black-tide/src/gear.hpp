// SPDX-License-Identifier: MIT
// Included inside models. World elements stay at physical depth in stereo.
void gauntlet(Mesh&m,const Game&g){
    const auto &k=g.kit;
    if((g.player.vr&&!g.player.offHand)||!g.fighting())return;
    bool open=k.carriedCell>=0||k.catchPower||g.guarding||k.tether>.45f;
    if(!g.player.vr&&!open&&!k.slow&&!g.player.recall)return;
    Frame hand=g.player.left.at({-.013f,-.038f,.015f}).rotateZ(-.37f);
    M charge=k.catchPower?hot:k.slow?M(0x88ffd8,Lamp,6):ice;
    m.f=hand;
    m.tube({0,-.02f,.06f},{0,-.113f,.31f},.052f,gunmetal,12,.073f);
    for(int i=0;i<5;i++){
        float z=.095f+i*.032f;
        m.tube({0,.011f-.36f*z,z},{0,-.003f-.36f*z,z+.011f},.062f+i*.002f,i==0?hazard:carbon,12);
    }
    m.plate({0,0,0},{.096f,.087f,.159f},.028f,carbon,.009f);
    m.plate({-.011f,.043f,.01f},{.084f,.018f,.106f},.012f,silver,.003f);
    for(int i=-1;i<=1;i++)m.box({-.012f+i*.019f,.054f,.013f},{.007f,.004f,.062f},charge);
    for(int j=0;j<4;j++){
        float u=(j-1.5f)*.022f;
        Frame f=hand.at({u,.008f,-.062f}).rotateY(open?-u*8:0);
        for(int kx=0;kx<3;kx++){
            f=f.rotateX(open?.123f:-.78f);m.f=f;
            m.plate({0,0,-.016f},{.021f,.027f,.035f},.004f,kx==2?carbon:panel,.003f);
            m.box({0,.014f,-.014f},{.017f,.003f,.012f},kx?gunmetal:hazard);
            f=f.at({0,0,-.032f});
        }
    }
    m.f=hand.at({.043f,0,.019f}).rotateY(-.76f);
    m.plate({0,0,-.032f},{.033f,.031f,.077f},.008f,gunmetal,.003f);
    m.f=hand.at({0,.062f,.129f}).rotateX(-1.13f);
    m.tube({},{0,0,.02f},.057f,carbon,16);
    cast::ring(m,{0,0,.022f},.048f,.004f,charge,20);
    m.text({0,0,.023f},std::to_string(int(100*k.reflex)),.021f,charge,.12f,true);
    m.f={};
    if(k.carriedCell>=0){
        V pt=g.player.left.pt({0,.062f,-.167f});
        m.f=Frame{pt}.rotateY(g.time*3.f).rotateZ(-.53f);
        m.tube({0,-.076f,0},{0,.076f,0},.043f,gunmetal,12);
        for(int i=-1;i<=1;i++)m.tube({0,i*.055f,0},{0,i*.055f+.013f,0},.047f,k.relays[k.carriedCell].kind?ice:fire,12);
        m.f={};
    }
    if(k.catchPower){
        V a=g.player.left.pt({0,.029f,-.18f});
        Frame disc=facing(a,g.player.head.p-a);
        m.f=disc;
        m.tube({0,0,-.029f},{0,0,.031f},.029f,hot,9);
        for(int j=0;j<3;j++){
            m.f=disc.rotateZ(j*2.1f+g.time*3).rotateY(.95f);
            cast::ring(m,{},.061f+.014f*j,.0026f,j==1?ice:fire,18);
        }
        m.f={};
    }
}
void driveFX(Mesh&m,const Game&g){
    const auto &k=g.kit;
    if(!g.fighting())return;
    m.f={};
    M green(0x72ffad,Lamp,5),red(0xf62e13,Paint),gold(0xffb736,Alloy),violet(0xbc60ff,Lamp,6);
    for(auto &r:k.relays){
        if(k.carriedCell>=0&& &r==&k.relays[k.carriedCell])continue;
        V a=r.p;M col=r.spent?carbon:r.kind==0?fire:r.kind==1?green:ice;
        M shell=r.spent?gunmetal:r.kind==0?red:r.kind==1?panel:gold;
        m.f=Frame{a};
        if(r.kind==3){
            M lamp=k.shock>0?green:r.spent?carbon:violet;
            m.tube({0,-1.39f,0},{0,-.17f,0},.152f,gunmetal,10);
            m.plate({},{.57f,.44f,.62f},.11f,carbon,.022f);
            m.box({0,.14f,0},{.591f,.062f,.635f},lamp);
            m.text({0,-.109f,.318f},"LINK",.088f,lamp,.13f,true);
            m.tube({0,0,0},{0,.34f,0},.117f,silver);
            m.tube({0,.34f,-.2f},{0,.34f,.42f},.093f,gunmetal);
            m.tube({0,.34f,.39f},{0,.34f,.445f},.103f,lamp);
        }else if(r.kind==1){
            m.f=facing(a,{a.x>0?-1.f:1.f,0,0});
            m.box({0,-.66f,-.12f},{.142f,1.76f,.139f},gunmetal);
            m.plate({},{.51f,.71f,.23f},.071f,shell,.025f);
            m.box({0,.052f,.126f},{.408f,.37f,.038f},carbon);
            for(int j=-2;j<=2;j++)m.box({j*.076f,.061f,.159f},{.034f,.21f,.021f},col);
            m.text({0,-.23f,.133f},"GRID",.065f,col,.133f,true);
        }else{
            m.tube({0,-.62f,0},{0,.235f,0},.255f,shell,12);
            m.tube({0,.21f,0},{0,.37f,0},.257f,gunmetal,12,.157f);
            m.tube({0,.36f,0},{0,.46f,0},.119f,carbon,10);
            for(int i=0;i<4;i++){
                float y=i*.242f-.541f;
                m.tube({0,y,0},{0,y+.061f,0},.27f,i==1?carbon:col,12);
            }
            m.f=facing(a,route::flat(g.player.head.p-a));
            m.box({0,-.123f,.26f},{.33f,.181f,.043f},carbon);
            m.text({0,-.164f,.289f},r.kind==2?"ARC":"GAS",.083f,col,.147f,true);
        }
    }
    m.f={};
    for(auto &a:k.rounds){
        if(length(g.player.head.p-a.p)>36)continue;
        Frame disc=facing(a.p,g.player.head.p-a.p);
        m.f=disc;
        cast::ring(m,{},g.player.recall?.121f:.053f,.009f,ice,12);
        m.box({},{.023f,.023f,.036f},hot);m.f={};
        if(g.player.recall){
            V end=g.returnEnd(a.p);bool locked=false;
            for(auto &d:g.drones)if(d.enemy()&&g.returnHit(d,a.p,end)){locked=true;break;}
            m.tube(a.p,end,.008f,locked?hot:ice,6,.0013f);
        }
    }
    for(auto &t:k.trails){
        M mat=t.kind==1?violet:t.kind==2?ice:hot;
        m.tube(t.a,t.b,.013f*sat(t.life*10),mat,6);
        if(t.kind==2){
            V q=t.a;
            for(int j=1;j<=11;j++){
                V p=lerp(t.a,t.b,j/11.f);
                if(j<11)p+=V{sinf(j*4.f),cosf(j*2.f),.12f}*.121f;
                m.tube(q,p,.008f,mat,4);q=p;
            }
        }
    }
    for(auto &d:g.drones)if(d.enemy()&&(d.warrant>=0||d.stun>0||d.marked>0)){
        if(length(d.pos-g.player.head.p)>25||!g.plan.sight(g.player.head.p,d.pos+Y*.21f))continue;
        Frame f=facing(d.pos+Y*.97f,g.player.head.p-d.pos);m.f=f;
        if(d.warrant>=0){
            bool ready=d.stun>0||d.hp*2<=d.maxHP;
            string name=ready?(length(d.pos-g.player.head.p)<5.62f?"CUFF":"MOVE CLOSER"):warrants[d.warrant].name;
            m.box({0,.11f,0},{.88f,.236f,.02f},carbon);
            m.text({0,.065f,.023f},name,min(.103f,.776f/name.size()),ready?green:hot,.137f,true);
            float hp=sat(float(d.hp)/d.maxHP);
            m.box({-.42f*(1-hp),-.014f,.02f},{.84f*hp,.026f,.011f},ready?green:fire);
        }
        if(d.stun>0){
            for(int i=0;i<2;i++){
                m.f=f.at({0,-.193f-.48f*i,0}).rotateX(1.26f+.19f*sinf(g.time*12+i));
                cast::ring(m,{},.27f,.011f,ice,12);
            }
        }
        m.f={};
    }
    if(k.shatter>0){
        for(int i=-4;i<=4;i++){
            float t=max(0.f,2.6f-k.shatter-.091f*abs(i));
            V q=k.breakAt+V{i*.66f,-4.9f*t*t,.13f*i+.56f*t};
            if(q.y<0)continue;
            m.f=Frame{q}.rotateZ(t*(i+1)).rotateX(t*2);
            m.box({},{.638f,.252f,1.24f},panel);
            m.box({0,-.137f,0},{.19f,.041f,1.15f},i%2?fire:hazard);
        }
        m.f={};
    }
    if(g.nerve>=3&&k.slow)for(auto &d:g.drones)if(d.kind==Merc||d.kind==Android){
        V q=d.pos+Y*(d.kind==Merc?.48f:.57f);
        if(!g.plan.sight(g.player.head.p,q))continue;
        m.f=facing(q,g.player.head.p-q);cast::ring(m,{},.255f,.013f,hot,16);m.f={};
    }
    if(k.flight==3){
        V p=g.body()-Y*1.03f;
        Frame taxi=facing(p,route::flat(k.start-k.finish));
        cast::car(m,taxi,M(0xffac34,Paint),false);
        if(g.drill<0&&k.progress>.19f&&k.progress<.88f){
            Frame rival=Frame{g.plan.sky.at(0,21-k.progress*38,10.49f)}.rotateY(pi);
            cast::car(m,rival,M(0x2c4156,Alloy),true);
        }
        m.f=taxi;m.box({0,1.008f,.42f},{1.26f,.047f,1.33f},carbon);m.f={};
    }
    if(g.lowG()){
        Rng rng{511};
        for(int i=0;i<49;i++){
            float t=g.time*.35f+i;
            m.f=Frame{{rng.range(-6,6),rng.range(2.51f,6.5f)+.68f*sinf(t),rng.range(-60,-4)}}.rotateX(t).rotateZ(t*.67f);
            m.box({},{.21f,.055f,.29f},i%3?silver:hazard);
            m.box({0,.04f,0},{.06f,.038f,.095f},i%6?carbon:ice);
        }
    }
    m.f={};
}
