// SPDX-License-Identifier: MIT
#pragma once
#include <sdk/sdk.hpp>
namespace blacktide {
namespace sdk=rift::sdk;
struct Launch {
    sdk::Config files;
    sdk::Settings settings;
    fs::path arsenalFile;
    sdk::Asset<Arsenal> weapons;
    explicit Launch(const vector<std::wstring>& args){
        files.args=args;files.preset=root/"config"/"default.ini";
        auto user=root.parent_path().parent_path()/"rift.user.ini";
        if(fs::exists(user))files.user=user;
        arsenalFile=root/"config"/"arsenal.ini";
        for(auto& arg:args){
            if(arg.starts_with(L"--config="))files.user=arg.substr(9);
            if(arg.starts_with(L"--live="))files.live=arg.substr(7);
            if(arg.starts_with(L"--arsenal="))arsenalFile=arg.substr(10);
        }
        settings=files.read();settings.resolve({});
    }
    void applyDefaults(){
        weapons.replace([&]{return Arsenal::load(arsenalFile);});
        defaults=*weapons.snapshot();initialOptions=settings.effective;
        rift::jobs().enabled=initialOptions.parallel;
    }
};
inline string scenario(const vector<std::wstring>& args){
    if(args.size()<2||(args[1]!=L"combat.single-press"&&args[1]!=L"input.single-press"))
        throw std::invalid_argument("Unknown headless scenario");
    Game game;game.practice=true;game.restore({27});game.spawn();
    Pilot mouse=mousePilot(0,.04f,0);
    sdk::ControllerFrame frame;
    frame.head=mouse.head;frame.right=mouse.gun;frame.tracked=true;
    frame.buttons.sample(fire,true,true);frame.buttons.sample(recover,true,true);
    game.requireRelease=false;game.drawTime=game.cooldown=0;
    sdk::Trace stats;
    {sdk::Observe observer(&stats);game.update(.01f,fromXR(frame));}
    unsigned edges=0;
    for(unsigned i=0;i<stats.substeps;++i)edges+=frame.buttons.get(bindings,recover,i);
    const auto expected=sdk::Steps::divide(.01f,game.tuning.maxStepHz).count;
    bool ok=edges==1&&game.shots==1&&stats.substeps==expected;
    std::ostringstream s;
    s<<std::boolalpha<<"{\"schemaVersion\":1,\"ok\":"<<ok<<",\"test\":"<<sdk::quote(sdk::utf8(args[1]))
     <<",\"source\":\"games/black-tide/src/game.hpp\",\"frame\":0,\"expected\":{\"shots\":1,\"edges\":1,\"steps\":"<<expected
     <<"},\"actual\":{\"shots\":"<<game.shots<<",\"edges\":"<<edges<<",\"steps\":"<<stats.substeps
     <<"},\"parallel\":"<<game.tuning.parallel<<",\"renderedViews\":0}";
    return s.str();
}
inline int reply(const vector<std::wstring>& args,string body,int code){
    body+='\n';
    for(auto& a:args)if(a.starts_with(L"--output=")){
        std::ofstream out(fs::path(a.substr(9)),std::ios::binary);
        out<<body;out.close();return out?code:3;
    }
    DWORD written=0;
    WriteFile(GetStdHandle(STD_OUTPUT_HANDLE),body.data(),DWORD(body.size()),&written,nullptr);
    return code;
}
inline int query(const vector<std::wstring>& args){
    try{
        Launch launch(args);
        if(args[0]==L"sdk"){
            bool orbital=false;
            for(auto& a:args)if(a.starts_with(L"--contract="))orbital=Contract::read(a.substr(11))->orbital;
            auto body=sdk::describe(args,launch.settings,orbital?evaBindings:bindings);
            if(args.size()==1||args[1]==L"describe"){
                body.pop_back();
                body+=R"(,"game":"Black Tide","gameTests":["combat.single-press","campaign","lighting","openxr"],"config":"games/black-tide/config/arsenal.ini"})";
            }
            return reply(args,body,0);
        }
        launch.applyDefaults();auto result=scenario(args);
        return reply(args,result,result.find("\"ok\":true")!=string::npos?0:1);
    }catch(const std::exception& e){return reply(args,sdk::diagnostic("black-tide",e.what()),2);}
}
inline void applyLive(Renderer& r,const sdk::Options& opt){
    r.lateEnabled=opt.latePose;
    if(opt.shadowCache!=r.cacheShadows){
        r.shopKey=-1;for(auto& state:r.shadowState)state.section=-1;
    }
    r.cacheShadows=opt.shadowCache;
    r.visibility.lod=opt.hlod;
    auto& effects=r.env.data.effects;
    if(opt.ao)effects|=rift::radiance::Occlusion;
    else effects&=~rift::radiance::Occlusion;
    auto& budget=r.timing.budget;
    if(budget.enabled!=opt.adaptive||budget.target!=900.f/opt.targetHz)budget={};
    budget.enabled=opt.adaptive;budget.target=900.f/opt.targetHz;
    r.variableRate=opt.vrs;
#ifdef RIFT_NATIVE12
    if(r.testingInputs){budget.enabled=false;r.variableRate=false;}
#endif
}
struct Refresh {
    sdk::Watch config,textures;
    double remaining=0;
    bool enabled=false;
    void bind(Launch& launch,bool watch,bool images){
        enabled=watch||images||!launch.files.live.empty();
        if(watch||!launch.files.live.empty()){
            auto paths=launch.files.paths();paths.push_back(launch.arsenalFile);
            config.bind(std::move(paths));
        }
        if(images)textures.bind(Materials::files());
    }
    void poll(float dt,Launch& launch,Renderer& r,Game& game){
        if(!enabled||(remaining-=dt)>0)return;
        remaining=.15;
        if(config.changed()){
            try{
                auto next=launch.settings;next.commit(launch.files.read());
                launch.weapons.replace([&]{return Arsenal::load(launch.arsenalFile);});
                launch.settings=std::move(next);
                game.tuning=launch.settings.effective;game.voicesOn=game.tuning.voices;
                game.arsenal=*launch.weapons.snapshot();applyLive(r,game.tuning);
                trace<<"Applied configuration revision "<<launch.weapons.generation()<<std::endl;
            }catch(const std::exception& e){trace<<"Rejected configuration "<<e.what()<<std::endl;}
        }
        if(textures.changed()){
            try{
                Materials replacement;replacement.load(r.device.Get(),r.ctx.Get());
                r.materials=std::move(replacement);r.reflections.reset();
                trace<<"Reloaded material maps"<<std::endl;
            }catch(const std::exception& e){trace<<"Rejected materials "<<e.what()<<std::endl;}
        }
    }
};
}
