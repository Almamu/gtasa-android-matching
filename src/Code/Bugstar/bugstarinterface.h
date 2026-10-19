// Partial: declarations are added as decompiled units need them.
#pragma once

class CBugstarNetwork
{
public:
    CBugstarNetwork() {}
    virtual ~CBugstarNetwork() {}
    virtual unsigned int Connect(unsigned int, char *) = 0;
    virtual unsigned int Disconnect(int) = 0;
    virtual int SendBytes(int, void *, long unsigned int) = 0;
    virtual int RecvBytes(int, void *, long unsigned int) = 0;
};
