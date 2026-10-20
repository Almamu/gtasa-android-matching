#pragma once

#include "../Core/dma.h"
#include "Widget.h"
#include "../Maths/Rect.h"

class CWidgetHelpText;
struct QueuedMessage;
struct WidgetPosition;

struct QueuedMessage
{
    GxtChar m_GxtString[400];
    float m_fDisplayPeriod;
    UInt16 m_nStatID;
    float m_fStatRate;
    float m_fStatMaxValue;
    unsigned int m_nConditionFlag;
    QueuedMessage();
    QueuedMessage(GxtChar *, float, UInt16, float, float, unsigned int);
    QueuedMessage(const QueuedMessage &);
    void Clear();
};

class CWidgetHelpText : public CWidget
{
    static const int STATE_IDLE = 0;
    static const int STATE_ANIMATING_IN = 1;
    static const int STATE_WAITING = 2;
    static const int STATE_TRANSITION_OUT = 3;
    static const int STATE_TRANSITION_IN = 4;
    static const int STATE_ANIMATING_OUT = 5;
    static CWidgetHelpText *m_pInstance;
    float m_fTextAlpha;
    float m_fBackdropAlpha;
    float m_fStateTime;
    int m_nState;
    float m_fTextHeight;
    float m_fYOffset;
    CRect m_RectClient;
    QueuedMessage m_messages[10];
public:
    static const int CONDITION_FLAG_ENTER_CAR = 1;
    static const int CONDITION_FLAG_ACCELERATE = 2;
    static const int CONDITION_FLAG_MOVE_CARL = 4;
    static const int CONDITION_FLAG_BRAKE = 8;
    static const int CONDITION_FLAG_RECRUIT_GANG_MEMBER = 16;
    static const int CONDITION_FLAG_BUNNY_HOP = 32;
    static const int CONDITION_FLAG_RADIO_STATION = 64;
    static const int CONDITION_FLAG_ANSWER_PHONE = 128;
    static const int CONDITION_FLAG_ATTACK = 256;
    static const int CONDITION_FLAG_VIEW_STATS = 512;
    static const int CONDITION_FLAG_CLIMB = 1024;
    static const int CONDITION_FLAG_CYCLE_TARGETS = 2048;
    static const int CONDITION_FLAG_CROUCH = 4096;
    static const int CONDITION_FLAG_GRAB = 8192;
private:
    void ConditionSatisfiedInstance(unsigned int nConditionFlag);
    void RenderTopStyle();
    void ProcessMidScreenStyle();
    void ProcessTopStyle();
    void RenderStat(float fX, float fY, bool bMidScreenStyle, float fTextScale);
    int SetFontProps(GxtChar *pString);
    bool UseTopStyle();
public:
    CWidgetHelpText(const char *, const WidgetPosition &);
    virtual ~CWidgetHelpText();  // vtable 0
    void AddMessageToQueue(GxtChar *pMessage, bool bInfinite, UInt16 nStatID, float fStatRate, float fStatMaxValue, unsigned int nConditionFlag);
    static void ConditionSatisfied(unsigned int nConditionFlag);
    void ClearQueue(bool bHardReset);
    virtual const char *GetName();  // vtable 2
    int GetNumQueuedMessages();
    bool IsStringQueued(GxtChar *pMessage);
    void Process();
    virtual void Update();  // vtable 33
    virtual void Visualize();  // vtable 34
};
