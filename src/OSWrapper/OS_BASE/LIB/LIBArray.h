#pragma once

template <typename Type> struct OSArray
{
    unsigned int numAlloced;
    unsigned int numEntries;
    Type *dataPtr;
    OSArray();
    OSArray(const OSArray<Type> &);
    OSArray(unsigned int);
    OSArray<Type> &operator=(const OSArray<Type> &);
    ~OSArray();
    void Preallocate(unsigned int);
    void Reserve(unsigned int numItems);
    unsigned int Add(const Type &Item);
    unsigned int AddZeroed(unsigned int numToAdd);
    unsigned int AddNeg(unsigned int);
    unsigned int AddUninit(unsigned int numToAdd);
    unsigned int AddArray(const Type *Items, unsigned int count);
    void Remove(unsigned int index);
    void Remove(unsigned int index, unsigned int count);
    void RemoveUnordered(unsigned int index);
    Type Pop();
    void Clear();
    void Dealloc();
    int Find(const Type &Item);
    unsigned int n() const { return numEntries; }
    const Type &operator[](unsigned int index) const;
    Type &operator[](unsigned int index);
    const Type &Last() const;
    Type &Last();
    void Shrink();
protected:
    void CheckSize(unsigned int neededSize);
    void Realloc(unsigned int newSize);
};
