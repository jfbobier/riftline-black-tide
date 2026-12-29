// SPDX-License-Identifier: MIT
#pragma once
#include "story.hpp"
#include "districts.hpp"
// Each independently authored five-stop contract owns every string seen
// by the engine. Only immutable references cross into streaming workers.
struct Contract {
    bool foundry=false,orbital=false;
    struct Stop {string name,rules,objective,line,grid;};
    Stop stops[5];int base=0;string title,place,ending;
    story::Mission storyData{};
    static auto read(const fs::path& path){
        std::ifstream file(path);
        if(!file)throw std::runtime_error("Missing contract file");
        auto p=std::make_shared<Contract>();
        int lineNo=0;
        auto error=[&](string what){throw std::runtime_error("Contract line "+std::to_string(lineNo)+" "+what);};
        auto line=[&](size_t limit){
            string s;
            do{++lineNo;if(!std::getline(file,s))error("unexpected EOF");if(!s.empty()&&s.back()=='\r')s.pop_back();}while(s.empty()||s[0]==';');
            if(s.size()>limit||s.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 .,!?_'-/+#^<>")!=string::npos)
                error("invalid character or field length");
            return s;
        };
        if(line(10)!="RIFT1")error("expected RIFT1");
        string preset=line(8);
        if(preset=="MARKET")p->base=25;
        else if(preset=="WRECK")p->base=50;
        else if(preset=="FOUNDRY"){p->base=0;p->foundry=true;}
        else if(preset=="ORBIT"){p->base=50;p->orbital=true;}
        else if(preset!="CITY")error("expected CITY, MARKET, WRECK, FOUNDRY or ORBIT");
        p->title=line(24);p->place=line(18);p->ending=line(143);
        p->storyData.name=p->title.c_str();p->storyData.view=p->place.c_str();
        for(int i=0;i<5;i++){
            auto& s=p->stops[i];s.name=line(21);s.rules=line(12);s.objective=line(28);s.line=line(105);
            story::Job job=story::Hunt;
            if(s.rules=="SCAN")job=story::Scan;
            else if(s.rules=="SIEGE")job=story::Siege;
            else if(s.rules=="CODE")job=story::Code;
            else if(s.rules=="CONVOY")job=story::Convoy;
            else if(s.rules=="SALVO")job=story::Salvo;
            else if(s.rules=="DUEL")job=story::Duel;
            else if(s.rules!="HOLD")error("unknown encounter type");
            p->storyData.scene[i]={job,"Mara",s.line.c_str(),s.objective.c_str(),"WARDEN RIG"};
            int count=0;
            for(;;){
                string row=line(7);
                if(row=="END")break;
                if(++count>6||row.size()!=7||row.find_first_not_of(".ic#o+I^vab<>")!=string::npos)error("expected seven valid tiles");
                for(int k=0;k<7;k++)if(row[k]=='>'||row[k]=='<'){
                    if(k==6||row[k+1]!=row[k])error("unpaired lateral stair");
                    ++k;
                }
                if(!s.grid.empty())s.grid+=' ';
                s.grid+=row;
            }
            if(count<5)error("expected five or six rows");
            for(int j=0;j<i;j++)if(p->stops[j].grid==s.grid)error("duplicate footprint");
        }
        string rest;
        while(std::getline(file,rest))if(rest.find_first_not_of(" \t\r")!=string::npos&&rest[0]!=';')error("extra records");
        return std::shared_ptr<const Contract>(p);
    }
    route::District district(int i)const{return {stops[i].name.c_str(),stops[i].grid.c_str()};}
};
