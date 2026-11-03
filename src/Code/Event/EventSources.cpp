#include "EventSources.h"
#include "Events.h"
#include "../Peds/PedIntelligence.h"

// Who the event's source is to the ped it acts on: 3 a ped threatening it, 2 a friendly ped, 1 any other player,
// 0 any other ped or no ped at all
int CEventSource::ComputeEventSourceType(const CEvent &event, const CPed &pedActedOnByEvent)
{
    CEntity *pSource = event.GetSourceEntity();
    if (pSource && pSource->GetIsTypePed())
    {
        CPed *pSourcePed = (CPed *)pSource;
        CPedIntelligence *pPedIntelligence = pedActedOnByEvent.GetPedIntelligence();
        if (pPedIntelligence->IsThreatenedBy(*pSourcePed))
            return 3;
        if (pPedIntelligence->IsFriendlyWith(*pSourcePed))
            return 2;
        return pSourcePed->IsPlayer();
    }
    return 0;
}
