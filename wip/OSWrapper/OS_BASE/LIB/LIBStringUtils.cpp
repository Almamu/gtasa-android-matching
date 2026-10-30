// OSWrapper/OS_BASE/LIB/LIBStringUtils.cpp: part of the Code/Android/OSWrapperInt.cpp unity build (see its first comment).

// TODO: same size, but the original computes the low byte of the 2- and 3-byte cases in a block they share and
// stores smallbuf[0] (2 bytes) and smallbuf[1] (3 bytes) there with one store: its 2- and 3-byte paths join before
// the 1-byte one. The line table has one line for the 2-byte case (16) and two for the 3-byte one (20, 21); the
// 2-byte lead byte is masked with 0x1F there. Tried: store orders, masks, charWidth first, a shared
// smallbuf[charWidth - 1] store.
int OS_ConvertUTF16toUTF8(unsigned short *utf16, unsigned char *utf8, int bufferLen)
{
    bool retVal = true;
    int i;
    int dest = 0, src = 0, charWidth;
    while (utf16 && utf16[src] != 0)
    {
        unsigned char smallbuf[3];
        if (utf16[src] < 0x80)
        {
            smallbuf[0] = utf16[src];
            charWidth = 1;
        }
        else if (utf16[src] < 0x800)
        {
            smallbuf[0] = 0xC0 | (utf16[src] >> 6);
            smallbuf[1] = 0x80 | (utf16[src] & 0x3F);
            charWidth = 2;
        }
        else
        {
            smallbuf[0] = 0xE0 | (utf16[src] >> 12);
            smallbuf[1] = 0x80 | ((utf16[src] >> 6) & 0x3F);
            smallbuf[2] = 0x80 | (utf16[src] & 0x3F);
            charWidth = 3;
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
