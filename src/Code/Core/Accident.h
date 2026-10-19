#pragma once

class CPed;
class CVector;

class CAccident
{
public:
    CPed *m_pInjuredPed;
    bool m_bBeingDealtWith;
    bool m_bHealed;
    // the DWARF also declares CAccident(), CAccident(CPed *) and ~CAccident(), but no unit defines or calls them and
    // CAccidentManager's array is built without them: declaring them here would make it call them
    bool IsFree() const;
};

class CAccidentManager
{
    friend CAccidentManager *GetAccidentManager();

    CAccident m_accidents[16];
public:
    ~CAccidentManager();
    void ReportAccident(CPed *pInjuredPed);
    int ComputeNoOfFreeAccidents() const;
    CAccident *GetNearestFreeAccident(const CVector &vPos, bool bCorpseMustHaveHead);
    CAccident *GetNearestFreeAccidentExceptThisOne(const CVector &vPos, CAccident *exclude, bool bCorpseMustHaveHead);
private:
    CAccidentManager();
};

// defined in accident.cpp
CAccidentManager *GetAccidentManager();
