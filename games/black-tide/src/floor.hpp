// SPDX-License-Identifier: MIT
#pragma once
#include "kinetics.hpp"
#include "route.hpp"
namespace kinetics {
inline vector<Solid> collision(const route::Plan& plan){
    vector<Solid> result;
    // The street continues under the elevated floors. Block origins use
    // their bottom faces while both engines take box centres.
    result.push_back({{0,-.18f,1-plan.gate*.5f},{17.92f,.36f,plan.gate+18},true});
    for(auto list:{&plan.walls,&plan.shell,&plan.sky.pieces})
        for(auto&b:*list){
            if(min({b.w,b.d,b.h})<.001f||b.type==route::Shutter)continue;
            bool surface=b.type==route::Step||b.type==route::Slab||b.type==route::Terminal;
            result.push_back({b.p+Y*(.5f*b.h),{b.w,b.h,b.d},surface});
        }
    return result;
}

inline auto buildRoutes(const route::Plan& p){return buildRoutes(collision(p),p.gate);}
inline auto makeWorld(const route::Plan& p,bool low){return makeWorld(collision(p),low);}
}
