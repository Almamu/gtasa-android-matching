#pragma once

#include "WidgetRegion.h"

class CWidgetRegionResponse : public CWidgetRegion
{
    bool m_bTapped;
    bool m_bDoubleTapped;

public:
    CWidgetRegionResponse(const char *, const WidgetPosition &);
    virtual ~CWidgetRegionResponse() {}
    virtual const char *GetName() { return "Response"; }
    virtual void Update();
    virtual void Draw();
    bool GetTapped() { return m_bTapped; }
    bool GetDoubleTapped() { return m_bDoubleTapped; }
};
