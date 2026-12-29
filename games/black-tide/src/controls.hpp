// SPDX-License-Identifier: MIT
#pragma once
#include "core.hpp"
struct Pilot {
    Frame head,gun,left;
    bool offHand=false,recall=false,reflex=false,pull=false,smash=false,jet=false,dash=false,gesture=false;
    bool port=false,starboard=false,gripLeft=false,gripRight=false,brake=false;
    int mod=0;
    bool fire=false,guard=false,grab=false,swap=false,vr=false,tracked=true;
    float strafe=0,advance=0;
};

#include <sdk/sdk.hpp>
namespace blacktide {
using rift::sdk::Action;
using rift::sdk::Hand;
using rift::sdk::Control;
using rift::sdk::Edge;
enum Button : size_t {recall,reflex,grapple,boost,fire,shield,recover,holster};
inline constexpr Action actions[]={
    {"recall", Hand::right,Control::squeeze},
    {"reflex", Hand::right,Control::stickClick},
    {"grapple",Hand::left, Control::squeeze},
    {"boost",  Hand::left, Control::stickClick},
    {"fire",   Hand::right,Control::trigger},
    {"shield", Hand::left, Control::trigger},
    {"recover",Hand::right,Control::primary,  Edge::pressed},
    {"holster",Hand::left, Control::secondary,Edge::pressed}
};
inline constexpr rift::sdk::ActionMap bindings{actions};
inline constexpr Action evaActions[]={
    {"grip_right",Hand::right,Control::squeeze},
    actions[reflex],
    {"grip_left",Hand::left,Control::squeeze},
    actions[boost],actions[fire],actions[shield],actions[recover],
    {"thrust_left",Hand::left,Control::secondary},
    {"thrust_right",Hand::right,Control::secondary}
};
inline constexpr rift::sdk::ActionMap evaBindings{evaActions};
inline Pilot fromXR(const rift::sdk::ControllerFrame& sample,bool eva=false){
    auto down=[&](size_t b){return sample.buttons.get(eva?evaBindings:bindings,b);};
    Pilot p;p.vr=true;p.head=sample.head;p.gun=sample.right;p.left=sample.left;
    p.offHand=sample.offHand;p.tracked=sample.tracked;
    p.fire=down(fire);p.guard=down(shield);p.grab=down(recover);p.swap=down(holster);
    p.recall=down(recall);p.reflex=down(reflex);p.pull=down(grapple);p.jet=down(boost);
    if(eva){
        p.port=down(holster);p.starboard=down(8);
        p.gripLeft=down(grapple);p.gripRight=down(recall);
        p.recall=p.pull=p.swap=false;
    }
    p.strafe=sample.strafe;p.advance=sample.advance;
    if(fabsf(sample.turnX)<.56f){p.smash=sample.turnY>.72f;p.dash=sample.turnY<-.72f;}
    return p;
}
}
