// Partial: declarations are added as decompiled units need them.
#pragma once

class CCutsceneMgr
{
public:
    static bool IntroTextIsActiveHack;
private:
    static bool ms_running;
public:
    static bool IsCutsceneRunning() { return ms_running; }
};
