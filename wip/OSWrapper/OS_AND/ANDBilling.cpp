// OSWrapper/OS_AND/ANDBilling.cpp: part of the Code/Android/OSWrapperInt.cpp unity build (see its first comment).
#include <stdlib.h>
#include <string.h>
#include "OSWrapper/OS_BASE/OS/OSBilling.h"
#include "OSWrapper/OS_BASE/OS/OSEvent.h"
#include "OSWrapper/OS_BASE/OS/OSMutex.h"
#include "OSWrapper/OS_AND/BUILD/jnilibs/war_billing/war_billing.h"

static bool appUsesBilling;
static bool appControlledUpdates;
static bool appDenied;
OSMutex billingMutex;

struct ANDBillingItem
{
    OS_BillingPurchaseID *id;
    bool purchased;
    bool hasEvent;
    OSBillingItemChangeType eventType;
};

ANDBillingItem *items;
int numItems;

ANDBillingItem *AND_BillingGetItem(const char *byId)
{
    for (int i = 0; i < numItems; i++)
    {
        if (strcmp(items[i].id->identifier, byId) == 0)
            return &items[i];
    }
    return NULL;
}

void AND_BillingInit()
{
    // The mutex names are lost (OS_MutexCreate ignores them). Passing none here and in AND_GameServiceInit is a
    // guess that fits one clue: every distinct string literal takes a number from the module's name counter, and
    // the original's second array destructor is __cxx_global_array_dtor.42, two fewer than with a name in each
    billingMutex = OS_MutexCreate(NULL);
}

void AND_BillingShutdown()
{
    if (items)
    {
        free(items);
        numItems = 0;
        items = NULL;
    }
    OS_MutexDelete(billingMutex);
    billingMutex = NULL;
}

void AND_BillingUpdate(bool calledFromApp)
{
    if (appControlledUpdates && !calledFromApp)
        return;
    appControlledUpdates = calledFromApp;
    if (!appUsesBilling)
        return;
    OS_MutexObtain(billingMutex);
    for (int i = 0; i < numItems; i++)
    {
        if (items[i].hasEvent)
        {
            items[i].hasEvent = false;
            switch (items[i].eventType)
            {
            case OSIC_Purchased:
            case OSIC_Restored:
            case OSIC_Cached:
                items[i].purchased = true;
                break;
            case OSIC_Cancelled:
            case OSIC_Refunded:
                items[i].purchased = false;
                break;
            default:
                break;
            }
            OS_BillingChangeInfo info;
            info.changeType = items[i].eventType;
            info.id = items[i].id;
            OS_ApplicationEvent(OSET_BillingChange, &info);
        }
    }
    OS_MutexRelease(billingMutex);
}

void AND_ConnectionChange(bool isConnected)
{
    OS_MutexObtain(billingMutex);
    appDenied = !isConnected;
    OS_MutexRelease(billingMutex);
}

void AND_SkuChange(const char *sku, int eventId)
{
    ANDBillingItem *item = AND_BillingGetItem(sku);
    if (item)
    {
        OS_MutexObtain(billingMutex);
        item->hasEvent = true;
        item->eventType = (OSBillingItemChangeType)eventId;
        OS_MutexRelease(billingMutex);
    }
}

void OS_BillingUpdate()
{
    AND_BillingUpdate(true);
}

void OS_BillingSubmitPurchaseIDs(OS_BillingPurchaseID *ids, int num)
{
    items = (ANDBillingItem *)malloc(num * sizeof(ANDBillingItem));
    numItems = num;
    for (int i = 0; i < num; i++)
    {
        items[i].id = &ids[i];
        items[i].purchased = false;
        items[i].hasEvent = false;
        items[i].eventType = OSIC_Cancelled;
    }
    appUsesBilling = true;
    for (int i = 0; i < numItems; i++)
        WarBilling_AddSku(items[i].id->identifier);
    WarBilling_InitBilling();
}

void OS_BillingSetKey(const char *key)
{
    WarBilling_SetBillingKey(key);
}

void OS_BillingRestorePurchases()
{
}

bool OS_BillingPurchaseRequest(const char *identifier)
{
    ANDBillingItem *item = AND_BillingGetItem(identifier);
    if (item && item->purchased)
        return false;
    if (!appUsesBilling || appDenied)
        return false;
    return WarBilling_RequestPurchase(identifier);
}

bool OS_BillingIsPurchased(const char *identifier)
{
    ANDBillingItem *item = AND_BillingGetItem(identifier);
    if (item)
        return item->purchased;
    return false;
}

const char *OS_BillingPurchasePrice(const char *identifier)
{
    if (!appUsesBilling || appDenied)
        return NULL;
    ANDBillingItem *item = AND_BillingGetItem(identifier);
    if (!item)
        return NULL;
    return strdup(WarBilling_LocalizedPrice(identifier));
}

OSBillingConnection OS_BillingConnectionStatus()
{
    if (!appUsesBilling)
        return OSBC_Disconnected;
    if (appDenied)
        return OSBC_Disqualified;
    return OSBC_Connected;
}
