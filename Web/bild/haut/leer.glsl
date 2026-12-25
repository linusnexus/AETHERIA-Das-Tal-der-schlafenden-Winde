// Koerper ohne eigene Hautdatei: jeder Teil bekommt die volle Oberflaeche seines Stoffs.
#define SKIN_LOCH
void look(inout Surf s, in SkinIn i) { stoffMat(s, i); }
