// SPDX-License-Identifier: MIT
#include <bit>
#include "render.hpp"
#include "vr.hpp"
#include "audio.hpp"
#include "acoustic_test.hpp"
#include "music_test.hpp"
#include "replay.hpp"
#include "systems_test.hpp"
#include "lighting_test.hpp"
#include "inspect.hpp"
#include "../tools/PursuitPilot.hpp"
#include <shellapi.h>
#include "agent.hpp"

using Clock=std::chrono::steady_clock;
static bool quit=false,paused=false,captured=false,vrActive=false,toggleCenter=false;
static float yaw=0,pitch=.055f;
static HWND window=nullptr;
static bool key(int k){return (GetAsyncKeyState(k)&0x8000)!=0;}
static void mouse(bool lock){
    if(captured==lock)return;
    captured=lock;ShowCursor(lock?FALSE:TRUE);
    if(lock){
        RECT r{};GetClientRect(window,&r);
        MapWindowPoints(window,nullptr,reinterpret_cast<POINT*>(&r),2);
        ClipCursor(&r);SetCursorPos((r.left+r.right)/2,(r.top+r.bottom)/2);
    }else ClipCursor(nullptr);
}
static LRESULT CALLBACK wndproc(HWND h,UINT msg,WPARAM wp,LPARAM lp){
    switch(msg){
    case WM_CLOSE:quit=true;return 0;
    case WM_KILLFOCUS:if(!vrActive){mouse(false);paused=true;}break;
    case WM_LBUTTONDOWN:if(!vrActive){paused=false;mouse(true);}break;
    case WM_KEYDOWN:
        if(!(lp&(1LL<<30))){
            if(wp==VK_ESCAPE)quit=true;
            if(wp=='P'){paused=!paused;if(!vrActive)mouse(!paused);}
            if(wp==VK_SPACE)toggleCenter=true;
        }
        break;
    case WM_INPUT:
        if(captured){
            RAWINPUT in{};UINT n=sizeof(in);
            if(GetRawInputData(reinterpret_cast<HRAWINPUT>(lp),RID_INPUT,&in,&n,sizeof(RAWINPUTHEADER))==n &&
               in.header.dwType==RIM_TYPEMOUSE && !(in.data.mouse.usFlags&MOUSE_MOVE_ABSOLUTE)){
                yaw-=float(in.data.mouse.lLastX)*.00165f;
                pitch=clamp(pitch-float(in.data.mouse.lLastY)*.00165f,-1.35f,1.35f);
            }
        }
        break;
    }
    return DefWindowProcW(h,msg,wp,lp);
}
static void pump(){
    MSG msg{};
    while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){
        if(msg.message==WM_QUIT)quit=true;
        TranslateMessage(&msg);DispatchMessageW(&msg);
    }
}
static void openWindow(int w,int h,bool visible=true){
    WNDCLASSEXW wc{};wc.cbSize=sizeof(wc);wc.lpfnWndProc=wndproc;wc.hInstance=GetModuleHandleW(nullptr);
    auto appIcon=[&](int x,int y){
        return static_cast<HICON>(LoadImageW(wc.hInstance,MAKEINTRESOURCEW(101),IMAGE_ICON,
            GetSystemMetrics(x),GetSystemMetrics(y),LR_SHARED));
    };
    wc.hIcon=appIcon(SM_CXICON,SM_CYICON);
    wc.hIconSm=appIcon(SM_CXSMICON,SM_CYSMICON);
    wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);wc.lpszClassName=L"RiftlineNative";
    wc.hbrBackground=(HBRUSH)GetStockObject(BLACK_BRUSH);
    RegisterClassExW(&wc);
    RECT bounds{0,0,w,h}; DWORD style=WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX;
    AdjustWindowRect(&bounds,style,FALSE);
    window=CreateWindowW(wc.lpszClassName,vrActive?L"BLACK TIDE   /   OPENXR    -    SPACE recenter    P pause    ESC exit":
        L"BLACK TIDE   /   RIFTLINE     -     WASD move     LMB fire     RMB shield     E take   Q swap     P pause     ESC exit",
        style,CW_USEDEFAULT,CW_USEDEFAULT,bounds.right-bounds.left,bounds.bottom-bounds.top,
        nullptr,nullptr,wc.hInstance,nullptr);
    if(!window)throw std::runtime_error("Window creation failed.");
    if(visible)ShowWindow(window,SW_SHOW);
    if(!vrActive){
        RAWINPUTDEVICE dev{1,2,0,window};
        if(!RegisterRawInputDevices(&dev,1,sizeof dev))throw std::runtime_error("Raw mouse input failed.");
    }
}
static void capture(Renderer &r,const fs::path&out,bool fast,std::shared_ptr<const Contract> project,bool scans){
    UINT w=fast?1280:1920,h=fast?720:1080;
    r.captureAll=true;
    r.desktop(nullptr,w,h);float a=float(w)/h;
    Game g;g.tuning=r.qualitySettings;
    auto frame=[&](float yawRad,float tilt,string name,bool showMap=false){
        auto p=mousePilot(yawRad,tilt,g.time);
        g.update(1.f/90,p);
        r.begin(g,a,.575f,showMap);
        r.render(perspective(g.player.head,a),r.monitor.rtv.Get(),w,h);
        r.timing.end(r.ctx.Get());
        if(!name.empty())r.capture(r.monitor.tex.Get(),out/(name+".bmp"));
    };
    auto preview=[&](int i,float t,int gun=0){
        Record record;record.index=i;record.carried=record.equipped=gun;record.ammo=gun?74:0;
        g.restore(record);g.time=0;g.spawn();
        for(int n=0;n<int(90*t);n++)g.update(1/90.f,mousePilot(0,.02f,g.time));
    };
    if(project){
        g.project=project;
        for(int i=0;i<5;i++){
            preview(project->base+i,.58f);
            auto name="Stop"+two(i+1);
            frame(0,.055f,name+"-street");
            g.offset=route::point(0,22.26f);g.guideClock=0;frame(0,.084f,name+"-entry");
            // A design marker can be occupied by a guard or a fuse. Pick
            // an unoccupied, walkable camera with a long interior view.
            float best=-1,angle=0;
            for(auto& cell:g.plan.cells){
                if(cell.solid()||cell.stair()||cell.code=='c')continue;
                V feet=g.plan.stand(cell.p),eye=feet+Y*1.67f;
                if(!g.plan.free(feet,.46f))continue;
                bool busy=false;
                for(auto& enemy:g.drones)if(length(enemy.pos-eye)<2.25f)busy=true;
                if(busy)continue;
                for(float turn:{0.f,-.62f,.62f,-1.37f,1.37f,3.10f}){
                    auto camera=Frame{eye}.rotateY(turn);
                    float score=cell.inside()?3.f:0.f;
                    for(float side:{-.52f,0.f,.52f}){
                        V ray=camera.x*side-camera.z;
                        for(float depth:{2.f,4.f,7.f,12.f}){
                            if(!g.plan.sight(eye,eye+ray*depth))break;
                            score+=side==0?1.25f:.75f;
                        }
                    }
                    if(score>best){best=score;angle=turn;g.offset=feet;}
                }
            }
            g.guideClock=0;
            frame(angle,-.08f,name+"-inside");
            frame(angle,0,name+"-map",true);
        }
        return;
    }
    if(!scans){
        frame(0,.053f,"Contract");
        preview(0,.71f);frame(0,.031f,"Upper");
        frame(.41f,-.075f,"Merc");
        preview(0,4.37f);frame(-.66f,-.132f,"Android");
        preview(7,.92f);frame(0,.098f,"Clue");
    }
    // Unobstructed asset and lighting checks. Use normal per-eye rendering
    // with an independent spectator pose and no combatants, weapon or HUD.
    auto survey=[&](int index,V eye,float angle,float tilt,const char*name,float time){
        preview(index,.27f);
        g.time=time;g.player.head.p=eye;g.player.tracked=false;g.drones.clear();
        r.begin(g,a,.575f,false);r.interfaceVB.count=0;
        r.render(perspective(Frame{eye}.rotateY(angle).rotateX(tilt),a,.522f),r.monitor.rtv.Get(),w,h);
        r.timing.end(r.ctx.Get());
        r.capture(r.monitor.tex.Get(),out/(string(name)+".bmp"));
    };
    if(scans){
        // Audit placement and shared LOD selection independently of visibility.
        std::array<int,streets::Count> uses{};
        int cards=0,stages[3]{};
        for(int stop=0;stop<story::count;stop++){
            g.restore({stop});
            g.player.head.p={0,1.67f,0};
            auto&city=r.city;
            city.prepare(g,fast);
            int scansHere=0;
            for(size_t j=0;j<city.objects.size();j++){
                const auto&obj=city.objects[j];
                auto [level,card]=city.detail[j];
                if(card>=0)cards++;
                int kind=int(obj.kind);
                if(kind<streets::Bazaar)continue;
                auto basis=obj.transform.frame();
                if(level<0||level>2||!city.parts[kind].counts[level]||
                   !std::isfinite(dot(basis.x,cross(basis.y,basis.z))))
                    throw std::runtime_error("Invalid scenery instance");
                scansHere++;uses[kind]++;stages[level]++;
            }
            if(!scansHere)throw std::runtime_error("Missing scans at stop "+std::to_string(stop+1));
        }
        for(int k=streets::Bazaar;k<streets::Count;k++)if(!uses[k])
            throw std::runtime_error("Unused scan "+std::to_string(k));
        if(!cards||!stages[0]||!stages[1]||!stages[2])throw std::runtime_error("Missing scenery tier");
        trace<<"PASS "<<story::count<<" stops, "<<streets::Count-streets::Bazaar
             <<" scans, placement counts "<<stages[0]<<"/"<<stages[1]<<"/"<<stages[2]
             <<", skyline cards "<<cards<<std::endl;
        survey(0,{.77f,1.58f,1.29f},.51f,-.061f,"Pumps",3.15f);
        survey(0,{-2.1f,1.37f,-3.45f},.798f,-.04f,"Switchyard",3.97f);
        survey(5,{2.09f,1.42f,-3.46f},-.92f,.096f,"Valves",2.91f);
        survey(25,{.31f,1.61f,1.74f},.084f,.163f,"Market",2.83f);
        survey(26,{-.63f,1.58f,1.82f},-.47f,.131f,"Promenade",3.41f);
        survey(25,{1.28f,1.45f,1.04f},-1.03f,-.074f,"Fruit",4.16f);
        survey(26,{-2.94f,1.46f,-1.61f},1.27f,-.229f,"Supper",3.75f);
        survey(26,{1.47f,1.31f,-.17f},-.964f,.109f,"Portico",3.58f);
        survey(27,{.31f,1.56f,1.91f},-.15f,.19f,"Crossing",4.36f);
        survey(30,{-1.57f,1.42f,-5.73f},1.207f,.017f,"Stall",3.29f);
        survey(25,{-.15f,2.41f,-7.86f},.07f,.375f,"Skyline",4.53f);
        survey(50,{.07f,1.52f,.62f},-.39f,.08f,"Peregrine",4.6f);
        survey(50,{-2.24f,1.36f,-3.04f},1.124f,-.127f,"Engine",4.61f);
        survey(25,{-1.46f,1.53f,1.12f},.843f,-.128f,"Grocer",3.7f);
        survey(25,{2.27f,1.52f,-.934f},-1.368f,-.163f,"Stand",4.5f);
        survey(25,{2.88f,1.41f,-7.39f},-.895f,-.156f,"Melons",3.8f);
        survey(50,{2.1f,1.63f,-6.12f},-.836f,-.082f,"Boiler",2.77f);
        preview(25,.27f);
        survey(25,{-2.22f,1.49f,-g.plan.bay-6.39f},.968f,.068f,"Shutters",3.58f);
        survey(10,{0,2.86f,-12.82f},-.41f,.295f,"Towers",4.43f);
        survey(73,{.11f,1.39f,.52f},.62f,.107f,"Breach",5.46f);
        preview(25,.47f);frame(.35f,.073f,"Patrol");
        return;
    }
    survey(25,{1.89f,1.43f,1.4f},.43f,.146f,"NightMarket",4.1f);
    survey(26,{-.83f,1.54f,.65f},-.46f,.21f,"ShopLights",2.06f);
    survey(25,{-.91f,1.61f,.91f},.91f,.137f,"TeaHouse",2.8f);
    survey(26,{.21f,.8f,1.81f},0,.216f,"Canal",2.53f);
    survey(11,{-.91f,1.77f,.41f},.26f,.149f,"Antenna",2.3f);
    survey(26,{.1f,2.52f,1.65f},-.02f,.426f,"Skyline",1.61f);
    preview(26,.83f);frame(1.11f,.119f,"Ramen");
    preview(26,.85f);frame(-.87f,.173f,"Lantern");
    preview(26,.89f);frame(.13f,.37f,"HighStreet");
    preview(27,1.23f);frame(.77f,.036f,"Stalls");
    preview(26,.71f);frame(-.71f,.048f,"Arcade");
    preview(11,.68f);frame(-.42f,.218f,"Rooftops");
    preview(56,1.1f);frame(.85f,.079f,"Cryo");
    preview(25,1.11f);frame(.08f,.108f,"Kite");
    preview(26,1.63f,Machine);frame(0,.085f,"Neon");
    preview(26,2.46f,Prism);frame(.58f,-.067f,"Gunner");
    preview(26,3.16f);frame(-.55f,-.112f,"Hunter");
    preview(30,5.83f,Prism);frame(-.182f,.064f,"Convoy");
    preview(50,.8f);frame(0,.145f,"Orbit");
    preview(60,1.11f,Prism);frame(0,.125f,"Ring");
    preview(74,1.12f);frame(.09f,.108f,"Voss");
    g.offset=g.plan.exit;g.player.head.p+=g.offset;g.extract();frame(0,0,"Choice");
    g.choose(0);frame(0,0,"End");
    for(int n=0;n<story::missions;n++){
        preview(n*5+1,.87f);frame(0,.049f,"Route"+two(n+1));
    }
    // Reproducible close-range views for checking fit, materials and poses.
    auto close=[&](int stop,Kind k,int weapon,const string&name,float age){
        preview(stop,.6f,weapon);
        g.drones.clear();
        auto &d=g.add(k,{-.53f,k==Merc?1.24f:1.37f,-2.28f},22,.42f);
        d.age=age;d.next=.57f;
        d.awake=true;d.think=.15f;d.waypoint=d.pos;
        auto p=mousePilot(.137f,-.145f,g.time);
        g.update(.011f,p);g.player.gun=p.head.at({.203f,-.148f,-.447f}).rotateY(.79f).rotateX(.132f);
        r.begin(g,a,.575f,false);r.render(perspective(g.player.head,a),r.monitor.rtv.Get(),w,h);
        r.timing.end(r.ctx.Get());r.capture(r.monitor.tex.Get(),out/(name+".bmp"));
    };
    close(0,Merc,Warden,"HunterHD",1.3f);
    close(26,Android,Prism,"AndroidHD",.94f);
    close(50,Merc,Machine,"GunnerHD",.65f);
    close(26,Merc,Warden,"NeonHD",.39f);
    close(0,Android,Machine,"RobotHD",2.1f);
    preview(0,1.25f);
    g.drones.clear();
    for(int side:{-1,1}){
        auto &d=g.add(side<0?Merc:Android,{side*.71f,1.31f,-2.91f},20,.45f);
        d.next=2.79f;d.age=.72f;
        g.defeated.push_back({d,V{0,0,1},.71f});
    }
    g.drones.clear();g.delay=1.6f;
    frame(0,-.34f,"Fall");
    for(auto &d:g.defeated)d.age=1.39f;
    frame(0,-.34f,"Down");
    // Playable route sight lines, before an alarm, at the junction and at extraction.
    auto inspect=[&](int stop,V location,float angle,const char*name,float tilt=-.041f){
        preview(stop,.22f,Machine);
        g.offset=location;g.guideClock=0;
        for(int i=0;i<20;i++)g.update(.025f,mousePilot(angle,0,g.time));
        if(g.plan.sky)g.feedback=0;
        frame(angle,tilt,name);
    };
    preview(26,.27f);
    g.offset=route::point(.1f,31.94f);g.guideClock=0;
    g.update(.019f,mousePilot(0,.02f,g.time));
    r.begin(g,a,.575f,true);r.render(perspective(g.player.head,a),r.monitor.rtv.Get(),w,h);
    r.timing.end(r.ctx.Get());r.capture(r.monitor.tex.Get(),out/"FloorPlan.bmp");
    inspect(26,{.21f,0,-12.6f},-.09f,"Bridge");
    inspect(26,{.1f,0,-21.11f},.55f,"Junction");
    inspect(27,{-6.8f,0,-53.27f},-.259f,"Terminal");
    inspect(1,{.65f,0,-20.53f},.72f,"UpperPass");
    inspect(52,{1.2f,0,-20.88f},.12f,"WreckPass");
    inspect(74,{0,0,-56.28f},0,"Command");
    inspect(26,{.21f,0,-26.34f},-.013f,"NoriSteps",.198f);
    inspect(26,{.05f,0,-35.41f},1.54f,"HighCounter",-.294f);
    inspect(26,{-7.43f,0,-35.23f},-1.54f,"CrossFlight",.21f);
    inspect(26,{.03f,0,-39.16f},-.35f,"Down",-.27f);
    inspect(26,{-2.51f,0,-24.69f},-.043f,"RamenHall",.08f);
    inspect(26,{1.63f,0,-22.28f},.38f,"FrontDoor",.16f);
    inspect(0,{2.24f,0,-25.42f},-.047f,"WaterSteps",.14f);
    inspect(0,{2.56f,0,-35.9f},1.49f,"WaterDoor",.01f);
    inspect(30,{0,0,-23.41f},.6f,"TaxiLane",.16f);
    inspect(30,{-5.12f,0,-34.61f},-.511f,"Balcony",-.13f);
    inspect(60,{-7.68f,0,-25.66f},-.21f,"Climb",.179f);
    inspect(74,{.14f,0,-36.35f},.81f,"WarRoom",.004f);
    inspect(74,{4.99f,0,-45.89f},-.34f,"Gap",-.316f);
    inspect(1,{-.23f,0,4.91f},.14f,"Link",.016f);
    for(int i=0;i<15;i++){
        int ix=i*5;
        preview(ix,.14f);
        V p=g.plan.middle;
        survey(ix,{p.x,g.plan.ground(p)+1.56f,p.z+.73f},atan2f(p.x,8.f),-.162f,("Loft"+two(i+1)).c_str(),1.1f);
    }
    inspect(27,{.36f,0,4.56f},-.119f,"ArcadeLink",.024f);
    inspect(28,{.43f,0,.75f},-.027f,"Concourse",.015f);
    inspect(42,{-.33f,0,-1.37f},.002f,"Clinic",.061f);
    inspect(25,{-1.68f,0,-35.7f},1.27f,"Menu",.028f);
    auto tower=[&](int index,float x,float v,int floor,float heading,float tilt,const char*name){
        preview(index,.18f);
        auto &s=g.plan.sky;
        inspect(index,s.at(x,v,floor*s.h),s.hand*heading,name,tilt);
    };
    tower(27,-.14f,-18.04f,0,-.02f,.288f,"Approach");
    tower(27,-1.f,-12,0,-.134f,.282f,"Overwatch");
    tower(27,.17f,-7.22f,0,0,.22f,"Span");
    tower(27,.2f,.12f,0,pi,.16f,"Under");
    tower(27,-.55f,4.46f,0,-.85f,.045f,"Lobby");
    tower(27,7.52f,8.76f,0,pi,.265f,"Stairwell");
    tower(27,7.47f,-1.47f,1,1.87f,-.052f,"Walkway");
    tower(27,5.46f,0,1,pi*.5f,-.095f,"BridgeTop");
    tower(27,1.88f,-.66f,1,2.32f,-.355f,"Across");
    tower(27,0,-1.13f,1,pi,-.556f,"LookDown");
    tower(27,-7.52f,3.15f,1,pi,.245f,"RoofEntry");
    tower(27,-4.45f,-5.73f,2,pi+.21f,-.186f,"HighRoof");
    tower(27,-4.06f,-4.7f,2,-.78f,-.435f,"Return");
    tower(27,4.21f,-.66f,2,2.39f,-.537f,"Parapet");
    tower(1,-.44f,-17.48f,0,.09f,.245f,"Industrial");
    tower(73,-.31f,-14.56f,0,.01f,.19f,"Wreckage");
    tower(27,4.49f,-7.23f,1,pi-.226f,-.31f,"GunnerView");
    tower(27,4.12f,-4.35f,1,1.294f,-.404f,"GalleryView");
    tower(27,-3.72f,-.79f,2,-1.94f,-.47f,"RoofView");
    tower(27,-6.2f,12.11f,2,pi-.36f,-.045f,"VentView");
    for(int deck=0;deck<3;deck++){
        preview(27,.2f);
        g.offset=g.plan.sky.at(4.56f,-1.88f,g.plan.sky.h*deck);
        g.guideClock=0;
        frame(0,0,"MapDeck"+two(deck),true);
    }
    preview(27,.24f);g.offset=g.plan.sky.at(0,-6.41f);g.kit.blackout=4;frame(0,.278f,"Thermal");
    g.restore({5});frame(0,0,"Upgrade");
    Take take;
    const int stills[]={116,288,453,690,1005,1140};
    int lesson=0;
    for(int i=0;i<=stills[5];i++){
        take.tick(1/30.f);
        if(i!=stills[lesson])continue;
        auto &demo=take.g;
        r.begin(demo,a,.575f,false);r.render(perspective(demo.player.head,a),r.monitor.rtv.Get(),w,h);
        r.timing.end(r.ctx.Get());r.capture(r.monitor.tex.Get(),out/("Skill"+two(++lesson)+".bmp"));
    }
    preview(26,.72f);
    auto start=Clock::now();
    for(int i=0;i<59;i++)frame(0,.057f,"");
    frame(0,.057f,"Market");
    double t=std::chrono::duration<double>(Clock::now()-start).count();
    trace<<"Market offscreen, 60 frames with readback "<<t<<" s, "<<60/t<<" fps"<<std::endl;
}
static int run(const vector<std::wstring>&args,blacktide::Launch& launch){
    launch.applyDefaults();
    auto& settings=launch.settings;
    const auto& requested=settings.requested;
    auto has=[&](const wchar_t *s){return std::find(args.begin(),args.end(),s)!=args.end();};
    bool test=has(L"--xr-test"),still=has(L"--capture"),fast=requested.low;
    bool batch=test||still||has(L"--self-test");
    bool smoke=has(L"--window-test");
    int testFrames=32;
    for(auto& arg:args)if(arg.starts_with(L"--frames="))testFrames=clamp(std::stoi(arg.substr(9)),32,600);
    fs::path out=fs::current_path();
    std::shared_ptr<const Contract> project;
    for(auto &arg:args)if(arg.starts_with(L"--contract="))project=Contract::read(arg.substr(11));
    if(has(L"--inspect"))return analyze(out,project,has(L"--playtest"));
    if(has(L"--audio-preview")){
        auto sceneAudio=std::make_unique<Sound>();
        acousticChecks(*sceneAudio,true,has(L"--speakers"));return 0;
    }
    if(has(L"--score-preview")){soundtrack::checks(true);return 0;}
    if(has(L"--self-test")){
        systemsTest();soundtrack::checks(false);
        Sound sample;sample.score();
        acousticChecks(sample,false);
        for(int j=0;j<lineCount;j++){
            auto &clip=sample.bank[Sound::speech+j];
            if(clip.size()<Sound::rate/4||!std::any_of(clip.begin(),clip.end(),[](int x){return abs(x)>800;}))
                throw std::runtime_error("Silent or missing speech "+string(phrases[j].name));
        }
        for(auto name:{"laserLarge","impactPlate_light","impactMetal_heavy","laserSmall","forceField","explosionCrunch",
                       "lowFrequency_explosion","spaceEngine","computerNoise","spaceEngineLow","thrusterFire"})
            if(sample.pcm(name).empty())throw std::runtime_error("Missing sound "+string(name));
        trace<<"PASS Speech and effects decode without an audio device"<<std::endl;
        Take take;
        for(int i=0;i<60*30&&!take.done();i++)take.tick(1/30.f);
        if(!take.done())throw std::runtime_error("Practice replay timed out");
        trace<<"PASS Six drills via player input"<<std::endl;
        return replay::tests();
    }
    bool explicitScale=settings.supplied("r.scale");
    float scale=explicitScale?requested.scale:fast?.66f:test?.42f:.82f;
    bool quality=requested.upscaler=="dlss-quality";
    bool dx12=has(L"--dx12")||quality||requested.ultra;
    Renderer r;
#ifdef RIFT_NATIVE12
    if(quality&&!still){
        r.dlss=std::make_unique<rift::DLSS>();
        const auto dir=(root/".."/".."/"NVIDIA"/"Streamline").lexically_normal();
        if(!r.dlss->begin(dir,"4d73b1b6-fca8-4616-af61-d31e16a0de8b"))r.dlss.reset();
    }
#else
    if(quality)trace<<"DLSS requires Riftline12.dll and native D3D12. Using compatibility renderer."<<std::endl;
#endif
    std::unique_ptr<VR> vr;
    if(!still&&!has(L"--desktop")){
        try{
            vr=std::make_unique<VR>();vr->probe(dx12);
#ifdef RIFT_NATIVE12
            if(!vr->dx12)return 112;
#endif
            r.initDevice(&vr->req.adapterLuid,false,vr->dx12);
            r.paired=requested.stereo&&rift::radiance::layered(r.device.Get());
            vr->actionMap=project&&project->orbital?blacktide::evaBindings:blacktide::bindings;vr->setup(r,scale);vrActive=true;
        }catch(std::exception&e){
            if(test||has(L"--vr"))throw;
            trace<<"Desktop fallback: "<<e.what()<<std::endl;
            vr.reset();r=Renderer{};
        }
    }
    if(!vr)r.initDevice(nullptr,has(L"--warp"),dx12);
    if(still&&has(L"--lighting")&&requested.stereo)
        r.paired=rift::radiance::layered(r.device.Get());
    auto &flags=r.env.data.effects;
    using namespace rift::radiance;
    if(!requested.area)flags&=~Area;
    if(!requested.ggx)flags&=~GGX;
    if(requested.cascades==1)flags&=~Shadows;
    if(!requested.sky)flags&=~Sky;
    if(!requested.weather)flags&=~Particles;
    if(!r.paired)flags&=~Stereo;
    r.timing.profile=test&&has(L"--profile");
    r.visibility.enabled=requested.culling;
    rift::sdk::Capabilities caps;
    caps.known=true;caps.xr=bool(vr);caps.defaultScale=scale;caps.layered=r.paired;
    caps.implicitAdaptive=vr&&!test&&!explicitScale;
    caps.backend=dx12?"D3D11On12":"D3D11";
#ifdef RIFT_NATIVE12
    caps.native12=true;caps.tier2=r.device->tile!=0;caps.backend="D3D12";
    r.device->allowAsync=requested.asyncCompute;
#endif
    caps.inlineRays=r.transport.init(r.device.Get(),r.shaders,root/".."/".."/"engine"/"include"/"rift",requested.ultra&&!fast);
    settings.resolve(caps);
    r.qualitySettings=settings.effective;
    r.probeQuality=settings.effective.reflectionQuality;
    r.cascadeLimit=settings.effective.cascades;
    blacktide::applyLive(r,settings.effective);
    if(still)r.timing.budget.enabled=false;
    r.setup(fast);
    if(still&&has(L"--lighting")){lightingCheck(r,out);return 0;}
    if(still&&has(L"--life")){
        Game a;a.tuning=settings.effective;
        r.captureAll=true;
        constexpr UINT w=1280,h=720;
        float aspect=float(w)/h;
        r.desktop(nullptr,w,h);
        auto setup=[&](int k){
            a.time=0;a.restore({k});a.spawn();a.drones.clear();
            a.player=mousePilot(0,0,0);a.sounds.clear();
        };
        auto view=[&](const char* label,V eye,V target){
            a.player.head=facing(eye,eye-target);a.player.tracked=false;
            r.begin(a,aspect,.515f,false);
            r.interfaceVB.count=r.gun.count=0;r.figures.weapons.clear();
            r.render(perspective(a.player.head,aspect,.515f),r.monitor.rtv.Get(),w,h);
            r.timing.end(r.ctx.Get());r.capture(r.monitor.tex.Get(),out/(string(label)+".bmp"));
            trace<<label<<" t "<<a.time<<" sales "<<a.life.sales<<" alerts "<<a.life.warnings
                 <<" bodies "<<a.life.people.size()<<std::endl;
        };
        auto advance=[&](float seconds){
            for(int i=0;i<int(seconds*90+.5f);i++){
                a.time+=1/90.f;a.updateLife(1/90.f);
            }
        };
        if(has(L"--life-clip")){
            constexpr int fps=24,frames=20*fps;
            auto soundBank=std::make_unique<Sound>();
            auto& fx=*soundBank;
            for(int i=0;i<Sound::count;i++)fx.synth(i);
            fx.atmospheres();
            fx.loadMarket();fx.engines();
            if(!has(L"--speakers"))fx.field.load(root/"assets"/"audio"/"spatial.ir",0);
            auto acousticMixer=std::make_unique<acoustics::Mixer>(fx.field.ir);
            vector<int16_t> mixdown(20*Sound::rate*2);
            for(int n=0;n<frames;n++){
                int first=n*Sound::rate/fps,last=(n+1)*Sound::rate/fps;
                int cut=n<4*fps?0:n<7*fps?1:n<10*fps?2:n<16*fps?3:4;
                if(n==0)setup(0);
                if(n==4*fps)setup(25);
                a.tuning.marketVoices=cut==3&&settings.effective.marketVoices;
                if(n==7*fps){a.time=0;++a.audioEpoch;}
                if(n==10*fps)setup(25);
                if(n==16*fps){a.project=Contract::read(root/"contracts"/"tidal-lock.rift");setup(50);}
                if(n==14*fps){
                    auto& foe=a.add(Merc,{2.32f,1.36f,-2.66f},14,.48f);
                    foe.line=foe.awake=true;
                }
                if(n==14*fps+6){a.gunNoise({2,1.4f,-2.81f});a.localSound(Cue::Enemy,{2,1.4f,-2.81f},.59f);}
                for(int k=0;k<5;k++){
                    a.time+=1.f/(fps*5);
                    a.updateLife(1.f/(fps*5));
                    if(a.physics)a.physics->step(1.f/(fps*5));
                    a.advanceStage(1.f/(fps*5));
                }
                float t=n/float(fps);
                char file[24];sprintf_s(file,"Life%04d",n);
                switch(cut){
                case 0:view(file,{0,1.65f,-.34f*t},{0,6.12f,-14});break;
                case 1:view(file,{1.82f,.63f,-3.17f},{3.57f,.14f,-4.74f});break;
                case 2:view(file,{-1.16f,2.19f,-9.44f},{-3.71f,2.33f,-10.9f});break;
                case 3:view(file,{1.55f+.083f*(t-10),1.51f,-1.74f},{4.62f,1.26f,-2.17f});break;
                default:view(file,{0,1.65f,-.3f*(t-16)},{0,5.27f,-12});break;
                }
                fx.renderBlock(a,*acousticMixer,std::span<int16_t>(mixdown).subspan(2*first,2*(last-first)),1.f/fps);
                for(int k=first;k<last;k++){
                    float pos=k/float(Sound::rate),fade=sat(min(pos,20-pos)*3);
                    float value=fx.bank[Sound::count+a.act()][k]*.63f;
                    for(int ear=0;ear<2;ear++){
                        auto& sample=mixdown[2*k+ear];
                        sample=int16_t(clamp((sample+value)*fade,-32766.f,32766.f));
                    }
                }
                a.sounds.clear();
            }
            std::ofstream audioFile(out/"Life.s16le",std::ios::binary);
            audioFile.write(reinterpret_cast<const char*>(mixdown.data()),mixdown.size()*sizeof(int16_t));
            return 0;
        }
        setup(25);
        auto market=[&](const char* label){view(label,{1.86f,1.51f,-1.74f},{4.62f,1.26f,-2.17f});};
        market("MarketOpen");advance(2.71f);market("MarketTrade");
        view("Cleaning",{1.13f,.93f,-2.66f},{3.59f,.39f,-5.13f});
        auto& intruder=a.add(Merc,{2.38f,1.36f,-2.83f},14,.48f);intruder.awake=intruder.line=true;
        advance(.26f);market("MarketAlert");
        a.gunNoise({1,1.55f,-1.8f});advance(.39f);market("MarketEscape");
        advance(1.1f);market("MarketClosed");
        a.drones.clear();advance(11);market("MarketReturn");
        a.time=.66f;view("Repairs",{-.83f,2.11f,-8.82f},{-3.71f,2.33f,-10.9f});
        setup(0);
        for(int i=0;i<2;i++){
            a.time=.89f+i*1.23f;
            view(i?"TrafficB":"TrafficA",{0,1.65f,0},{0,6.7f,-14});
        }
        a.project=Contract::read(root/"contracts"/"tidal-lock.rift");
        setup(50);
        for(int i=0;i<2;i++){
            a.time=1.02f+i*1.11f;
            view(i?"OrbitB":"OrbitA",{0,1.65f,0},{0,4.6f,-12});
        }
        return 0;
    }
    if(still&&has(L"--reference")){
        int stop=1;
        for(auto& a:args)if(a.starts_with(L"--stop="))stop=std::stoi(a.substr(7));
        if(stop<1||stop>(project?5:75))throw std::invalid_argument("Reference stop outside contract");
        Game level;level.project=project;level.tuning=settings.effective;
        level.restore({(project?project->base:0)+stop-1});level.spawn();
        level.drones.clear();level.life.people.clear();level.time=1.18f;level.player=mousePilot(0,0,level.time);level.placeHands();
        r.captureAll=true;
        constexpr UINT w=960,h=540;
        r.desktop(nullptr,w,h);
        auto camera=perspective(Frame{{0,1.65f,0}},float(w)/h,.575f);
        r.begin(level,float(w)/h,.575f,false);r.interfaceVB.count=r.gun.count=0;
        r.figures.weapons.clear();r.weather.count=0;
        r.render(camera,r.monitor.rtv.Get(),w,h);
        r.timing.end(r.ctx.Get());r.capture(r.monitor.tex.Get(),out/"raster.bmp");
        Mesh shell;places::build(shell,level);places::dynamic(shell,level);models::fixtures(shell,level);
        V power=level.act()==1?V{.49f,.57f,.93f}:level.smelter()?V{.88f,1.24f,1.65f}:V{3.3f,2.56f,2.12f};
        rift::exportReference(out,shell,camera,level.index+1,r.g.sun,power,level.act()==0?V{.31f,.44f,.62f}:V{.054f,.076f,.139f});
        trace<<"Reference static faces "<<shell.v.size()/3<<" effective RTX "<<r.transport.accelerated<<std::endl;
        return 0;
    }
    if(still){capture(r,out,fast,project,has(L"--scans"));return 0;}
    int w=vr?700:fast?1152:1600;
    w=min(w,(GetSystemMetrics(SM_CXSCREEN)-60)&~15);
    int h=vr?int(w*float(vr->height)/vr->width):w*9/16;
    if(h>GetSystemMetrics(SM_CYSCREEN)-105){
        int fit=max(320,GetSystemMetrics(SM_CYSCREEN)-105);w=w*fit/h;h=fit;
    }
    if(!batch){openWindow(w,h);r.desktop(window,w,h);}
    if(vr && !batch){r.mirrorW=w;r.mirrorH=h;}
#ifdef RIFT_NATIVE12
    r.inVR=bool(vr);
    const bool testInputs=test&&has(L"--test-temporal-inputs")&&!quality;
    if(test&&r.dlss){
        openWindow(w,h,false);r.desktop(window,w,h);r.mirrorW=w;r.mirrorH=h;
    }
    if(r.dlss||testInputs){
        try{r.startUpscaler(vr?vr->width:UINT(w),vr?vr->height:UINT(h),vr?2u:1u,testInputs);}
        catch(const std::exception& e){
            if(testInputs)throw;
            trace<<"DLSS initialization failed: "<<e.what()<<std::endl;r.dlss.reset();
        }
    }
#endif
#ifdef RIFT_NATIVE12
    caps.dlss=r.dlss&&r.dlss->active;caps.temporalInputs=r.testingInputs;
#endif
    settings.resolve(caps);
    blacktide::applyLive(r,settings.effective);
    if(test||has(L"--report"))std::ofstream(out/"Capabilities.json")<<settings.capabilities()<<'\n';
    rift::sdk::Trace cpu;
    if(r.timing.profile)cpu.open(out/"CpuTimes.csv");
    rift::sdk::Observe tracing(r.timing.profile?&cpu:nullptr);
    blacktide::Refresh edits;
    edits.bind(launch,has(L"--watch"),has(L"--watch-assets"));
    Sound audio;audio.musicOn=settings.effective.music;audio.procedural=has(L"--procedural-music");
    bool audioTest=test&&has(L"--test-audio");
    audio.headphones=!has(L"--speakers");
    if((!batch||audioTest)&&!has(L"--mute")){audio.init();if(has(L"--radio"))audio.enableRadio();}
    Game game;game.tuning=settings.effective;
    int slot=1,beginAt=0;
    for(auto &arg:args){
        if(arg.starts_with(L"--slot="))slot=clamp(std::stoi(arg.substr(7)),1,9);
        if(arg.starts_with(L"--stop="))beginAt=clamp(std::stoi(arg.substr(7)),1,story::count);
    }
    if(project){
        game.project=project;beginAt=project->base+clamp(beginAt,1,5);
        if(has(L"--range"))throw std::runtime_error("Select a contract or the training range");
    }
    game.practice=batch||smoke||beginAt>0;
    game.comfort=has(L"--comfort")?Mode::Comfort:has(L"--extreme")?Mode::Extreme:Mode::Standard;
    game.voicesOn=game.tuning.voices;game.telemetry=has(L"--stats");
    const auto progress=root.parent_path().parent_path()/("BlackTide-"+std::to_string(slot)+".sav");
    Record record;
    if(beginAt){record.index=beginAt-1;game.restore(record);}
    else if(!game.practice&&readRecord(progress,record)){game.restore(record);}
    if(has(L"--range"))game.beginDrill(0);
    if(test&&game.index==27){
        if(has(L"--underpass"))game.offset=game.plan.sky.low;
        if(has(L"--skybridge"))game.offset=game.plan.sky.high;
    }
    if(test&&game.index==26&&has(L"--stairs"))game.offset=route::point(-.35f,28.34f);
    trace<<"Start stop "<<game.index+1<<" slot "<<slot<<" practice "<<game.practice<<std::endl;
    bool suspended=false;
    auto updateXR=[&](float dt,const rift::sdk::ControllerFrame& sample,bool hold){
                const Pilot p=blacktide::fromXR(sample,game.orbital());
                suspended=hold;
                if(hold){
                    game.drift.release();game.handItem=0;game.player=p;game.placeHands();game.kit.valid=false;game.sounds.clear();
                }else{game.update(r.timing.profile?1.f/90:dt,p);}
                r.begin(game,1,1,paused);
                if(test)trace<<"Frame "<<vr->frames<<" IPD "<<vr->lastIPD<<" head dir "<<-p.head.z.x<<","
                    <<-p.head.z.y<<" aim "<<p.tracked<<" trigger "<<p.fire<<" shots "<<game.shots
                    <<" walk "<<p.strafe<<","<<p.advance<<" offset "<<game.offset.x<<","<<game.offset.z<<" elevation "<<game.offset.y
                    <<" offhand "<<p.offHand<<" jet "<<p.jet<<" focus "<<p.reflex<<" pull "<<p.pull<<" recall "<<p.recall
                    <<" bash "<<p.smash<<" dash "<<p.dash<<" lift "<<game.kit.lift<<" slow "<<game.kit.slow<<std::endl;
        return XRDraw{game.origin(),game.pulse};
    };
    auto start=Clock::now(),last=start;
    while(!quit){
        pump();
        auto now=Clock::now();
        float dt=std::chrono::duration<float>(now-last).count();last=now;
        if(edits.enabled){
            auto generation=launch.weapons.generation();
            edits.poll(dt,launch,r,game);
            if(launch.weapons.generation()!=generation&&(test||has(L"--report")))
                std::ofstream(out/"Capabilities.json")<<settings.capabilities()<<'\n';
        }
        const int beforeFrame=vr?vr->frames:0;
        if(r.timing.profile)cpu.begin();
        if(vr){
            vr->events();if(vr->exit)break;
            if(toggleCenter){vr->center=true;toggleCenter=false;}
            game.sounds.clear();
            suspended=true;
            if(vr->running)vr->frame(r,updateXR,paused,test?out:fs::path{});
            else Sleep(15);
            if(test){
                if(vr->frames>=testFrames){
                    if(r.timing.profile&&vr->frames>beforeFrame)cpu.end(beforeFrame);
                    break;
                }
                if(now-start>std::chrono::seconds(40+testFrames/4))throw std::runtime_error("No stereo frames within 40 seconds.");
            }
        }else{
            if(toggleCenter){yaw=0;pitch=.055f;toggleCenter=false;}
            if(IsIconic(window)){game.sounds.clear();audio.submit(game,true,dt);Sleep(24);continue;}
            Pilot p=mousePilot(yaw,pitch,game.time);
            p.fire=captured&&key(VK_LBUTTON);p.guard=captured&&key(VK_RBUTTON);p.grab=key('E');p.swap=key('Q');
            p.reflex=key('F');p.recall=key('R');p.pull=key('G');p.dash=key(VK_SHIFT);
            p.jet=key('C');p.smash=key('V')||key(VK_MBUTTON);
            if(game.orbital()){
                p.offHand=true;p.left=p.head.at({-.27f,-.22f,-.4f});
                p.port=key('Y');p.starboard=key('B');p.jet=key(VK_SHIFT);p.brake=key('C');
                p.gripLeft=key('G');p.gripRight=key('R');p.pull=p.recall=p.dash=false;
            }
            p.mod=key('1')?1:key('2')?2:key('3')?3:0;
            p.strafe=float(key('D'))-key('A');p.advance=float(key('W'))-key('S');
            float mag=max(1.f,hypotf(p.strafe,p.advance));p.strafe/=mag;p.advance/=mag;
            if(!paused)game.update(dt,p);else game.sounds.clear();
            float aspect=float(w)/h;
            r.begin(game,aspect,.575f,paused);
            r.render(perspective(game.player.head,aspect),r.target(r.monitor.rtv.Get()),w,h);
            r.timing.end(r.ctx.Get());
            HR(r.present(1));
        }
        if(game.dirty){
            if(!game.practice){
                game.savingFailed=!writeRecord(progress,game.checkpoint);
                trace<<"Checkpoint "<<game.index<<" written "<<!game.savingFailed<<std::endl;
            }
            game.dirty=false;
        }
        {rift::sdk::Span audioTime(rift::sdk::Stage::audio);audio.submit(game,paused||suspended,dt);}
        if(r.timing.profile&&vr&&vr->frames>beforeFrame)cpu.end(beforeFrame);
        if(smoke && now-start>std::chrono::seconds(4))break;
    }
    if(vr){
        if(vr->running && !vr->exit){
            paused=true;
            XR(xrRequestExitSession(vr->session));
            auto deadline=Clock::now()+std::chrono::seconds(2);
            while(vr->running && !vr->exit && Clock::now()<deadline){
                vr->events();
                if(vr->running && !vr->exit)vr->frame(r,updateXR,paused,{});
            }
        }
        r.finish();
    }
    if(game.telemetry)game.report();
    if(test){
        if(audioTest){
            unsigned mixed=audio.world?audio.world->audibleBlocks():0;
            trace<<"XAudio2 audible spatial blocks "<<mixed<<", merchant lines "<<audio.listener.sentences<<std::endl;
            if(!mixed)throw std::runtime_error("No world audio in OpenXR test");
        }
        trace<<"Transport views "<<r.transport.dispatches<<" inline DXR "<<r.transport.accelerated
             <<" lights "<<r.clustered.grid.lights.size()<<" of "<<r.candidates.size()<<std::endl;
        trace<<"Submitted "<<vr->frames<<" stereo frames, tracked "<<vr->sawController
            <<", fired "<<vr->sawTrigger<<", IPD "<<vr->lastIPD<<" m"<<std::endl;
        if(game.orbital())trace<<"EVA metres per second "<<length(game.drift.velocity)<<" boosts "<<game.kit.boosts<<std::endl;
        if(vr->frames<testFrames || !(vr->lastIPD>.03f && vr->lastIPD<.10f))return 2;
    }
    return 0;
}
#ifdef RIFT_NATIVE12
extern "C" __declspec(dllexport) int WINAPI RunTide12(){
#else
int WINAPI wWinMain(HINSTANCE,HINSTANCE,PWSTR,int){
#endif
    SetProcessDPIAware();
    CoInitializeEx(nullptr,COINIT_MULTITHREADED);
    wchar_t exe[32768]{};GetModuleFileNameW(nullptr,exe,32768);
    const auto executableDir=fs::path(exe).parent_path();
    root=executableDir/"games"/"black-tide";
    int argc=0;auto argv=CommandLineToArgvW(GetCommandLineW(),&argc);
    vector<std::wstring> args(argv+1,argv+argc);LocalFree(argv);
    if(!args.empty()&&(args[0]==L"sdk"||args[0]==L"test")){
        int status=blacktide::query(args);rift::jobs().shutdown();CoUninitialize();return status;
    }
    std::optional<blacktide::Launch> launch;
    try{launch.emplace(args);}
    catch(const std::exception& e){
        std::ofstream("Riftline.log")<<"ERROR: "<<e.what()<<'\n';
        CoUninitialize();return 2;
    }
#ifndef RIFT_NATIVE12
    if((std::find(args.begin(),args.end(),L"--dx12")!=args.end()||
        launch->settings.requested.upscaler=="dlss-quality"||launch->settings.requested.ultra)&&
       std::find(args.begin(),args.end(),L"--bridge")==args.end()){
        auto path=executableDir/"Riftline12.dll";
        if(auto module=LoadLibraryExW(path.c_str(),nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_DEFAULT_DIRS)){
            using Entry=int (WINAPI*)();
            auto fn=std::bit_cast<Entry>(GetProcAddress(module,"RunTide12"));
            if(fn){
                int result=fn();
                if(result!=112){CoUninitialize();return result;}
            }
        }
    }
#endif
    bool automation=false;
    for(auto &s:args)if(s==L"--xr-test"||s==L"--score-preview"||s==L"--audio-preview"||s==L"--self-test"||s==L"--inspect"||s==L"--capture"||s==L"--window-test")automation=true;
    trace.open((automation?fs::current_path():executableDir)/"Riftline.log");
    int code=1;
    try{code=run(args,*launch);}
    catch(std::exception&e){
        trace<<"ERROR: "<<e.what()<<std::endl;
        if(!automation)MessageBoxA(nullptr,e.what(),"Riftline",MB_ICONERROR);
    }
    mouse(false);if(window)DestroyWindow(window);
    trace<<"Exit "<<code<<std::endl;
#ifdef RIFT_NATIVE12
    rift::jobs().shutdown();trace.close();
#endif
    CoUninitialize();return code;
}
