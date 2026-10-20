// Partial: declarations are added as decompiled units need them.
#pragma once

// defined in CloudSaves.cpp; that this header declares them is unconfirmed
bool IsSCCloudAvailable();
void SaveGameToSCCloud(int SlotNum, const char *saveGameData, int filesize);
void SCCloudSaveStateUpdate();

// C, defined outside the game code (no DWARF); its declaration's home is unconfirmed
extern "C" const char *GetRockstarID();
