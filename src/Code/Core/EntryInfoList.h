#pragma once

class CEntryInfoNode;

class CEntryInfoList
{
protected:
    friend class CEntryInfoNode;
    CEntryInfoNode *m_pHead;
public:
    CEntryInfoList();
    ~CEntryInfoList();
    void Flush();
    CEntryInfoNode *GetHeadPtr() { return m_pHead; }
};
