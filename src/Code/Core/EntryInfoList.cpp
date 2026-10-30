#include "EntryInfoList.h"
#include "EntryInfoNode.h"
#include "Pools.h"

void *CEntryInfoNode::operator new(size_t nSize)
{
    return CPools::GetEntryInfoNodePool().New();
}

void CEntryInfoNode::operator delete(void *pVoid)
{
    CPools::GetEntryInfoNodePool().Delete((CEntryInfoNode *)pVoid);
}

void CEntryInfoList::Flush()
{
    CEntryInfoNode *pNode = GetHeadPtr();
    while (pNode)
    {
        CEntryInfoNode *pNext = pNode->GetNextPtr();
        pNode->Remove(*this);
        delete pNode;
        pNode = pNext;
    }
}
