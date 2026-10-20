// Partial: declarations are added as decompiled units need them.
#pragma once

class CCutsceneMgr
{
public:
    static bool IntroTextIsActiveHack;
private:
    static bool ms_running;
    static bool ms_cutsceneProcessing;
public:
    static bool IsCutsceneRunning() { return ms_running; }
    static bool IsCutsceneProcessing() { return ms_cutsceneProcessing; }
};
