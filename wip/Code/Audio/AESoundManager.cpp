// Work in progress, not built: the functions of Code/Audio/AESoundManager.cpp written so far, in the original's order.
// Compile with -Isrc -Isrc/Code/Audio to check them (docs/headers.md).
#include "AESoundManager.h"

Int16 CAESoundManager::AreSoundsPlayingInBankSlot(Int16 BankSlotID)
{
    Bool8 bFound = false;
    for (int i = 0; i < 300; i++)
    {
        if (m_VirtuallyPlayingSoundList[i].GetCurrentlyInUse() &&
            m_VirtuallyPlayingSoundList[i].GetBankSlotID() == BankSlotID)
        {
            if (m_VirtuallyPlayingSoundList[i].GetPhysicallyPlaying())
                return 2;
            bFound = true;
        }
    }
    return bFound ? 1 : 0;
}

Int16 CAESoundManager::AreSoundsOfThisEventPlayingForThisEntity(Int16 nAudioEvent, CAEAudioEntity *pAudioEntity)
{
    Bool8 bFound = false;
    for (int i = 0; i < 300; i++)
    {
        if (m_VirtuallyPlayingSoundList[i].GetCurrentlyInUse() &&
            m_VirtuallyPlayingSoundList[i].GetAudioEvent() == nAudioEvent &&
            m_VirtuallyPlayingSoundList[i].GetpAudioEntity() == pAudioEntity)
        {
            if (m_VirtuallyPlayingSoundList[i].GetPhysicallyPlaying())
                return 2;
            bFound = true;
        }
    }
    return bFound ? 1 : 0;
}
