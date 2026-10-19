#pragma once

template <typename T0> class EndianValue;  // not defined in the DWARF; guessed

#include <stddef.h>

class EndianBuffer;

// Types used here whose definition isn't in the DWARF: EndianValue<unsigned int>

typedef int int32;

typedef short int16;

typedef unsigned int uint32;

typedef unsigned short uint16;

typedef signed char int8;

typedef unsigned char uint8;

int8 GetEndianBitfield(uint8 bf, uint8 mask, uint8 index);

class EndianBuffer
{
    uint8 *data;
    size_t size;
public:
    EndianBuffer();
    void Reset();
    void Initialize(uint8 *data, size_t size);
    EndianBuffer *operator&() const;
    // template instance: unsigned int Get<unsigned int>(size_t offset);
    unsigned char Get(size_t);
    // template instance: EndianPointer<unsigned int> GetPointer<unsigned int>(int offset);
};

template <typename T> class EndianPointer
{
    EndianBuffer buffer;
    int offset;
public:
    EndianPointer(EndianBuffer &, int);
    EndianValue<T> operator*();
    void Set(const T &value);
    T Get();
    uint8 *ToRawPointer();
    void operator+=(const int &);
    void operator++();
};
