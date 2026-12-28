// SPDX-License-Identifier: MIT
#pragma once
// Deterministic GPU checks with a fixed camera, held pose and no HUD.
// The synthetic triangle is confined to this offscreen test.
inline void lightingCheck(Renderer& r,const fs::path& out){
    constexpr UINT w=1280,h=720;
    constexpr float aspect=float(w)/h;
    r.desktop(nullptr,w,h);
    r.captureAll=true;
    Game g;
    auto check=[](bool ok,const char* label){
        if(!ok)throw std::runtime_error(label);
        trace<<"PASS "<<label<<std::endl;
    };
    auto present=[&](const char* name,Camera eye){
        r.render(eye,r.monitor.rtv.Get(),w,h);
        r.capture(r.monitor.tex.Get(),out/(string(name)+".bmp"));
    };
    auto prepare=[&](int stop,Kind kind,int weapon){
        Record record{};record.index=stop;record.carried=record.equipped=weapon;record.ammo=weapon?60:0;
        g.restore(record);g.spawn();g.drones.clear();
        g.time=2.8f;
        auto player=mousePilot(.112f,-.105f,g.time);
        g.update(.011f,player);
        g.player.gun=player.head.at({.203f,-.148f,-.447f}).rotateY(.79f).rotateX(.132f);
        g.drones.clear();
        auto &d=g.add(kind,{-.51f,kind==Merc?1.24f:1.37f,-2.01f},22,.42f);
        d.age=1.24f;d.next=.57f;d.awake=d.line=true;d.stride=.19f;
        d.think=.15f;d.waypoint=d.pos;
        r.begin(g,aspect,.575f,false);r.interfaceVB.count=0;
        check(r.reflections.face==36&&r.reflections.boxes.back().ready==1,"Six complete static reflection probes");
        check(!r.emitters.empty()&&r.clustered.grid.lights.size()>r.emitters.size(),"Static and moving lights share the grid");
        return perspective(g.player.head,aspect);
    };
    auto eye=prepare(0,Merc,Warden);present("UpperCity",eye);r.timing.end(r.ctx.Get());
    eye=prepare(50,Merc,Machine);present("Peregrine",eye);r.timing.end(r.ctx.Get());
    eye=prepare(26,Android,Prism);present("Android",eye);r.timing.end(r.ctx.Get());
    eye=prepare(26,Merc,Warden);
    present("Market",eye);
    auto boxes=r.reflections.boxes;
    for(auto& box:boxes)box.ready=0;
    r.reflections.params.bind(r.ctx.Get(),boxes,19);present("NoProbes",eye);
    r.reflections.params.bind(r.ctx.Get(),r.reflections.boxes,19);
    vector<rift::LightGrid::Cell> empty(rift::LightGrid::N);
    r.clustered.cells.bind(r.ctx.Get(),empty,16);present("NoClusters",eye);
    r.clustered.cells.bind(r.ctx.Get(),r.clustered.grid.cells,16);
    r.timing.end(r.ctx.Get());

    // Compare wrist sockets in weapon space before and after a firing impulse.
    auto sockets=[&](){
        rigs::Set::Request q{&g.drones.front(),nullptr};
        r.figures.animate(g,q);
        auto* b=q.pose.bones;
        Frame gun=b[15];
        auto local=[&](V p){p=p-gun.p;return V{dot(p,gun.x),dot(p,gun.y),dot(p,gun.z)};};
        return std::array<V,3>{gun.p,local(b[5].pt({-.166509f,1.352982f,.130808f})),
                              local(b[8].pt({.153987f,1.348014f,.159476f}))};
    };
    auto before=sockets();g.drones.front().recoil=.21f;auto after=sockets();
    float error=max(length(before[1]-after[1]),length(before[2]-after[2]));
    trace<<"Grip drift "<<error*1000<<" mm"<<std::endl;
    check(error<.004f&&length(before[0]-after[0])>.02f,"Moving rifle retains both wrist sockets");
    r.begin(g,aspect,.575f,false);r.interfaceVB.count=0;
    present("Recoil",eye);r.timing.end(r.ctx.Get());

    // Hit an actual deck surface, then render again with just its mark removed.
    g.drones.clear();g.player.tracked=false;g.player.vr=false;
    g.player.head=Frame{{0,1.6f,0}}.rotateX(-.85f);g.shoot(true);
    check(g.impacts.marks.size()==1&&g.impacts.marks[0].normal.y>.99f,"Weapon projects an impact onto the floor");
    g.impacts.advance(.25f);g.kit.rounds.clear();g.flash=0;g.sparks.clear();g.beams.clear();
    eye=perspective(g.player.head,aspect,.32f);
    r.begin(g,aspect,.32f,false);r.interfaceVB.count=0;present("Impact",eye);
    r.timing.end(r.ctx.Get());g.impacts.clear();
    r.begin(g,aspect,.32f,false);r.interfaceVB.count=0;present("Clean",eye);
    rift::HiddenArea hidden;
    hidden.points={{eye.l,eye.t},{0,eye.t},{eye.l,0}};hidden.indices={0,1,2};hidden.version=1;
    r.hidden.select(r.device.Get(),0,hidden);
    present("Mask",eye);
    // Compare the final color output, including bloom and AA. Use inset
    // regions so the post filters may cross the exact triangle boundary.
    auto pixels=[&](const char* name){
        std::ifstream file(out/(string(name)+".bmp"),std::ios::binary);
        file.seekg(sizeof(BITMAPFILEHEADER)+sizeof(BITMAPINFOHEADER));
        vector<uint8_t> data(w*h*4);
        if(!file.read(reinterpret_cast<char*>(data.data()),data.size()))throw std::runtime_error("Capture readback");
        return data;
    };
    auto changed=[&](const auto& a,const auto& b,int x,int y,int width,int height){
        int count=0;
        for(int j=y;j<y+height;j++)for(int i=x;i<x+width;i++){
            int k=(j*w+i)*4;
            int delta=0;
            for(int c=0;c<3;c++)delta+=abs(int(a[k+c])-int(b[k+c]));
            count+=delta>9;
        }
        return count;
    };
    auto market=pixels("Market"),clean=pixels("Clean"),mask=pixels("Mask");
    check(changed(market,pixels("NoProbes"),650,380,510,250)>500,"Probes affect weapon region");
    check(changed(market,pixels("NoClusters"),0,0,w,h)>5000,"Local lighting changes scene");
    check(changed(clean,pixels("Impact"),540,260,200,200)>125,"Decal visible at impact");
    check(changed(clean,mask,20,20,120,80)>9000&&changed(clean,mask,750,50,350,500)<30,
          "Hidden triangle masks its corner and leaves opposite side intact");
    r.timing.end(r.ctx.Get());
}
