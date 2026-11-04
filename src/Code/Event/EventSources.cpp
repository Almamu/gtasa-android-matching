#include "EventSources.h"
#include "Events.h"
#include "../Peds/PedIntelligence.h"

// Who the event's source is to the ped it acts on: a ped threatening it, a friendly ped, any other player
// (IsPlayer's 1 is EVENT_SOURCE_PLAYER), or EVENT_SOURCE_UNDEFINED for any other ped or no ped at all
int CEventSource::ComputeEventSourceType(const CEvent &event, const CPed &pedActedOnByEvent)
{
    CEntity *pSource = event.GetSourceEntity();
    if (pSource && pSource->GetIsTypePed())
    {
        CPed *pSourcePed = (CPed *)pSource;
        CPedIntelligence *pPedIntelligence = pedActedOnByEvent.GetPedIntelligence();
        if (pPedIntelligence->IsThreatenedBy(*pSourcePed))
            return EVENT_SOURCE_THREAT;
        if (pPedIntelligence->IsFriendlyWith(*pSourcePed))
            return EVENT_SOURCE_FRIEND;
        return pSourcePed->IsPlayer();
    }
    return EVENT_SOURCE_UNDEFINED;
}
