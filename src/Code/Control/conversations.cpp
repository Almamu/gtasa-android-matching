#include "conversations.h"
#include "gangwars.h"
#include "../Audio/AudioEngine.h"
#include "../Audio/AEPedSpeechAudioEntity.h"
#include "../Clothes/clothes.h"
#include "../Core/Clock.h"
#include "../Core/Debug.h"
#include "../Core/General.h"
#include "../Core/Pad.h"
#include "../Core/Pools.h"
#include "../Core/Stats.h"
#include "../Core/Timer.h"
#include "../Core/player.h"
#include "../Event/Events.h"
#include "../Ragdoll/IKChain.h"
#include "../Maths/Vector.h"
#include "../ModelInfo/ModelInfo.h"
#include "../ModelInfo/VehicleModelInfo.h"
#include "../Peds/Ped.h"
#include "../Peds/copped.h"
#include "../Peds/PedGroup.h"
#include "../Peds/PedIntelligence.h"
#include "../Peds/PlayerPed.h"
#include "../Renderer/weather.h"
#include "../Task/TaskAttack.h"
#include "../Task/TaskBasic.h"
#include "../Text/messages.h"
#include "../Text/text.h"
#include "../Vehicles/Vehicle.h"
#include <string.h>

void MakeUpperCase(char *pString);

CConversationNode CConversations::m_aNodes[50];
CTempConversationNode CConversations::m_aTempNodes[12];
CConversationForPed CConversations::m_aConversations[14];
bool CConversations::m_bSettingUpConversation;
CPed *CConversations::m_pSettingUpConversationPed;
Int32 CConversations::m_SettingUpConversationNumNodes;
Int32 CConversations::m_AwkwardSayStatus;
UInt32 CPedToPlayerConversations::m_State;
CPed *CPedToPlayerConversations::m_pPed;
UInt32 CPedToPlayerConversations::m_Topic;
UInt32 CPedToPlayerConversations::m_StartTime;
UInt32 CPedToPlayerConversations::m_TimeOfLastPlayerConversation;
bool CPedToPlayerConversations::m_bPositiveOpening;
bool CPedToPlayerConversations::m_bPositiveReply;

void CConversationNode::Clear()
{
    m_Name[0] = '\0';
    m_NodeYes = m_NodeNo = -1;
    m_Speech = m_SpeechY = m_SpeechN = 0;
}

void CConversationNode::ClearRecursively()
{
    if (m_NodeYes >= 0)
    {
        CConversations::m_aNodes[m_NodeYes].ClearRecursively();
    }
    if (m_NodeNo >= 0)
    {
        CConversations::m_aNodes[m_NodeNo].ClearRecursively();
    }
    Clear();
}

void CConversationForPed::Clear(bool bDontClearNodes)
{
    if (!bDontClearNodes)
        CConversations::m_aNodes[m_FirstNode].ClearRecursively();

    m_FirstNode = -1;
    m_CurrentNode = -1;
    m_pPed = NULL;
    m_LastChange = 0;
    m_LastTimeWeWereCloseEnough = 0;
}

void CConversations::Clear()
{
    Int32 C;

    for (C = 0; C < 14; C++)
    {
        m_aConversations[C].Clear(true);
    }

    for (C = 0; C < 50; C++)
    {
        m_aNodes[C].Clear();
    }

    m_bSettingUpConversation = false;
    m_AwkwardSayStatus = 0;
}

void CConversations::Update()
{
    switch (m_AwkwardSayStatus)
    {
    case 0:
        break;
    case 1:
        if (AudioEngine.GetMissionAudioLoadingStatus(0) == 1)
        {
            AudioEngine.PlayLoadedMissionAudio(0);
            m_AwkwardSayStatus = 2;
        }
        return;
    case 2:
        if (!AudioEngine.IsMissionAudioSampleFinished(0))
            return;
        m_AwkwardSayStatus = 0;
        break;
    }

    for (Int32 C = 0; C < 14; C++)
    {
        m_aConversations[C].Update();
    }
}

void CConversationForPed::Update()
{
    if (m_pPed && m_bEnabled)
    {
        if (IsPlayerInPositionForConversation(false) == true)
        {
            if (CTimer::GetTimeInMilliseconds() > m_LastTimeWeWereCloseEnough + 10000 ||
                (m_Status == 1 &&
                 (CTimer::GetTimeInMilliseconds() > m_LastChange + 4000 || CPad::GetPad(0)->ConversationNoJustDown() ||
                  CPad::GetPad(0)->ConversationYesJustDown())))
            {
                if (!m_bSuppressSubtitles)
                {
                    CMessages::ClearSmallMessagesOnly();
                    CMessages::AddMessageJumpQ(CConversations::m_aNodes[m_CurrentNode].m_Name,
                                               TheText.Get(CConversations::m_aNodes[m_CurrentNode].m_Name), 4000, 1,
                                               true);
                }
                if (CConversations::m_aNodes[m_CurrentNode].m_Speech > 0)
                    m_pPed->Say(CConversations::m_aNodes[m_CurrentNode].m_Speech, 0, 1.0f, false, false, false);
                if (CConversations::m_aNodes[m_CurrentNode].m_Speech < 0)
                    CConversations::AwkwardSay(-CConversations::m_aNodes[m_CurrentNode].m_Speech, m_pPed);
                m_Status = 2;
                m_LastChange = m_LastTimeWeWereCloseEnough = CTimer::GetTimeInMilliseconds();
            }
            else
            {
                if (CTimer::GetTimeInMilliseconds() > m_LastChange + 400 &&
                    (m_Status == 0 || m_Status == 2 || m_Status == 3))
                {
                    if (CConversations::m_aNodes[m_CurrentNode].m_NodeNo >= 0 &&
                        CPad::GetPad(0)->ConversationNoJustDown())
                    {
                        if (!m_bSuppressSubtitles)
                        {
                            CMessages::ClearSmallMessagesOnly();
                            strcpy(gString, CConversations::m_aNodes[m_CurrentNode].m_Name);
                            strcat(gString, "N");
                            CMessages::AddMessageJumpQ(gString, TheText.Get(gString), 4000, 3, true);
                        }
                        if (CConversations::m_aNodes[m_CurrentNode].m_SpeechN > 0)
                            FindPlayerPed(-1)->Say(CConversations::m_aNodes[m_CurrentNode].m_SpeechN, 0, 1.0f, false,
                                                   false, false);
                        if (CConversations::m_aNodes[m_CurrentNode].m_SpeechN < 0)
                            CConversations::AwkwardSay(-CConversations::m_aNodes[m_CurrentNode].m_SpeechN,
                                                       FindPlayerPed(-1));
                        m_CurrentNode = CConversations::m_aNodes[m_CurrentNode].m_NodeNo;
                        m_LastChange = CTimer::GetTimeInMilliseconds();
                        if (!m_bSuppressSubtitles)
                            CMessages::AddMessage(CConversations::m_aNodes[m_CurrentNode].m_Name,
                                                  TheText.Get(CConversations::m_aNodes[m_CurrentNode].m_Name), 4000, 1,
                                                  true);
                        m_Status = 1;
                    }
                    else if (CConversations::m_aNodes[m_CurrentNode].m_NodeYes >= 0 &&
                             CPad::GetPad(0)->ConversationYesJustDown() == true)
                    {
                        if (!m_bSuppressSubtitles)
                        {
                            CMessages::ClearSmallMessagesOnly();
                            strcpy(gString, CConversations::m_aNodes[m_CurrentNode].m_Name);
                            strcat(gString, "Y");
                            CMessages::AddMessageJumpQ(gString, TheText.Get(gString), 4000, 3, true);
                        }
                        if (CConversations::m_aNodes[m_CurrentNode].m_SpeechY > 0)
                            FindPlayerPed(-1)->Say(CConversations::m_aNodes[m_CurrentNode].m_SpeechY, 0, 1.0f, false,
                                                   false, false);
                        if (CConversations::m_aNodes[m_CurrentNode].m_SpeechY < 0)
                            CConversations::AwkwardSay(-CConversations::m_aNodes[m_CurrentNode].m_SpeechY,
                                                       FindPlayerPed(-1));
                        m_CurrentNode = CConversations::m_aNodes[m_CurrentNode].m_NodeYes;
                        m_LastChange = CTimer::GetTimeInMilliseconds();
                        if (!m_bSuppressSubtitles)
                            CMessages::AddMessage(CConversations::m_aNodes[m_CurrentNode].m_Name,
                                                  TheText.Get(CConversations::m_aNodes[m_CurrentNode].m_Name), 4000, 1,
                                                  true);
                        m_Status = 1;
                    }
                }
                m_LastTimeWeWereCloseEnough = CTimer::GetTimeInMilliseconds();
            }

            if (m_Status == 2 && CTimer::GetTimeInMilliseconds() > m_LastChange + 4000)
            {
                m_Status = 3;
            }
        }
        else
        {
            m_Status = 0;
        }
    }
    else
    {
        m_Status = 0;
    }
}

void CConversations::AwkwardSay(Int32 WhatToSay, CPed *pSpeakingPed)
{
    AudioEngine.PreloadMissionAudio(0, WhatToSay);

    AudioEngine.AttachMissionAudioToPed(0, pSpeakingPed);

    m_AwkwardSayStatus = 1;
}

bool CConversationForPed::IsPlayerInPositionForConversation(bool bRandomConversation)
{
    float Dist = (FindPlayerCoors(-1) - m_pPed->GetPosition()).Magnitude();

    if (Dist > 4.0f)
        return false;

    float DotPr = DotProduct(FindPlayerPed(-1)->GetMatrix().GetForward(), m_pPed->GetMatrix().GetForward());
    if (DotPr > 0.0f)
        return false;

    if (FindPlayerPed(-1)->GetMoveSpeed().Magnitude2D() > 0.01f)
        return false;

    if (m_pPed->pLastDamageEntity == FindPlayerPed(-1) &&
        CTimer::GetTimeInMilliseconds() < m_pPed->LastDamagedTime + 6000)
        return false;

    if (bRandomConversation == true)
    {
        if (CPedGroups::ms_groups[FindPlayerPed(-1)->GetPlayerData()->m_PlayerGroup]
                .GetGroupMembership()
                ->CountMembersExcludingLeader() > 0)
            return false;
    }

    if (FindPlayerPed(-1)->PedIsReadyForConversation(bRandomConversation) == true)
        return m_pPed->PedIsReadyForConversation(bRandomConversation);

    return false;
}

void CConversations::StartSettingUpConversation(CPed *pPed)
{
    m_pSettingUpConversationPed = pPed;
    m_pSettingUpConversationPed->RegisterReference((CEntity **)&m_pSettingUpConversationPed);
    m_SettingUpConversationNumNodes = 0;
    m_bSettingUpConversation = true;
}

void CConversations::DoneSettingUpConversation(bool bSuppressSubtitles)
{
    for (Int32 Node = 0; Node < m_SettingUpConversationNumNodes; Node++)
    {
        m_aTempNodes[Node].m_NodeYes = m_aTempNodes[Node].m_NodeNo = -1;
        for (Int32 LinkNode = 0; LinkNode < m_SettingUpConversationNumNodes; LinkNode++)
        {
            if (!strcmp(m_aTempNodes[Node].m_NameNodeYes, m_aTempNodes[LinkNode].m_Name))
            {
                m_aTempNodes[Node].m_NodeYes = LinkNode;
            }
            if (!strcmp(m_aTempNodes[Node].m_NameNodeNo, m_aTempNodes[LinkNode].m_Name))
            {
                m_aTempNodes[Node].m_NodeNo = LinkNode;
            }
        }
    }

    CConversationForPed *pConv = FindFreeConversationSlot();

    for (Int32 Node = 0; Node < m_SettingUpConversationNumNodes; Node++)
    {
        m_aTempNodes[Node].m_FinalSlot = FindFreeNodeSlot();
    }

    for (Int32 Node = 0; Node < m_SettingUpConversationNumNodes; Node++)
    {
        strcpy(m_aNodes[m_aTempNodes[Node].m_FinalSlot].m_Name, m_aTempNodes[Node].m_Name);
        if (m_aTempNodes[Node].m_NodeYes >= 0)
        {
            m_aNodes[m_aTempNodes[Node].m_FinalSlot].m_NodeYes = m_aTempNodes[m_aTempNodes[Node].m_NodeYes].m_FinalSlot;
        }
        else
        {
            m_aNodes[m_aTempNodes[Node].m_FinalSlot].m_NodeYes = -1;
        }

        if (m_aTempNodes[Node].m_NodeNo >= 0)
        {
            m_aNodes[m_aTempNodes[Node].m_FinalSlot].m_NodeNo = m_aTempNodes[m_aTempNodes[Node].m_NodeNo].m_FinalSlot;
        }
        else
        {
            m_aNodes[m_aTempNodes[Node].m_FinalSlot].m_NodeNo = -1;
        }

        m_aNodes[m_aTempNodes[Node].m_FinalSlot].m_Speech = m_aTempNodes[Node].m_Speech;
        m_aNodes[m_aTempNodes[Node].m_FinalSlot].m_SpeechY = m_aTempNodes[Node].m_SpeechY;
        m_aNodes[m_aTempNodes[Node].m_FinalSlot].m_SpeechN = m_aTempNodes[Node].m_SpeechN;
    }

    pConv->m_FirstNode = pConv->m_CurrentNode = m_aTempNodes[0].m_FinalSlot;
    pConv->m_pPed = m_pSettingUpConversationPed;
    pConv->m_pPed->RegisterReference((CEntity **)&pConv->m_pPed);
    pConv->m_LastChange = CTimer::GetTimeInMilliseconds();
    pConv->m_LastTimeWeWereCloseEnough = 0;
    pConv->m_bEnabled = true;
    pConv->m_bSuppressSubtitles = bSuppressSubtitles;
    pConv->m_Status = 0;

    m_SettingUpConversationNumNodes = 0;
    m_bSettingUpConversation = false;
}

void CConversations::SetUpConversationNode(char *pName, char *pLinkYes, char *pLinkNo, Int32 Speech, Int32 SpeechY,
                                           Int32 SpeechN)
{
    strncpy(m_aTempNodes[m_SettingUpConversationNumNodes].m_Name, pName, 6);
    MakeUpperCase(m_aTempNodes[m_SettingUpConversationNumNodes].m_Name);
    m_aTempNodes[m_SettingUpConversationNumNodes].m_Speech = Speech;
    m_aTempNodes[m_SettingUpConversationNumNodes].m_SpeechY = SpeechY;
    m_aTempNodes[m_SettingUpConversationNumNodes].m_SpeechN = SpeechN;

    if (pLinkYes)
    {
        strncpy(m_aTempNodes[m_SettingUpConversationNumNodes].m_NameNodeYes, pLinkYes, 6);
    }
    else
    {
        m_aTempNodes[m_SettingUpConversationNumNodes].m_NameNodeYes[0] = '\0';
        // the original upper-cases the empty name and not the one it copied
        MakeUpperCase(m_aTempNodes[m_SettingUpConversationNumNodes].m_NameNodeYes);
    }

    if (pLinkNo)
    {
        strncpy(m_aTempNodes[m_SettingUpConversationNumNodes].m_NameNodeNo, pLinkNo, 6);
        MakeUpperCase(m_aTempNodes[m_SettingUpConversationNumNodes].m_NameNodeNo);
    }
    else
    {
        m_aTempNodes[m_SettingUpConversationNumNodes].m_NameNodeNo[0] = '\0';
    }

    m_SettingUpConversationNumNodes++;
}

bool CConversations::IsConversationAtNode(char *pName, CPed *pPed)
{
    CConversationForPed *pConv = FindConversationForPed(pPed);

    if (pConv->m_CurrentNode < 0 || pConv->m_Status == 1)
        return false;

    MakeUpperCase(pName);
    return strcmp(pName, m_aNodes[pConv->m_CurrentNode].m_Name) == 0;
}

void CConversations::RemoveConversationForPed(CPed *pPed)
{
    for (Int32 C = 0; C < 14; C++)
    {
        if (m_aConversations[C].m_pPed == pPed)
        {
            m_aConversations[C].Clear(false);
        }
    }
}

CConversationForPed *CConversations::FindFreeConversationSlot()
{
    for (Int32 C = 0; C < 14; C++)
    {
        if (m_aConversations[C].m_pPed == NULL)
            return &m_aConversations[C];
    }
    return NULL;
}

CConversationForPed *CConversations::FindConversationForPed(CPed *pPed)
{
    for (Int32 C = 0; C < 14; C++)
    {
        if (m_aConversations[C].m_pPed == pPed)
            return &m_aConversations[C];
    }
    return NULL;
}

Int32 CConversations::FindFreeNodeSlot()
{
    for (Int32 C = 0; C < 50; C++)
    {
        if (m_aNodes[C].m_Name[0] == '\0')
        {
            m_aNodes[C].m_Name[0] = 'X';
            m_aNodes[C].m_Name[1] = '\0';
            return C;
        }
    }
    return 0;
}

bool CConversations::IsPlayerInPositionForConversation(CPed *pPed, bool bRandomConversation)
{
    return FindConversationForPed(pPed)->IsPlayerInPositionForConversation(bRandomConversation);
}

void CConversations::EnableConversation(CPed *pPed, bool bEnable)
{
    FindConversationForPed(pPed)->m_bEnabled = bEnable;
}

Int32 CConversations::GetConversationStatus(CPed *pPed)
{
    return FindConversationForPed(pPed)->m_Status;
}

bool CConversations::IsConversationGoingOn()
{
    for (Int32 C = 0; C < 14; C++)
    {
        if (m_aConversations[C].m_Status != 0)
            return true;
    }
    return false;
}

void CPedToPlayerConversations::Clear()
{
    if (m_State)
    {
        CAEPedSpeechAudioEntity::ReleasePlayerConversation();
        m_State = 0;
    }
    m_pPed = NULL;
    m_TimeOfLastPlayerConversation = 0;
}

void CPedToPlayerConversations::Update()
{
    CPed *pPlayerPed = FindPlayerPed(-1);
    static CVehicle *pLastVehicle;
    static Int32 RandomPed;

    if (FindPlayerVehicle(-1, false))
    {
        pLastVehicle = FindPlayerVehicle(-1, false);
        pLastVehicle->RegisterReference((CEntity **)&pLastVehicle);
    }

    switch (m_State)
    {
    case 0:
        if (CTimer::GetTimeInMilliseconds() > m_TimeOfLastPlayerConversation + 30000 && !FindPlayerVehicle(-1, false) &&
            FindPlayerPed(-1)->GetWantedLevel() == 0 && !CConversations::IsConversationGoingOn() &&
            pPlayerPed->PedIsReadyForConversation(true) == true && !CGangWars::bGangWarsActive)
        {
            CPedPool &PedPool = CPools::GetPedPool();
            for (Int32 Attempt = 0; Attempt < 8; Attempt++)
            {
                RandomPed++;
                if (RandomPed >= PedPool.GetSize())
                    RandomPed = 0;

                CPed *pPed = PedPool.GetSlot(RandomPed);
                if (pPed && pPed->GetCharCreatedBy() == RANDOM_CHAR && pPed->PedIsReadyForConversation(true) == true &&
                    !pPed->m_nPedFlags.bHasAScriptBrain && pPed->GetIsOnScreen() == true &&
                    DotProduct(pPed->GetForward(), pPlayerPed->GetPosition() - pPed->GetPosition()) > 0.0f &&
                    DotProduct(pPlayerPed->GetForward(), pPed->GetPosition() - pPlayerPed->GetPosition()) > 0.0f)
                {
                    if ((pPed->GetPosition() - FindPlayerCoors(-1)).Magnitude() < 7.0f)
                    {
                        bool bStarted = false;

                        switch (pPed->GetPedType())
                        {
                        case PEDTYPE_GANG1:
                        case PEDTYPE_GANG3:
                        case PEDTYPE_GANG4:
                        case PEDTYPE_GANG5:
                        case PEDTYPE_GANG6:
                        case PEDTYPE_GANG7:
                        case PEDTYPE_GANG8:
                        case PEDTYPE_GANG9:
                        case PEDTYPE_GANG10:
                            m_Topic = CGeneral::GetRandomNumberInRange(8, 10);
                            break;
                        default:
                            m_Topic = CGeneral::GetRandomNumberInRange(0, 7);
                            break;
                        }

                        if (pPed->m_PedSpeechAudioEntity.WillPedChatAboutTopic(m_Topic))
                        {
                            switch (m_Topic)
                            {
                            case 0:
                                if (pLastVehicle &&
                                    (pLastVehicle->GetPosition() - pPed->GetPosition()).Magnitude2D() < 20.0f)
                                {
                                    switch (
                                        ((CVehicleModelInfo *)CModelInfo::GetModelInfo(pLastVehicle->GetModelIndex()))
                                            ->GetVehicleList())
                                    {
                                    case 2:
                                    case 3:
                                    case 9:
                                        if (pLastVehicle->m_nHealth > 800.0f)
                                        {
                                            if (CAEPedSpeechAudioEntity::RequestPlayerConversation(pPed))
                                            {
                                                m_bPositiveOpening = true;
                                                pPed->Say(57, 0, 1.0f, true, false, false);
                                                bStarted = true;
                                            }
                                        }
                                        break;
                                    case 1:
                                    case 4:
                                    case 5:
                                    case 6:
                                        if (CAEPedSpeechAudioEntity::RequestPlayerConversation(pPed))
                                        {
                                            m_bPositiveOpening = false;
                                            pPed->Say(48, 0, 1.0f, true, false, false);
                                            bStarted = true;
                                        }
                                        break;
                                    }
                                }
                                break;
                            case 1:
                            {
                                Int32 Score = CStats::GetStatValue(66) + (pPed->RandomSeed & 511) + -256.0f;
                                if (Score > 500)
                                {
                                    if (CAEPedSpeechAudioEntity::RequestPlayerConversation(pPed))
                                    {
                                        m_bPositiveOpening = true;
                                        pPed->Say(58, 0, 1.0f, true, false, false);
                                        bStarted = true;
                                    }
                                }
                                else if (Score < 150)
                                {
                                    if (CAEPedSpeechAudioEntity::RequestPlayerConversation(pPed))
                                    {
                                        m_bPositiveOpening = false;
                                        pPed->Say(49, 0, 1.0f, true, false, false);
                                        bStarted = true;
                                    }
                                }
                                break;
                            }
                            case 2:
                            {
                                Int32 Score = CStats::GetStatValue(66) + (pPed->RandomSeed & 511) + -256.0f;
                                if (FindPlayerPed(-1)->GetPlayerData()->m_pClothes->HasVisibleNewHairCut(0) == true)
                                {
                                    if (Score > 500)
                                    {
                                        if (CAEPedSpeechAudioEntity::RequestPlayerConversation(pPed))
                                        {
                                            m_bPositiveOpening = true;
                                            pPed->Say(59, 0, 1.0f, true, false, false);
                                            bStarted = true;
                                        }
                                    }
                                    else if (Score < 150 || CStats::GetStatValue(31) < 5.0f)
                                    {
                                        if (CAEPedSpeechAudioEntity::RequestPlayerConversation(pPed))
                                        {
                                            m_bPositiveOpening = false;
                                            pPed->Say(50, 0, 1.0f, true, false, false);
                                            bStarted = true;
                                        }
                                    }
                                }
                                break;
                            }
                            case 3:
                            {
                                Int32 Fat = CStats::GetStatValue(23) + (UInt8)pPed->RandomSeed + -128.0f;
                                Int32 Muscle = CStats::GetStatValue(21) + (UInt8)pPed->RandomSeed + -128.0f;
                                if (Fat > 400 && Muscle < 250)
                                {
                                    if (CAEPedSpeechAudioEntity::RequestPlayerConversation(pPed))
                                    {
                                        m_bPositiveOpening = true;
                                        pPed->Say(60, 0, 1.0f, true, false, false);
                                        bStarted = true;
                                    }
                                }
                                else if (Muscle > 500 && Fat - Muscle < 200)
                                {
                                    if (CAEPedSpeechAudioEntity::RequestPlayerConversation(pPed))
                                    {
                                        m_bPositiveOpening = false;
                                        pPed->Say(51, 0, 1.0f, true, false, false);
                                        bStarted = true;
                                    }
                                }
                                break;
                            }
                            case 4:
                            {
                                Int32 Score = CStats::GetStatValue(66) + (pPed->RandomSeed & 1023) + -512.0f;
                                if (Score > 700)
                                {
                                    if (CAEPedSpeechAudioEntity::RequestPlayerConversation(pPed))
                                    {
                                        m_bPositiveOpening = true;
                                        pPed->Say(61, 0, 1.0f, true, false, false);
                                        bStarted = true;
                                    }
                                }
                                else if (Score < 300)
                                {
                                    if (CAEPedSpeechAudioEntity::RequestPlayerConversation(pPed))
                                    {
                                        m_bPositiveOpening = false;
                                        pPed->Say(52, 0, 1.0f, true, false, false);
                                        bStarted = true;
                                    }
                                }
                                break;
                            }
                            case 5:
                            {
                                Int32 Score = CStats::GetStatValue(25) + (pPed->RandomSeed & 511) + -256.0f;
                                if (Score > 700)
                                {
                                    if (CAEPedSpeechAudioEntity::RequestPlayerConversation(pPed))
                                    {
                                        m_bPositiveOpening = true;
                                        pPed->Say(62, 0, 1.0f, true, false, false);
                                        bStarted = true;
                                    }
                                }
                                else if (Score < 300)
                                {
                                    if (CAEPedSpeechAudioEntity::RequestPlayerConversation(pPed))
                                    {
                                        m_bPositiveOpening = false;
                                        pPed->Say(53, 0, 1.0f, true, false, false);
                                        bStarted = true;
                                    }
                                }
                                break;
                            }
                            case 6:
                                if (FindPlayerPed(-1)->GetPlayerData()->m_pClothes->HasVisibleTattoo() == true)
                                {
                                    Int32 Score = CGeneral::GetRandomNumberInRange(0, 1000);
                                    if (Score > 700)
                                    {
                                        if (CAEPedSpeechAudioEntity::RequestPlayerConversation(pPed))
                                        {
                                            m_bPositiveOpening = true;
                                            pPed->Say(63, 0, 1.0f, true, false, false);
                                            bStarted = true;
                                        }
                                    }
                                    else if (Score < 300)
                                    {
                                        if (CAEPedSpeechAudioEntity::RequestPlayerConversation(pPed))
                                        {
                                            m_bPositiveOpening = false;
                                            pPed->Say(54, 0, 1.0f, true, false, false);
                                            bStarted = true;
                                        }
                                    }
                                }
                                break;
                            case 7:
                                if (CWeather::Wind < 0.1f)
                                {
                                    if (CClock::GetGameClockHours() >= 7 && CClock::GetGameClockHours() <= 19)
                                    {
                                        if (CAEPedSpeechAudioEntity::RequestPlayerConversation(pPed))
                                        {
                                            m_bPositiveOpening = true;
                                            pPed->Say(64, 0, 1.0f, true, false, false);
                                            bStarted = true;
                                        }
                                    }
                                }
                                else if (CWeather::Wind > 0.5f)
                                {
                                    if (CAEPedSpeechAudioEntity::RequestPlayerConversation(pPed))
                                    {
                                        m_bPositiveOpening = false;
                                        pPed->Say(55, 0, 1.0f, true, false, false);
                                        bStarted = true;
                                    }
                                }
                                break;
                            case 8:
                                if (CAEPedSpeechAudioEntity::RequestPlayerConversation(pPed))
                                {
                                    pPed->Say(251, 0, 1.0f, true, false, false);
                                    m_bPositiveOpening = true;
                                    bStarted = true;
                                }
                                break;
                            case 9:
                                if (CAEPedSpeechAudioEntity::RequestPlayerConversation(pPed))
                                {
                                    pPed->Say(252, 0, 1.0f, true, false, false);
                                    m_bPositiveOpening = true;
                                    bStarted = true;
                                }
                                break;
                            }

                            if (bStarted)
                            {
                                m_State = 1;
                                m_pPed = pPed;
                                m_pPed->RegisterReference((CEntity **)&m_pPed);
                                m_StartTime = m_TimeOfLastPlayerConversation = CTimer::GetTimeInMilliseconds();
                                pPed->DisablePedSpeech(false);
                                g_ikChainMan.LookAt("Ped2Pl_Conversation", pPed, pPlayerPed, 100000, 5, NULL, false,
                                                    0.25f, 500, 8, false);
                                g_ikChainMan.LookAt("Ped2Pl_ConversationP", pPlayerPed, pPed, 100000, 5, NULL, false,
                                                    0.25f, 500, 8, false);
                                return;
                            }

                            if ((CGeneral::GetRandomNumber() & 4095) == 3)
                            {
                                pPed->Say(88, 0, 1.0f, false, false, false);
                                return;
                            }
                        }
                    }
                }
            }
        }
        break;
    case 1:
        if (m_pPed == NULL)
        {
            m_State = 0;
            CAEPedSpeechAudioEntity::ReleasePlayerConversation();
            if (g_ikChainMan.IsLooking(pPlayerPed))
            {
                g_ikChainMan.AbortLookAt(pPlayerPed, 250);
            }
        }
        else if (CTimer::GetTimeInMilliseconds() > m_StartTime + 4000)
        {
            m_State = 0;
            CAEPedSpeechAudioEntity::ReleasePlayerConversation();
            m_pPed->EnablePedSpeech();
            if (g_ikChainMan.IsLooking(pPlayerPed))
            {
                g_ikChainMan.AbortLookAt(pPlayerPed, 250);
            }
            if (g_ikChainMan.IsLooking(m_pPed))
            {
                g_ikChainMan.AbortLookAt(m_pPed, 250);
                if (m_bPositiveOpening)
                    m_pPed->Say(56, 0, 1.0f, false, false, false);
            }
        }
        else if (CPad::GetPad(0)->ConversationYesJustDown() == true)
        {
            if (m_bPositiveOpening)
            {
                switch (m_Topic)
                {
                case 0:
                    pPlayerPed->Say(129, 0, 1.0f, true, false, false);
                    break;
                case 1:
                    pPlayerPed->Say(130, 0, 1.0f, true, false, false);
                    break;
                case 2:
                    pPlayerPed->Say(134, 0, 1.0f, true, false, false);
                    break;
                case 3:
                    pPlayerPed->Say(137, 0, 1.0f, true, false, false);
                    break;
                case 4:
                    pPlayerPed->Say(138, 0, 1.0f, true, false, false);
                    break;
                case 5:
                    pPlayerPed->Say(139, 0, 1.0f, true, false, false);
                    break;
                case 6:
                    pPlayerPed->Say(140, 0, 1.0f, true, false, false);
                    break;
                case 7:
                    pPlayerPed->Say(234, 0, 1.0f, true, false, false);
                    break;
                case 8:
                    pPlayerPed->Say(236, 0, 1.0f, true, false, false);
                    if (CGeneral::GetRandomNumberInRange(0, 100) < 75)
                    {
                        CTaskComplexSequence *pSequence = new CTaskComplexSequence();
                        pSequence->AddTask(new CTaskSimpleStandStill(2000, false, false, 8.0f));
                        pSequence->AddTask(new CTaskComplexKillPedOnFoot(pPlayerPed, -1, 0, 0, 0, 0));
                        CEventScriptCommand Event(3, pSequence, false);
                        m_pPed->GetPedIntelligence()->AddEvent(Event, false);
                    }
                    EndConversation();
                    return;
                case 9:
                    pPlayerPed->Say(107, 0, 1.0f, true, false, false);
                    if (CGeneral::GetRandomNumberInRange(0, 100) < 75)
                    {
                        CTaskComplexSequence *pSequence = new CTaskComplexSequence();
                        pSequence->AddTask(new CTaskSimpleStandStill(2000, false, false, 8.0f));
                        pSequence->AddTask(new CTaskComplexKillPedOnFoot(pPlayerPed, -1, 0, 0, 0, 0));
                        CEventScriptCommand Event(3, pSequence, false);
                        m_pPed->GetPedIntelligence()->AddEvent(Event, false);
                    }
                    EndConversation();
                    return;
                }
            }
            else
            {
                if (m_pPed->GetPedType() == PEDTYPE_PROSTITUTE || m_pPed->GetPedType() == PEDTYPE_CIVFEMALE)
                    pPlayerPed->Say(131, 0, 1.0f, true, false, false);
                else
                    pPlayerPed->Say(132, 0, 1.0f, true, false, false);
            }
            m_State = 3;
            m_StartTime = CTimer::GetTimeInMilliseconds();
        }
        else if (CPad::GetPad(0)->ConversationNoJustDown() == true)
        {
            if (m_bPositiveOpening)
            {
                if (m_Topic == 8)
                {
                    pPlayerPed->Say(235, 0, 1.0f, true, false, false);
                    EndConversation();
                    return;
                }
                if (m_Topic == 9)
                {
                    pPlayerPed->Say(106, 0, 1.0f, true, false, false);
                    EndConversation();
                    return;
                }
                if (m_pPed->GetPedType() == PEDTYPE_PROSTITUTE || m_pPed->GetPedType() == PEDTYPE_CIVFEMALE)
                    pPlayerPed->Say(131, 0, 1.0f, true, false, false);
                else
                    pPlayerPed->Say(132, 0, 1.0f, true, false, false);
                m_State = 2;
                m_StartTime = CTimer::GetTimeInMilliseconds();
                break;
            }
            else
            {
                if (m_pPed->GetPedType() == PEDTYPE_PROSTITUTE || m_pPed->GetPedType() == PEDTYPE_CIVFEMALE)
                    pPlayerPed->Say(135, 0, 1.0f, true, false, false);
                else
                    pPlayerPed->Say(136, 0, 1.0f, true, false, false);

                if (m_pPed->GetPedType() != PEDTYPE_GANG2)
                {
                    if (CGeneral::GetRandomNumberInRange(0, 100) < 40)
                    {
                        CTaskComplexSequence *pSequence = new CTaskComplexSequence();
                        pSequence->AddTask(new CTaskSimpleStandStill(2000, false, false, 8.0f));
                        pSequence->AddTask(new CTaskComplexKillPedOnFoot(pPlayerPed, -1, 0, 0, 0, 0));
                        CEventScriptCommand Event(3, pSequence, false);
                        m_pPed->GetPedIntelligence()->AddEvent(Event, false);
                    }
                }
                m_State = 3;
                m_StartTime = CTimer::GetTimeInMilliseconds();
            }
        }
        break;
    case 2:
        if (m_pPed == NULL)
        {
            m_State = 0;
            CAEPedSpeechAudioEntity::ReleasePlayerConversation();
            if (g_ikChainMan.IsLooking(pPlayerPed))
            {
                g_ikChainMan.AbortLookAt(pPlayerPed, 250);
            }
        }
        else if (CTimer::GetTimeInMilliseconds() > m_StartTime + 3000)
        {
            if (!m_pPed->GetPedTalking())
            {
                m_pPed->Say(133, 0, 1.0f, true, false, false);
                m_State = 3;
                m_StartTime = CTimer::GetTimeInMilliseconds();
            }
        }
        break;
    case 3:
        if (CTimer::GetTimeInMilliseconds() > m_StartTime + 2500 || m_pPed == NULL)
        {
            EndConversation();
        }
        break;
    }
}

void CPedToPlayerConversations::EndConversation()
{
    CPed *pPlayerPed = FindPlayerPed(-1);

    m_State = 0;
    CAEPedSpeechAudioEntity::ReleasePlayerConversation();
    if (m_pPed)
        m_pPed->EnablePedSpeech();

    if (g_ikChainMan.IsLooking(pPlayerPed))
    {
        g_ikChainMan.AbortLookAt(pPlayerPed, 250);
    }

    if (m_pPed && g_ikChainMan.IsLooking(m_pPed))
    {
        g_ikChainMan.AbortLookAt(m_pPed, 250);
    }
}

bool CPed::PedIsInvolvedInConversation()
{
    return this == CPedToPlayerConversations::m_pPed;
}

bool CPed::PedIsReadyForConversation(bool bRandomConversation)
{
    if (m_nPedFlags.bInVehicle || GetPedIntelligence()->GetTaskFighting())
        return false;

    if (bRandomConversation == true && ((CPlayerPed *)FindPlayerPed(-1))->GetWantedLevel())
        return false;

    if (m_eMoveState == PEDMOVE_JOG || m_eMoveState == PEDMOVE_RUN || m_eMoveState == PEDMOVE_SPRINT)
        return false;

    if (CharCreatedBy != MISSION_CHAR)
    {
        if (GetPedIntelligence()->FindTaskByType(CTaskTypes::TASK_COMPLEX_PARTNER_CHAT) ||
            GetPedIntelligence()->m_eventGroup.GetEventOfType(CEventTypes::EVENT_CHAT_PARTNER))
            return false;
    }

    return true;
}
