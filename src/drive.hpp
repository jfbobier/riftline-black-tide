// SPDX-License-Identifier: MIT
#pragma once
enum class Line {
#define LINE(n,id,caption) n,
#include "chatter.inc"
#undef LINE
    Count
};
struct Phrase {const char *name;int role;const char *text;};
inline constexpr Phrase phrases[]={
#define LINE(n,id,caption) {#n,id,caption},
#include "chatter.inc"
#undef LINE
};
inline constexpr int lineCount=int(Line::Count);
struct Contract {int stop;const char *name;int price;Line intro;};
inline constexpr Contract warrants[]={
    {7,"ROOK",8000,Line::Rook},{28,"SILK",12000,Line::Silk},{38,"BISHOP",15000,Line::Bishop},
    {58,"MANTIS",18000,Line::Mantis},{74,"CAIN",25000,Line::Cain}
};
enum class Trick { Lead,Head,Return,Parry,Pull,Finish,Strike,Arc,Blast,Air,Pin,Cuff,Switch };
enum class Mode { Comfort,Standard,Extreme };
struct Relay {V p;int kind;bool spent=false;};
struct Anchor {V p;float life;};
struct Trail {V a,b;float life;int kind;};
struct Style {
    int chain=0,repeats=0;
    float timer=0,show=0;
    string label;
    Trick last=Trick::Lead;
};
struct Drive {
    float reflex=1,slow=0,fuel=1,lift=0,vy=0,dash=0,tether=0,knock=0,swing=0,spin=0;
    float catchPower=0,catchLife=0,blackout=0,glow=0,combat=0,shock=0,autoFire=0,shatter=0;
    V surge{},flare{},end{},sentry{},breakAt{};
    bool rescue=false,broken=false;int carriedCell=-1;
    vector<Anchor> rounds;
    vector<Relay> relays;
    vector<Trail> trails;
    Style style;
    int mark=-1,spoke=-1,lastLine=-1,speechId=0,pending=-1,priority=0;
    float caption=0,quiet=0,volume=1,pan=0;
    bool open=false,arrived=false;
    int flight=0;
    float progress=0,duration=0;
    V start{},finish{};
    Pilot previous{};
    bool valid=false;
    int swings=0,recalls=0,parries=0,dashes=0,boosts=0,snares=0,stops=0,impacts=0;
};
inline const char*modName(int i){
    static const char*names[]={"WARDEN","GAUNTLET","REFLEX"};
    return names[i];
}
inline const char *modText(int k,int rank){
    static const char*names[][6]={
        {"FIFTH ROUND","SIXTH ROUND","ARMOR PIERCE","RECALL SHOCK","BLAST RETURN","MAX"},
        {"LONG PULL","PARRY WINDOW","SHIELD PUNCH","STUN FIELD","ARC FINISH","MAX"},
        {"MORE TIME","FAST CHARGE","WEAK POINTS","LAST CHANCE","KILL EXTEND","MAX"}
    };
    return names[k][clamp(rank,0,5)];
}
