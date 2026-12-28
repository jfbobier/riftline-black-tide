// SPDX-License-Identifier: MIT
#pragma once
#include "core.hpp"
namespace story {
enum Job { Hunt, Scan, Code, Convoy, Salvo, Duel, Trace, Siege };
struct Scene {
    Job job;
    const char* speaker;
    const char* line;
    const char* objective;
    const char* key="";   // correct beacon in a Trace, commander name in a Duel
};
struct Mission {const char* name;const char* view;Scene scene[5];};
constexpr const char* actName[]={"High water","After dark","The Peregrine"};
constexpr Mission route[]={
{"The warrant","Spillway 07",{
    {Hunt,"Mara","Finch, the bounty is on Elias Voss. Eighty thousand for the man who drowned Pier Nine. His sentries are still here.","Seize the spillway"},
    {Scan,"Finch","Someone painted over the waterline. It reaches the third floor. I want the gate logs.","Read the flood gauges"},
    {Code,"Mara","Voss used an engineer key. I can give you his last access codes. Work from left to right.","Reopen gate control"},
    {Salvo,"Voss","You get paid for one body, hunter. I get paid for every empty building. Watch your head.","Intercept the mine drop"},
    {Trace,"Mara","Ignore the signatures on the file. Look for the tug that pulled him out. Its call sign is a bird that dives for fish.","Identify the tug","OSPREY"}
}},
{"Outflow","Turbine banks",{
    {Convoy,"Mara","Osprey is coming back empty. Keep its pilot alive. She saw where Voss got off.","Escort Osprey"},
    {Hunt,"Iva","He paid me in new city notes. Dry as paper. The rest of us were trying to breathe.","Break the blockade"},
    {Trace,"Iva","I left him at a pump marked with the number of minutes in an hour. That was three hours ago.","Find the pump","60"},
    {Scan,"Finch","These pumps run backwards. He can push the reservoir straight into the homes below us.","Read the pump seals"},
    {Siege,"Mara","The pumps take orders from a relay above the clouds. Cut its local feed before it cycles again.","Sever the pump feed"}
}},
{"Dead air","Relay gardens",{
    {Code,"Mara","Relay maintenance is asking for a shift code. My brother worked nights here. He still owes me a breakfast.","Open the night channel"},
    {Salvo,"Finch","Signal is live. Every antenna on the roof just turned to face me.","Stop the aerial mines"},
    {Hunt,"Voss","They send a bounty hunter because nobody wants to call this a war. Ask your handler who owns the water.","Take the relay roof"},
    {Convoy,"Mara","I have a maintenance crawler carrying the receiver. If we lose it, we lose the trail.","Cover the receiver"},
    {Duel,"Iva","The relay chief rides a salvaged crane rig. We call it the Bell. I would stand back.","Defeat the relay chief","THE BELL"}
}},
{"Vacant title","Crown exchange",{
    {Scan,"Finch","These are deeds. Every house under the spillway sold to one buyer the day before the flood.","Copy the title register"},
    {Trace,"Mara","The buyer uses a shell company. Its emblem is the only thing on this list that can rust.","Find the buyer","IRON"},
    {Siege,"Finch","Iron Civic. Same name that signed the warrant. They want their engineer buried before he talks.","Break the archive locks"},
    {Code,"Mara","Send the deeds to every receiver below the clouds. My family has a right to know.","Publish the evidence"},
    {Convoy,"Iva","A courier got out with a paper copy. He is little, loud and running on one fan. Mind the corners.","Guard the courier"}
}},
{"Last lift","Cloud terminal",{
    {Salvo,"Mara","The lift is carrying evacuees up. Voss has rigged the cables. Burn the charges before they reach the car.","Clear the lift shaft"},
    {Hunt,"Iva","His crew are getting on the down lift. One of them has the remote for the reservoir.","Catch the lift crew"},
    {Scan,"Finch","The remote is a decoy. There is a receipt inside the battery case. A noodle shop in the undercity.","Examine the decoy"},
    {Code,"Mara","The terminal still thinks this is an evacuation drill. Override the lockout. I will guide you down.","Release the down lift"},
    {Duel,"Voss","I left a little insurance at the doors. Tell the people downstairs that the tide is coming.","Destroy the gatekeeper","TURNKEY"}
}},
{"Lantern rain","Kite market",{
    {Trace,"Mara","Find the shop on that receipt. A square of paper, a tail and a string. It flies without an engine.","Find the noodle shop","KITE"},
    {Hunt,"Iva","Voss put a second bounty on the board. Congratulations, Finch. Yours is higher.","Take the market relay"},
    {Scan,"Finch","There is a dry patch on the counter. Someone took a radio and left the microphone running.","Recover the recording"},
    {Convoy,"Nell","I fed him one bowl and now I have a war at my door. My daughter is in that cab. Get her across.","Escort the school cab"},
    {Code,"Nell","He booked a freight launch for midnight. Here is the number for the driver. Tell her Nell sent you.","Call the night dispatcher"}
}},
{"Meter running","Taxi canyon",{
    {Convoy,"Iva","I drive cabs here too. Cover me while I cut across the lanes. We can catch his transfer.","Guard the flying cab"},
    {Trace,"Iva","Three cars share his plates. Listen for the dispatch code. Two dozen. That is the one you want.","Tag the right car","24"},
    {Salvo,"Finch","That car has no driver. It is dumping smart mines over the street.","Shoot down the mines"},
    {Siege,"Mara","The empty car talks to a rooftop antenna. Jam the beam long enough to pull a destination.","Wreck the signal repeaters"},
    {Hunt,"Iva","He switched cars under the fish market. I can smell the ice from here.","Secure the landing"}
}},
{"Cold storage","Ice arcade",{
    {Scan,"Nell","The ice house used to freeze fish for the whole district. Look in the boxes marked for orbit.","Scan the cold lockers"},
    {Code,"Finch","They are shipping pressure suits. All the serial numbers belong to a ship that broke up twelve years ago.","Decode the serials"},
    {Trace,"Mara","The vessel was a rescue ship. Look for the name of a falcon. My brother served aboard her.","Name the wreck","PEREGRINE"},
    {Hunt,"Voss","You heard the name. Good. Ask Mara how a wreck can still command the city floodgates.","Secure the loading dock"},
    {Duel,"Nell","He left his collector in charge of the arcade. That thing has taken its last payment.","Defeat the collector","TITHE"}
}},
{"The missing shift","Last light clinic",{
    {Convoy,"Nell","The last clinic still has oxygen. My neighbors have a way out if that delivery gets through.","Escort the oxygen tanks"},
    {Scan,"Mara","My brother made it off the wreck. He kept a copy of the rescue channel here. I have not heard it since the funeral.","Read the patient archive"},
    {Trace,"Sol","Mara, if you hear this, find our emergency frequency. One more than the number on Spillway Seven.","Tune the rescue radio","08"},
    {Siege,"Sol","The ship is an emergency override for every floodgate. Iron Civic kept it alive. Pull the local fuses first.","Disable the street fuses"},
    {Salvo,"Mara","The clinic lights came back. Every window in the block has a face in it. Do not let him take that away.","Defend the clinic"}
}},
{"Last departure","Launch arcade",{
    {Hunt,"Iva","The launch pad is just beyond the arcade. I can fly you up. I cannot promise a soft landing.","Take the launch strip"},
    {Code,"Mara","Your client offered to double the fee if you destroy the recorder on the wreck. I told them you were busy.","Obtain launch clearance"},
    {Convoy,"Nell","That little tug got my daughter home. Now it gets you to the stars. Bring it back in one piece.","Protect the fuel run"},
    {Salvo,"Iva","Pad is hot. I am opening the hatch. Knock those charges out of our flight path.","Clear the ascent lane"},
    {Duel,"Voss","Take a good look at your city from up here. It is all worth more underwater.","Break the sky patrol","NIGHTJAR"}
}},
{"Silent approach","Peregrine hull",{
    {Salvo,"Iva","We are above the weather. The wreck is in three pieces. The smallest one is shooting at us.","Clear the debris field"},
    {Scan,"Finch","There are fresh welds around the breach. Someone brought a whole machine shop into orbit.","Inspect the torn hull"},
    {Code,"Sol","If the ship has split, use the pressure marks to bring the locks up by hand. I left a sequence.","Cycle the airlocks"},
    {Hunt,"Mara","I have a heartbeat in the forward section. One human. All that steel around him is awake too.","Secure the breach"},
    {Siege,"Finch","He has welded the bridge to a city transmitter. I need to cut the outer array loose.","Cut the antenna array"}
}},
{"Names in glass","Memorial deck",{
    {Trace,"Mara","The crew carried glass tags. Find the one with my brother's name. It means the star nearest home.","Find the crew tag","SOL"},
    {Convoy,"Sol","The recorder has its own little lifeboat. Let it run the length of the ship and it will find a signal.","Shepherd the recorder"},
    {Hunt,"Voss","Those people signed up to save a city. Iron Civic sold their lifeboats. I only learned from the best.","Break the salvage crew"},
    {Scan,"Finch","The recorder has his voice giving the order at Pier Nine. We have enough to bury the entire board.","Copy the bridge log"},
    {Code,"Mara","Keep one copy on your suit. I lost him once. I am not losing his voice to a power failure.","Seal the evidence"}
}},
{"False gravity","Broken centrifuge",{
    {Siege,"Iva","Voss has the remaining ring spinning against the hull. Crack the couplers before it tears free.","Split the couplers"},
    {Salvo,"Finch","Every time that ring comes around it throws another cloud of charges at us.","Stop the spin mines"},
    {Convoy,"Iva","I am moving the tug around the ring to meet you. Cover the docking probe. I need it to see.","Protect the docking probe"},
    {Trace,"Sol","Only one bearing carries power to the bridge. Look for the largest prime among these numbers.","Select the live bearing","17"},
    {Duel,"Mara","The ship's salvage rig is blocking the bearing. Its operator died years ago. Cut it loose.","Destroy the salvage rig","GRAVEDIVER"}
}},
{"The last order","Signal spine",{
    {Scan,"Mara","The flood order is armed. He has it wired to his heartbeat. Kill him now and the gates open.","Trace the dead switch"},
    {Code,"Finch","I can put the rescue channel in charge instead. Sol, you had better have left me one more trick.","Forge the rescue order"},
    {Hunt,"Voss","I was an engineer once. Do you know what it costs to save a street that nobody important lives on?","Hold the signal spine"},
    {Siege,"Mara","The rescue order is through. Break the backup transmitters before he can send a correction.","Destroy the backups"},
    {Convoy,"Iva","The confirmation has to reach the city. Stay with the transmitter until we have an answer.","Guard the return signal"}
}},
{"Black tide","Command fracture",{
    {Trace,"Nell","We have control down here. Send the pressure to the place where the river ends. The houses stay dry.","Divert the reservoir","SEA"},
    {Salvo,"Mara","The water is going out to sea. His pulse can stop now. Watch the breach on your left.","Clear the last mines"},
    {Code,"Finch","Open the bridge. I am done talking to a voice on the radio.","Override the blast doors"},
    {Hunt,"Voss","You saved a street. Tomorrow the board will sell it again. What do you think a bounty hunter can change?","Breach the honor guard"},
    {Duel,"Finch","For a start, I can make sure you never touch those gates again.","Eliminate Elias Voss","ELIAS VOSS"}
}}
};
constexpr int missions=int(std::size(route)), count=missions*5;
static_assert(count==75);
constexpr const char* rules[]={
    "Reach the gold zone. Hold it for 2.6 seconds and extract.",
    "Move to the link zone. Track the cyan scanner with your aim.",
    "Reach the terminal. Tap the digits in the order shown.",
    "Get to the bay. Stop red torpedoes before they hit the shuttle.",
    "Reach the bay. Shoot the mines and spare the blue supplies.",
    "Push to the rig. Shoot its two gold locks and then the pilot.",
    "Reach the terminal. Shoot the beacon matching the radio clue.",
    "Destroy the three gold fuses along the route. Head to the exit."
};
constexpr const char* falseKeys[][2]={
    {"RAVEN","WREN"},{"16","45"},{"SILK","STONE"},{"MOTH","SWIFT"},
    {"12","48"},{"TERN","PELICAN"},{"07","09"},{"LUNA","VEGA"},{"15","21"},{"DAM","TOWN"}
};
inline string beacon(int index,int i){
    int n=0;
    for(int k=0;k<index;k++)if(route[k/5].scene[k%5].job==Trace)n++;
    int good=(index*17+n*5+1)%3;
    if(i==good)return route[index/5].scene[index%5].key;
    return falseKeys[n%std::size(falseKeys)][i>good?i-1:i];
}
inline string caps(string s){
    for(char&c:s)if(c>='a'&&c<='z')c-=32;
    return s;
}
inline string clockText(float t){return two(int(t)/60)+"."+two(int(t)%60);}
}
