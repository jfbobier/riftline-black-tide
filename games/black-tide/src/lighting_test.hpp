// SPDX-License-Identifier: MIT
#pragma once
// Deterministic GPU checks with a fixed camera, held pose and no HUD.
// The synthetic triangle is confined to this offscreen test.
inline void lightingCheck(Renderer& r,const fs::path& out){
    constexpr UINT w=1280,h=720;
    constexpr float aspect=float(w)/h;
    const bool arrayShader=r.paired;
    r.paired=false; // generate independent views as the reference
    r.desktop(nullptr,w,h);
    r.captureAll=true;
    Game g;
    auto expect=[](bool ok,const char* label){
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
        expect(r.reflections.face==36&&r.reflections.boxes.back().ready==1,"Six complete static reflection probes");
        auto panels=std::count_if(r.emitters.begin(),r.emitters.end(),[](auto& l){return dot(l.halfU,l.halfU)>0;});
        size_t n=r.emitters.size()-((r.env.data.effects&1)?0:panels);
        expect(n&&r.clustered.grid.lights.size()>n,"Static and moving lights share the grid");
        expect(panels>0&&panels<=40,"Emissive fixtures produce bounded area lights");
        expect(r.env.data.count==((r.env.data.effects&4)?(r.low?2u:3u):1u),"Expected shadow cascade count");
        expect((r.weather.count>0)==bool((r.env.data.effects&16)&&g.act()!=2),"Rain follows the environment");
        return perspective(g.player.head,aspect);
    };
    auto eye=prepare(0,Merc,Warden);present("UpperCity",eye);
    auto features=r.env.data.effects;
    if(features&8){
        r.env.data.effects&=~8u;present("NoSky",eye);r.env.data.effects=features;
    }
    if(features&4){
        auto saved=r.env.data;
        r.env.data.cascades[0]=r.env.data.cascades[saved.count-1];
        r.env.data.count=1;
        // Keep the map and its transform together when sampling just the far cascade.
        D3D11_SHADER_RESOURCE_VIEW_DESC farView{};
        r.shadow.srv->GetDesc(&farView);
        farView.Texture2DArray.FirstArraySlice=saved.count-1;
        farView.Texture2DArray.ArraySize=1;
        ComPtr<gpu::ShaderResourceView> farOnly;
        HR(r.device->CreateShaderResourceView(r.shadow.tex.Get(),&farView,&farOnly));
        r.tex(1,farOnly.Get());present("FarShadow",eye);
        r.env.data=saved;r.tex(1,r.shadow.srv.Get());
    }
    r.timing.end(r.ctx.Get());
    eye=prepare(50,Merc,Machine);present("Peregrine",eye);r.timing.end(r.ctx.Get());
    eye=prepare(26,Android,Prism);present("Android",eye);r.timing.end(r.ctx.Get());
    eye=prepare(26,Merc,Warden);
    present("Market",eye);
    auto lighting=r.qualitySettings;
    if(lighting.reflected||lighting.volumes||lighting.ultra){
        expect(r.transport.dispatches>0,"Eye lighting compute pass dispatched");
        if(lighting.ultra)expect(r.transport.accelerated>0,"Inline DXR ran on the selected device");
        r.qualitySettings.volumes=r.qualitySettings.reflected=r.qualitySettings.ultra=false;
        present("NoTransport",eye);r.qualitySettings=lighting;
    }
    if(r.visibility.enabled){
        expect(r.packets.count&&r.indirectCalls,"Resident meshlets feed indirect draws");
        expect(!r.figures.draws.empty()&&r.skinCalls>=r.figures.draws.size(),"Animated characters use GPU visibility");
        bool lod=r.visibility.lod;
        r.visibility.lod=false;
        present("Culled",eye);
        r.visibility.enabled=false;
        present("Reference",eye);
        r.visibility.enabled=true;r.visibility.lod=lod;
    }
    if(r.cacheShadows)expect(r.shadowHits>=r.env.data.count,"Static shadow reuse with moving casters");
    if(features&1){
        auto lamps=r.clustered.grid.lights;
        for(auto& l:lamps)if(dot(l.halfU,l.halfU)>0)l.rgb={};
        r.clustered.sources.bind(r.ctx.Get(),lamps,17);present("NoArea",eye);
        r.clustered.sources.bind(r.ctx.Get(),r.clustered.grid.lights,17);
    }
    if(features&32){
        r.env.data.effects&=~32u;present("NoAO",eye);r.env.data.effects=features;
    }
    if(features&16){
        UINT count=r.weather.count;r.weather.count=0;present("Dry",eye);r.weather.count=count;
        g.sparks.push_back({g.player.head.pt({.13f,-.1f,-.9f}),{-.72f,1.55f,.02f},.42f,true,.11f});
        r.timing.end(r.ctx.Get());r.begin(g,aspect,.575f,false);r.interfaceVB.count=0;
        expect(r.env.data.sparkCount==1,"One hot spark reached the GPU");
        present("Spark",eye);g.sparks.clear();r.weather.count=count;
    }
    auto boxes=r.reflections.boxes;
    for(auto& box:boxes)box.ready=0;
    r.reflections.params.bind(r.ctx.Get(),boxes,19);present("NoProbes",eye);
    r.reflections.params.bind(r.ctx.Get(),r.reflections.boxes,19);
    vector<rift::LightGrid::Cell> empty(rift::LightGrid::N);
    r.clustered.cells.bind(r.ctx.Get(),empty,16);present("NoClusters",eye);
    r.clustered.cells.bind(r.ctx.Get(),r.clustered.grid.cells,16);
    r.timing.end(r.ctx.Get());

    if(features&2){
        r.reflections.useGGX=false;r.reflections.reset();
        r.begin(g,aspect,.575f,false);r.interfaceVB.count=0;present("BoxMips",eye);
        r.timing.end(r.ctx.Get());r.reflections.useGGX=true;r.reflections.reset();
    }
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
    expect(error<.004f&&length(before[0]-after[0])>.02f,"Moving rifle retains both wrist sockets");
    r.begin(g,aspect,.575f,false);r.interfaceVB.count=0;
    present("Recoil",eye);r.timing.end(r.ctx.Get());

    // Hit an actual deck surface, then render again with just its mark removed.
    // Keep the deck mask calibration unobstructed by foreground cargo.
    for(auto& q:g.items)if(q.type==Game::Case)q.alive=false;
    g.drones.clear();g.player.tracked=false;g.player.vr=false;
    g.player.head=Frame{{0,1.6f,0}}.rotateX(-.85f);g.shoot(true);
    expect(g.impacts.marks.size()==1&&g.impacts.marks[0].normal.y>.99f,"Weapon projects an impact onto the floor");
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
    if(r.visibility.enabled){
        auto mismatch=changed(pixels("Culled"),pixels("Reference"),0,0,w,h);
        trace<<"Culling mismatch pixels "<<mismatch<<std::endl;
        expect(mismatch<50,"Visibility preserves the full-detail image");
    }
    auto market=pixels("Market"),clean=pixels("Clean"),mask=pixels("Mask");
    auto difference=[&](auto &base,const char* name,int minimum){
        int delta=changed(base,pixels(name),0,0,w,h);
        trace<<name<<" changed pixels "<<delta<<std::endl;
        expect(delta>minimum,name);
    };
    auto upper=pixels("UpperCity");
    if(features&8)difference(upper,"NoSky",1200);
    if(features&4)difference(upper,"FarShadow",100);
    if(features&1)difference(market,"NoArea",200);
    if(features&2)difference(market,"BoxMips",50);
    if(lighting.reflected||lighting.volumes||lighting.ultra)difference(market,"NoTransport",50);
    if(features&32)difference(market,"NoAO",1000);
    if(features&16){
        difference(market,"Dry",50);
        difference(market,"Spark",5);
    }
    expect(changed(market,pixels("NoProbes"),650,380,510,250)>500,"Probes affect weapon region");
    expect(changed(market,pixels("NoClusters"),0,0,w,h)>5000,"Local lighting changes scene");
    expect(changed(clean,pixels("Impact"),540,260,200,200)>125,"Decal visible at impact");
    expect(changed(clean,mask,20,20,120,80)>9000&&changed(clean,mask,750,50,350,500)<30,
          "Hidden triangle masks its corner and leaves opposite side intact");
    r.timing.end(r.ctx.Get());
    if(arrayShader){
        eye=prepare(26,Merc,Warden);
        Camera cameras[2]={eye,eye};
        cameras[0].pose.p=eye.pose.p-eye.pose.x*.032f;cameras[1].pose.p+=eye.pose.x*.032f;
        cameras[1].l+=.048f;cameras[1].r+=.048f;
        rift::HiddenArea masks[2]={hidden,{}};
        r.hidden.select(r.device.Get(),0,masks[0]);present("DualLeft",cameras[0]);
        r.hidden.select(r.device.Get(),1,masks[1]);present("DualRight",cameras[1]);
        r.paired=true;r.width=0;
        r.stereoViews(cameras,masks,w,h);
        present("PairLeft",cameras[0]);present("PairRight",cameras[1]);
        auto left=pixels("PairLeft"),right=pixels("PairRight");
        int dl=changed(left,pixels("DualLeft"),0,0,w,h),dr=changed(right,pixels("DualRight"),0,0,w,h);
        trace<<"Stereo mismatch pixels L "<<dl<<" R "<<dr<<std::endl;
        expect(changed(left,right,0,0,w,h)>w*h/5,"Stereo disparity and asymmetric masks");
        expect(dl<1000&&dr<1000,"Instancing matches two separate views");
        r.timing.end(r.ctx.Get());
    }
}
