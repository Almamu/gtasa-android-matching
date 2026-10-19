#include "EventSources.h"
#include "Events.h"
#include "../Peds/PedIntelligence.h"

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
