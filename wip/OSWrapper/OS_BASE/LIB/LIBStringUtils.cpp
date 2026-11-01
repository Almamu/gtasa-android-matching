// OSWrapper/OS_BASE/LIB/LIBStringUtils.cpp: part of the Code/Android/OSWrapperInt.cpp unity build (see its first comment).

// TODO: 8 bytes short (ratio 0.85). The original narrows the 3-byte case's middle byte to 8 bits (its 0x80 is
// 0xFFFFFF80 in a bfi, the lead byte's or sits at the line's column 18, the right-hand side's start) and so sinks only
// its store into the block it shares with the 2-byte case; ours keeps both in 32 bits. Evidence for the shape: the
// 2-byte lead byte's columns (16:23 is its `|`, 16:51 its `>>`) fit `0xC0 | ((utf16[src] & 0x1F << 6) >> 6)` exactly,
// and the 3-byte middle byte's 21:31 fits the `&` of `((utf16[src] & 0x3F << 6) >> 6) | 0x80`; the else-if's 14:14 and
// 14:25 fit `} else if (utf16[src] < 0x800) {`. charWidth is set first in each case (an alloca store at a block's end
// stops the first SimplifyCFG's sinking; the original sinks the stores pairwise). An `(unsigned char)` cast on the
// middle byte narrows it (ratio 0.948) but contradicts its columns. Tried: operand orders, + instead of |, masks
// after the shift, casts on the lead bytes. 2026-10-31: the original computes the middle byte from the loop's one
// load (lsrs r4, r2, #6 on the uxth'd char, then a bfi with the trailing byte's 0x3FFFFFE: an i8 "or -128", what
// instcombine's trunc-of-logic narrowing gives when the "& 0xFC0" stays on the shared i32 zext); ours reloads
// utf16[src] after the lead byte's store (EarlyCSE can't look past it), and that single-use zext lets instcombine
// move the and into i16, which blocks the narrowing. So the original's middle byte must not reload at that point.
// Also unexplained: the original's retVal has no location at all (ours: constant 1, then 0 after the break), so it
// may never be assigned; the loop line's 9:27 (the null test) and 9:30 (the load) put "&&" at column 27.
int OS_ConvertUTF16toUTF8(unsigned short *utf16, unsigned char *utf8, int bufferLen)
{
    bool retVal = true;
    int i = 0;
    int dest = 0, src = 0, charWidth;
    while (utf16 && utf16[src] != 0)
    {
        unsigned char smallbuf[3];
        if (utf16[src] < 0x80)
        {
            charWidth = 1;
            smallbuf[0] = utf16[src];
        }
        else if (utf16[src] < 0x800)
        {
            charWidth = 2;
            smallbuf[0] = 0xC0 | ((utf16[src] & 0x1F << 6) >> 6);
            smallbuf[1] = (utf16[src] & 0x3F) | 0x80;
        }
        else
        {
            charWidth = 3;
            smallbuf[0] = (utf16[src] >> 12) | 0xE0;
            smallbuf[1] = ((utf16[src] & 0x3F << 6) >> 6) | 0x80;
            smallbuf[2] = (utf16[src] & 0x3F) | 0x80;
        }
        if (dest + charWidth >= bufferLen)
        {
            retVal = false;
            break;
        }
        for (int i = 0; i < charWidth; i++)
            utf8[dest + i] = smallbuf[i];
        dest += charWidth;
        src++;
    }
    utf8[dest] = 0;
    return retVal;
}
