#pragma once

template <typename Type> struct SArray
{
    unsigned int numAlloced;
    unsigned int numEntries;
    Type *dataPtr;
    SArray();
    SArray(const SArray<Type> &);
    SArray(unsigned int);
    SArray<Type> &operator=(const SArray<Type> &);
    ~SArray();
    void Preallocate(unsigned int);
    void Reserve(unsigned int);
    unsigned int Add(const Type &Item);
    unsigned int AddZeroed(unsigned int);
    unsigned int AddNeg(unsigned int);
    unsigned int AddUninit(unsigned int);
    unsigned int AddArray(const Type *, unsigned int);
    void Remove(unsigned int index);
    void Remove(unsigned int, unsigned int);
    void RemoveUnordered(unsigned int);
    Type Pop();
    void Clear();
    void Dealloc();
    int Find(const Type &);
    unsigned int n() const;
    const Type &operator[](unsigned int index) const;
    Type &operator[](unsigned int index);
    const Type &Last() const;
    Type &Last();
protected:
    void CheckSize(unsigned int neededSize);
    void Realloc(unsigned int newSize);
};
