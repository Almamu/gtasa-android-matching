// Partial: declarations are added as decompiled units need them.
#pragma once

class RQShader;

class EmuShader
{
public:
    static EmuShader *curCustomShader;
    static RQShader *curSelectedShader;
protected:
    RQShader *shader;
    bool ownsShader;
    unsigned int programFlags;
    unsigned int pCodeHash;
    unsigned int vCodeHash;
    EmuShader *nextShader;
    static EmuShader *ShaderCloset[256];
public:
    static void SetCustomShader(EmuShader *with) { curCustomShader = with; }
    static void RecompileShaders();
    static void AssignShader(bool hasNormals);
    EmuShader(const char *, const char *);
    RQShader *GetShader() const { return shader; }
    ~EmuShader();
};
