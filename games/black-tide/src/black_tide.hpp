// SPDX-License-Identifier: MIT
#pragma once
#include <sdk/sdk.hpp>
namespace blacktide {
struct Gun {float interval,flash,pulse;};
struct Arsenal {
    Gun guns[3]={{.275f,.062f,.46f},{.066f,.062f,.21f},{.05f,.026f,.105f}};
    float walk=2.56f,reflex=.15f;
    static Arsenal load(const fs::path& file){
        Arsenal result;
        auto pairs=rift::sdk::readIni(file);
        auto required=[&](const string& key,double lo,double hi){
            for(auto& [k,v]:pairs)if(k==key){
                try{return rift::sdk::number(v,lo,hi);}
                catch(const std::exception& e){throw std::runtime_error(key+" "+e.what());}
            }
            throw std::runtime_error("Missing "+key+" in "+file.string());
        };
        int id=0;
        for(string prefix:{"warden.","machine.","prism."})
            result.guns[id++]={required(prefix+"interval",.02,2),required(prefix+"flash",0,.2),required(prefix+"pulse",0,1)};
        result.walk=required("finch.walk",.2,6);
        result.reflex=required("finch.reflex",.01,1);
        if(pairs.size()!=11)throw std::runtime_error("Unknown arsenal key in "+file.string());
        return result;
    }
};
// Defaults are installed before starting a campaign, capture or replay.
inline Arsenal defaults;
inline rift::sdk::Options initialOptions;
}
