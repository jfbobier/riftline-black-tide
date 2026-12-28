// SPDX-License-Identifier: MIT
#pragma once
// Hand-authored footprints read from the approach towards the objective.
// Each space separates 4.8 m deep rows. A column is 2.56 m wide.
// . street, i interior, c counter, # solid, o void
// + balcony, I upstairs room, ^/v open stair, a/b enclosed stair
// >> and << climb across two columns in the indicated direction.
namespace route {
struct District {const char *name,*rows;};
constexpr District atlas[]={
    // Spillway 07
    {"INTAKE HALL","##ii... ##ai^.# #III+oo #b##v.. #ii..i#"},
    {"GAUGE HOUSE","..iic## .#aii## .oII+++ .##I##v ...b.ii"},
    {"SLUICE CONTROL","i.i.... i.##a.# ii#II.# #i#b### #i..ii#"},
    {"FLOODWALL",".o...o. .o^o^o. .o+o+o. #o+++o# #oovooc"},
    {"TUG OFFICE","##iiic# #i#iai# #i>>I## #i##b## .ici..#"},
    // Turbine banks
    {"STEAM WELLS",".c#.... ^##^.#. ++++#.. v##v##. ..cii.#"},
    {"RUNNER ROOM","##ii... ##ia.^. #III++# #b##.v# .ic...#"},
    {"PUMP SIXTY","..##iii i.##iai i>>I#II ###I#b# .iib.i."},
    {"REVERSAL","#i..ii# ci#.ia# ##iiII# ..##b.# .i.cii#"},
    {"BLOWDOWN","...#ii# .#^#ia# ##+oII# #+++Ib# #v##ci."},
    // Relay gardens
    {"GARDEN RELAY","#..c.## #^##^## #++++o# #v##+o# ...#v.#"},
    {"DISH ARRAY",".iic... #ia#.#. ++I<<.. v#####. ..ci.i."},
    {"ROOFLINE","oo...oo oo^^#oo +++++++ v#oo##v ..c...i"},
    {"RECEIVER","i..#..i i#^#^#i i#+++o. .#v#vo. c..i..c"},
    {"DIRECTOR TOWER","##iii## ##iai## #+III+# #v###v# .ii#ii."},
    // Crown exchange
    {"TRADE FLOOR",".iiiii. .ic#ci. .ia#aic #IIII## ##b#b## .ciii.."},
    {"NOTARY",".#ici#. .#iai#. .#III#. c#b#b#c ..ii..."},
    {"FILING STACKS","#iici## #i#ia## #i>>II+ #i##Ib# .iccii."},
    {"PUBLISHING","ic#..ii ii#a#ic ##IIIii #+I#b## #v#ci.."},
    {"COURIER ROOF","ii..c.# ia###^# II++++# #b##v## .ii..i#"},
    // Cloud terminal
    {"TRAM WELL","#..#..# #^ooo^# #+ooo+# #+++++# ##ovo##"},
    {"LIFT MOTOR","ii...ii #a#.#a# #IIIII# #b#b#b# ..ci..."},
    {"DECOY PLATFORM","#cic... ##ia#o^ ##II+o+ #o##+o+ #o..vov"},
    {"DOWN PLATFORM","#i.#.i# #i.#.i# #a##^i# #II++i# #b###i#"},
    {"LIFT CROWN",".i.c.i. #a#o#a# ++IoI++ +#+++#+ v##o##v"},
    // Kite market
    {"NORI KITCHEN","#icii.# #ia#i.# #IIii.c #b#ii.# .ici..."},
    {"LANTERN LOFT","#iic... #iia##^ i>>III+ ii#bI#v .ii.c.."},
    {"RECORDER DEN",".c.iii. .#ai#i. ##II#i. ++I#ci. v##..i."},
    {"SCHOOL CROSSING",".ii..c. .a##^#. o++++.i o+###.i #v.ici."},
    {"DISPATCHER","c..iii# ##^#ai# #++III# #v#Ib## ..ciii#"},
    // Taxi canyon
    {"SKY LANE","o.....o o^#o#^o ++ooo++ +++++++ v#ooo#v"},
    {"CAB RANK","i.c.iic i#^.ia# .#++II# c###Ib# ..cii.."},
    {"TOLL BOOTHS","ci...ic #a#o#a# #I+o+I# #b+o+b# .i...i."},
    {"REPEATER BRIDGE","ii...ii ia#o##i II+++oi #o##voi .ocii.i"},
    {"TOUCHDOWN","..i#i.. #^i#i^# o+I#I+o o+++++o #v###v#"},
    // Ice arcade
    {"COLD LOCKERS","#iiiic# #i#iai# #i#III# #ic##b# .iicii."},
    {"FREEZER","iiic#ii ia#i#ic II#i#i. Ib#i#i. ci.i..."},
    {"NAMESAKE","..cii.# ^##ia## +++II## #o#b#ii #o.icii"},
    {"COLD DOCK","o....co o^#i##o o+#i.ii o+#i#ai ovci#II .i..ib#"},
    {"COLLECTOR OFFICE","##ici## ##iai## .>>II## .##Ib## .i..ci."},
    // Last light clinic
    {"OXYGEN WARD","ii.c.ii ia###ai II#o#II +++++++ v#iii#v"},
    {"TRIAGE",".iciiic .i#iai# .i#II## .ic#b## ..iiic."},
    {"RESCUE STATION","iic.#ii iia.#ic #IIc.ii ##b#aii .ii#II# ci.#b.."},
    {"THEATRE","..iic.. #.ia##. #.II++# #.##Iv# .c.iic."},
    {"ISOLATION","#ii.ii# #ai.ii# #II<<i# #b#c#i# .i...i."},
    // Launch arcade
    {"CHECK IN","..cii.. ^##ia#^ +++II++ +##o##+ vi...iv"},
    {"LAUNCH CONTROL",".iiiic. #i#ai#. #i#II+# #ic##v# .ii..c."},
    {"FUEL GANTRY","..#.#.. #^#.#^# o+++++o ov#o#vo .ci.i.."},
    {"BURN LANE","o.i.i.o o#^#^#o oo+o+oo oo+++oo ..v#v.."},
    {"TOWER","i...c.i ia#o#ai II+++II #b#o#b# .ii.ii."},
    // Peregrine hull
    {"DEBRIS SHIELD","o.....o o^o#o^o o++o++o o#+++oo .oovoo."},
    {"HULL CUT","c.iii.o #.iai.o #.II##o #.b#..o .ci.i.."},
    {"AIRLOCK","##iic## ##ia### ++II<<. v##Iiii ...bci#"},
    {"BREACH","o...ii# o^#ia## o+++Ioo #v##Ioo ci.ib.."},
    {"DISH CRADLE","..#ii.o #^#ai#o #++II+o ##o##vo .ioii.."},
    // Memorial deck
    {"CREW ARCHIVE","iciiiic i#iai#i i#III#i i#b#b#i .ci.ic."},
    {"BLACK BOX",".i...i. .a#o#a. +I#o#I+ +++++++ v##i##v"},
    {"SALVAGE AISLE","c..iiic ##^i#i# #++i#i# #v#ici# ..cii.."},
    {"WITNESS DECK","#ici..# #iai#^# #III++# ##b##v# .ci.ii."},
    {"EVIDENCE VAULT","##iii## ##aic## #II#ii# #b##ci# .iii.i."},
    // Broken centrifuge
    {"COUPLERS",".o...o. ^o#.#o^ +++o+++ +#+++#+ v#ooo#v"},
    {"INNER RING","#..#..# #^ooo^# ++ooo++ o+++++o o#v#v#o"},
    {"PROBE","oii.iio oa#o#ao oI+++Io o+#o#+o ov.i.vo"},
    {"BEARING","c.iii.o ##iai.o ##II<<. #++#i.i #v.i..."},
    {"SPINDLE",".i...i. .a#o#a. +IoooI+ ++ooo++ #+++++# ##v#v##"},
    // Signal spine
    {"DEAD SWITCH",".i.iiic #i.ia## #i#II+# #ic#Iv# .iiib.."},
    {"COMMAND LINK","c..iii. .##aii# .>>II## #i##bi# .i..ci."},
    {"LONG BUS",".oiiio. ^oiaio^ +oIIIo+ +++++++ v#obo#v"},
    {"BACKUP FEED","iiic..# ia##^.# II+++#. #b##v.c .ici..."},
    {"RETURN PATH","#..i..# #^#i#^# #++i++# #v#i#v# ci...ic"},
    // Command fracture
    {"FLOOD OVERRIDE","ii.cii# #a##ai# #IIIII# #b#Ib## .i.cii."},
    {"MINE DECK","o.ici.o o^###^o o++#++o o#+++oo .i.v.i."},
    {"BLAST DOORS","cii.ii# ##a.ai# #II#II# #b###b# .icici."},
    {"HONOR GUARD","ii...ii ia#.#ai I+o.o+I ++o#o++ v#iii#v"},
    {"COMMAND BRIDGE","##ici## ##iai## oIIIIIo o+###+o o++o++o ov###vo"},
};
static_assert(sizeof(atlas)/sizeof(atlas[0])==75);
}
