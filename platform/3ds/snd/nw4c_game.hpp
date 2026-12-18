// The game's side of the NW4C engine (host/nw4c/nw4c.h): which archive sound a JAudio sound
// is, and whether it is ready to play. Used by snd/JASTrack.cpp, snd/JAUSeqCollection.cpp and
// snd/JAUSeqDataBlockMgr.cpp.

#pragma once

#include "JSystem/JAudio2/JAISound.hpp"

struct JAISeqData;

// What JAudio's sequence data managers hand JAISe and JAISeq instead of BMS data: this marker
// as the data and the archive's sound index as the offset. snd/JASTrack.cpp recognizes it.
extern const char gNw4cSeqMarker[8];

// A music sequence comes with its BMS too (snd/JAUSeqDataBlockMgr.cpp): the data is the BMS,
// the offset's low bits its start, the high bits the archive's sound + 1 (0: none). The BMS
// files are at most 51 KB, the archive has about 4100 sounds.
const u32 NW4C_BMS_OFFSET_BITS = 18;

// The archive sound with the JAudio sound's name (AudSoundNameConverter), or -1.
int nw4cSoundForId(JAISoundID id);

// JAudio's answer for a sound's sequence: 0 none (the sound stops), 1 still loading (asked
// again next frame), 2 ready, with the marker and the sound index in *pData.
int nw4cGamePrepare(JAISoundID id, JAISeqData* pData);

// One sub-frame of the JAudio channels, the ME melodies' notes on the NW4C engine
// (snd/JASChannel.cpp). Called by snd/JASTrack.cpp before nw4cTick.
void nw4cChannelsUpdate();
