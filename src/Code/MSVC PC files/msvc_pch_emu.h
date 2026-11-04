#pragma once

// DWORD is 32 bits on both: the DWARF has two definitions, `unsigned int` at line 245 in the arm64 build and `long
// unsigned int` at line 247 in the armv7 one, so the original header chose by target, arm64's first
#if defined(__aarch64__)
typedef unsigned int DWORD;
#else
typedef long unsigned int DWORD;
#endif

typedef unsigned int UINT;

typedef void *LPVOID;

typedef unsigned short WORD;

typedef unsigned char BYTE;
