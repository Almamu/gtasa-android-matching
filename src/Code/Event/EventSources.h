#pragma once

class CEvent;
class CPed;

class CEventSource
{
public:
    CEventSource();
    ~CEventSource();
    static int ComputeEventSourceType(const CEvent &event, const CPed &pedActedOnByEvent);
};
