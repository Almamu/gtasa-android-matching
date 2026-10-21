// Not matching yet: 23 of 29 functions match. Left:
// - AddToPreviousBriefArray (4 bytes short): the original tests NumberOfPreviousBriefs for 0 before taking 1 off it on
//   the path where the search stopped at an empty slot; adding that test here reorders the comparisons above it.
// - GxtStringCompare (6 bytes long): the original peels the first comparison (reusing the first characters loaded
//   for the lengths) and returns through one block; ours duplicates the return.
// - ClearThisPrint (32 long), ClearThisBigPrint (12 long), InsertStringInString (8 short): not looked at in detail.
// - InsertNumberInString (same size): differs from +0x71.
#include "messages.h"
#include "text.h"
#include "../Control/script.h"
#include "../Core/Timer.h"
#include "../FrontEnd/hud.h"
#include "../Renderer/font.h"
#include <stdio.h>
#include <string.h>

extern "C" bool SkipBriefsClear;
extern "C" float BigMessageInUse[8];

UInt32 TextColourTable[7];
UInt32 BrightTextColourTable[7];

CQueuedMessage CMessages::BIGMessages[8][4];
CQueuedMessage CMessages::BriefMessages[8];
CPreviousMessage CMessages::PreviousBriefs[20];

void CMessages::Init()
{
    Int16 C, Counter2;

    for (C = 0; C < 8; C++)
    {
        for (Counter2 = 0; Counter2 < 4; Counter2++)
        {
            BIGMessages[C][Counter2].pMessage = NULL;
            BIGMessages[C][Counter2].pShortMessage = NULL;
        }
    }

    for (C = 0; C < 8; C++)
    {
        BriefMessages[C].pMessage = NULL;
        BriefMessages[C].pShortMessage = NULL;
    }

    ClearPreviousBriefArray();
}

UInt16 CMessages::GetGxtStringLength(GxtChar *pGxtString)
{
    GxtChar *pCurrChar = pGxtString;
    UInt16 StringLength = 0;

    while (*pCurrChar != 0)
    {
        pCurrChar++;
        StringLength++;
    }

    return StringLength;
}

void CMessages::GxtStringCopy(GxtChar *pDest, GxtChar *pSource, UInt16 MaxLength)
{
    UInt16 loop = 0;

    if (pSource == NULL)
    {
        while (loop < MaxLength - 1)
        {
            pDest[loop] = 0;
            loop++;
        }
    }
    else
    {
        while (loop < MaxLength - 1 && pSource[loop] != 0)
        {
            pDest[loop] = pSource[loop];
            loop++;
        }
    }

    pDest[loop] = 0;
}

Bool8 CMessages::GxtStringCompare(GxtChar *pGxtString1, GxtChar *pGxtString2, UInt16 NumOfCharsToCompare)
{
    UInt16 loop;
    UInt16 FirstLength, SecondLength;

    FirstLength = GetGxtStringLength(pGxtString1);
    SecondLength = GetGxtStringLength(pGxtString2);

    if (FirstLength != SecondLength && (FirstLength < NumOfCharsToCompare || SecondLength < NumOfCharsToCompare))
        return false;

    loop = 0;
    while (loop < NumOfCharsToCompare && pGxtString1[loop] != 0)
    {
        if (pGxtString1[loop] != pGxtString2[loop])
            return false;

        loop++;
    }

    return true;
}

void CMessages::Process()
{
    Int16 CopyIndex;
    UInt16 BigMessageRow;

    for (BigMessageRow = 0; BigMessageRow < 8; BigMessageRow++)
    {
        if (BIGMessages[BigMessageRow][0].pMessage != NULL)
        {
            if (CTimer::GetTimeInMilliseconds() >
                BIGMessages[BigMessageRow][0].WhenStarted + BIGMessages[BigMessageRow][0].Duration)
            {
                BIGMessages[BigMessageRow][0].pMessage = NULL;

                CopyIndex = 0;
                while (CopyIndex < 3 && BIGMessages[BigMessageRow][CopyIndex + 1].pMessage != NULL)
                {
                    BIGMessages[BigMessageRow][CopyIndex] = BIGMessages[BigMessageRow][CopyIndex + 1];
                    CopyIndex++;
                }

                BIGMessages[BigMessageRow][CopyIndex].pMessage = NULL;

                BIGMessages[BigMessageRow][0].WhenStarted = CTimer::GetTimeInMilliseconds();
            }
        }
    }

    if (BriefMessages[0].pMessage != NULL)
    {
        if (CTimer::GetTimeInMilliseconds() > BriefMessages[0].WhenStarted + BriefMessages[0].Duration)
        {
            BriefMessages[0].pMessage = NULL;

            CopyIndex = 0;
            while (CopyIndex < 7 && BriefMessages[CopyIndex + 1].pMessage != NULL)
            {
                BriefMessages[CopyIndex] = BriefMessages[CopyIndex + 1];
                CopyIndex++;
            }

            BriefMessages[CopyIndex].pMessage = NULL;

            BriefMessages[0].WhenStarted = CTimer::GetTimeInMilliseconds();

            if (BriefMessages[0].pMessage != NULL && BriefMessages[0].bAddToPreviousBriefs)
            {
                AddToPreviousBriefArray(BriefMessages[0].TextLabel, BriefMessages[0].pMessage,
                                        BriefMessages[0].NumberToInsert, BriefMessages[0].NumberToInsert2,
                                        BriefMessages[0].NumberToInsert3, BriefMessages[0].NumberToInsert4,
                                        BriefMessages[0].NumberToInsert5, BriefMessages[0].NumberToInsert6,
                                        BriefMessages[0].pShortMessage);
            }
        }
    }
}

void CMessages::Display(Bool8 bBeforeFade)
{
    UInt16 BigMessageRow;
    GxtChar StringToDisplay[400];

    if (bBeforeFade)
    {
        for (BigMessageRow = 0; BigMessageRow < 8; BigMessageRow++)
        {
            InsertNumberInString(
                BIGMessages[BigMessageRow][0].pMessage, BIGMessages[BigMessageRow][0].NumberToInsert,
                BIGMessages[BigMessageRow][0].NumberToInsert2, BIGMessages[BigMessageRow][0].NumberToInsert3,
                BIGMessages[BigMessageRow][0].NumberToInsert4, BIGMessages[BigMessageRow][0].NumberToInsert5,
                BIGMessages[BigMessageRow][0].NumberToInsert6, StringToDisplay);

            InsertStringInString(StringToDisplay, BIGMessages[BigMessageRow][0].pShortMessage);
            CHud::SetBigMessage(StringToDisplay, BigMessageRow);
        }
    }

    if (CTheScripts::bDrawSubtitlesBeforeFade == bBeforeFade)
    {
        InsertNumberInString(BriefMessages[0].pMessage, BriefMessages[0].NumberToInsert,
                             BriefMessages[0].NumberToInsert2, BriefMessages[0].NumberToInsert3,
                             BriefMessages[0].NumberToInsert4, BriefMessages[0].NumberToInsert5,
                             BriefMessages[0].NumberToInsert6, StringToDisplay);

        InsertStringInString(StringToDisplay, BriefMessages[0].pShortMessage);

        CHud::SetMessage(StringToDisplay);
    }
}

Int16 CMessages::CutString(Int16 CharNum, char *pInString, char **ppCutStrings)
{
    Int16 NumStrings = 0;
    Int16 Pos, TotalLength;

    TotalLength = strlen(pInString);
    Pos = 0;

    while (Pos < TotalLength && NumStrings < 8)
    {
        ppCutStrings[NumStrings] = &pInString[Pos];
        NumStrings++;

        if (Pos + CharNum < TotalLength)
        {
            Pos += CharNum;
            while (pInString[Pos] != ' ')
            {
                Pos--;
            }

            pInString[Pos] = 0;
            Pos++;
        }
        else
        {
            Pos = TotalLength;
        }
    }

    return NumStrings;
}

void CMessages::AddMessage(const char *Label, GxtChar *pText, UInt32 Duration, UInt16 Colour, bool bAddToPrevBriefs)
{
    Int16 Index;

    Index = 0;
    while (Index < 8 && BriefMessages[Index].pMessage != NULL)
        Index++;

    if (Index < 8)
    {
        if (Label)
            strncpy(BriefMessages[Index].TextLabel, Label, 8);
        else
            BriefMessages[Index].TextLabel[0] = 0;
        BriefMessages[Index].TextLabel[7] = 0;
        BriefMessages[Index].pMessage = pText;
        BriefMessages[Index].Colour = Colour;
        BriefMessages[Index].Duration = Duration;
        BriefMessages[Index].WhenStarted = CTimer::GetTimeInMilliseconds();
        BriefMessages[Index].NumberToInsert = -1;
        BriefMessages[Index].NumberToInsert2 = -1;
        BriefMessages[Index].NumberToInsert3 = -1;
        BriefMessages[Index].NumberToInsert4 = -1;
        BriefMessages[Index].NumberToInsert5 = -1;
        BriefMessages[Index].NumberToInsert6 = -1;
        BriefMessages[Index].pShortMessage = NULL;
        BriefMessages[Index].bAddToPreviousBriefs = bAddToPrevBriefs;

        if (Index == 0 && bAddToPrevBriefs)
        {
            AddToPreviousBriefArray(
                BriefMessages[0].TextLabel, BriefMessages[0].pMessage, BriefMessages[0].NumberToInsert,
                BriefMessages[0].NumberToInsert2, BriefMessages[0].NumberToInsert3, BriefMessages[0].NumberToInsert4,
                BriefMessages[0].NumberToInsert5, BriefMessages[0].NumberToInsert6, BriefMessages[0].pShortMessage);
        }
    }
}

void CMessages::AddMessageJumpQ(const char *Label, GxtChar *pText, UInt32 Duration, UInt16 Colour,
                                bool bAddToPrevBriefs)
{
    if (Label)
        strncpy(BriefMessages[0].TextLabel, Label, 8);
    else
        BriefMessages[0].TextLabel[0] = 0;
    BriefMessages[0].TextLabel[7] = 0;
    BriefMessages[0].pMessage = pText;
    BriefMessages[0].Colour = Colour;
    BriefMessages[0].Duration = Duration;
    BriefMessages[0].WhenStarted = CTimer::GetTimeInMilliseconds();
    BriefMessages[0].NumberToInsert = -1;
    BriefMessages[0].NumberToInsert2 = -1;
    BriefMessages[0].NumberToInsert3 = -1;
    BriefMessages[0].NumberToInsert4 = -1;
    BriefMessages[0].NumberToInsert5 = -1;
    BriefMessages[0].NumberToInsert6 = -1;
    BriefMessages[0].pShortMessage = NULL;
    BriefMessages[0].bAddToPreviousBriefs = bAddToPrevBriefs;

    if (bAddToPrevBriefs)
    {
        AddToPreviousBriefArray(BriefMessages[0].TextLabel, pText, -1, -1, -1, -1, -1, -1, NULL);
    }
}

void CMessages::ClearMessages(bool8 bIgnoreMissionTitle)
{
    Int16 C, Counter2;

    for (C = 0; C < 8; C++)
    {
        if (!bIgnoreMissionTitle || (C != 1 && C != 4))
        {
            for (Counter2 = 0; Counter2 < 4; Counter2++)
            {
                BIGMessages[C][Counter2].pMessage = NULL;
                BIGMessages[C][Counter2].pShortMessage = NULL;
            }
        }
    }

    for (C = 0; C < 8; C++)
    {
        BriefMessages[C].pMessage = NULL;
        BriefMessages[C].pShortMessage = NULL;
    }
}

void CMessages::ClearSmallMessagesOnly()
{
    for (Int16 C = 0; C < 8; C++)
    {
        BriefMessages[C].pMessage = NULL;
        BriefMessages[C].pShortMessage = NULL;
    }
}

void CMessages::AddBigMessage(GxtChar *pText, UInt32 Duration, UInt16 Row)
{
    BIGMessages[Row][0].pMessage = pText;
    BIGMessages[Row][0].Colour = 0;
    BIGMessages[Row][0].Duration = Duration;
    BIGMessages[Row][0].WhenStarted = CTimer::GetTimeInMilliseconds();
    BIGMessages[Row][0].NumberToInsert = -1;
    BIGMessages[Row][0].NumberToInsert2 = -1;
    BIGMessages[Row][0].NumberToInsert3 = -1;
    BIGMessages[Row][0].NumberToInsert4 = -1;
    BIGMessages[Row][0].NumberToInsert5 = -1;
    BIGMessages[Row][0].NumberToInsert6 = -1;
    BIGMessages[Row][0].pShortMessage = NULL;
}

void CMessages::AddBigMessageQ(GxtChar *pText, UInt32 Duration, UInt16 Row)
{
    Int16 Index;

    Index = 0;
    while (Index < 4 && BIGMessages[Row][Index].pMessage != NULL)
        Index++;

    if (Index < 4)
    {
        BIGMessages[Row][Index].pMessage = pText;
        BIGMessages[Row][Index].Colour = 0;
        BIGMessages[Row][Index].Duration = Duration;
        BIGMessages[Row][Index].WhenStarted = CTimer::GetTimeInMilliseconds();
        BIGMessages[Row][Index].NumberToInsert = -1;
        BIGMessages[Row][Index].NumberToInsert2 = -1;
        BIGMessages[Row][Index].NumberToInsert3 = -1;
        BIGMessages[Row][Index].NumberToInsert4 = -1;
        BIGMessages[Row][Index].NumberToInsert5 = -1;
        BIGMessages[Row][Index].NumberToInsert6 = -1;
        BIGMessages[Row][Index].pShortMessage = NULL;
    }
}

void CMessages::AddToPreviousBriefArray(const char *Label, GxtChar *pText, Int32 NumToInsert, Int32 NumToInsert2,
                                        Int32 NumToInsert3, Int32 NumToInsert4, Int32 NumToInsert5, Int32 NumToInsert6,
                                        GxtChar *pShortText)
{
    UInt16 NumberOfPreviousBriefs = 0;
    Int16 copy_loop;

    while (NumberOfPreviousBriefs < 20 && PreviousBriefs[NumberOfPreviousBriefs].pMessage != NULL)
    {
        if (PreviousBriefs[NumberOfPreviousBriefs].NumberToInsert == NumToInsert &&
            PreviousBriefs[NumberOfPreviousBriefs].NumberToInsert2 == NumToInsert2 &&
            PreviousBriefs[NumberOfPreviousBriefs].NumberToInsert3 == NumToInsert3 &&
            PreviousBriefs[NumberOfPreviousBriefs].NumberToInsert4 == NumToInsert4 &&
            PreviousBriefs[NumberOfPreviousBriefs].NumberToInsert5 == NumToInsert5 &&
            PreviousBriefs[NumberOfPreviousBriefs].pMessage == pText &&
            PreviousBriefs[NumberOfPreviousBriefs].NumberToInsert6 == NumToInsert6 &&
            PreviousBriefs[NumberOfPreviousBriefs].pShortMessage == pShortText)
        {
            return;
        }

        NumberOfPreviousBriefs++;
    }

    if (NumberOfPreviousBriefs == 20)
        copy_loop = 18;
    else
        copy_loop = NumberOfPreviousBriefs - 1;

    for (; copy_loop >= 0; copy_loop--)
    {
        PreviousBriefs[copy_loop + 1] = PreviousBriefs[copy_loop];
    }

    if (Label)
        strncpy(PreviousBriefs[0].TextLabel, Label, 8);
    else
        PreviousBriefs[0].TextLabel[0] = 0;
    PreviousBriefs[0].TextLabel[7] = 0;
    PreviousBriefs[0].pMessage = pText;
    PreviousBriefs[0].NumberToInsert = NumToInsert;
    PreviousBriefs[0].NumberToInsert2 = NumToInsert2;
    PreviousBriefs[0].NumberToInsert3 = NumToInsert3;
    PreviousBriefs[0].NumberToInsert4 = NumToInsert4;
    PreviousBriefs[0].NumberToInsert5 = NumToInsert5;
    PreviousBriefs[0].NumberToInsert6 = NumToInsert6;
    PreviousBriefs[0].pShortMessage = pShortText;
}

void CMessages::ClearPreviousBriefArray()
{
    for (Int16 C = 0; C < 20; C++)
    {
        if (!SkipBriefsClear)
            PreviousBriefs[C].TextLabel[0] = 0;
        PreviousBriefs[C].pMessage = NULL;
        PreviousBriefs[C].pShortMessage = NULL;
    }
}

void CMessages::ReloadPreviousBriefArray()
{
    for (Int16 C = 0; C < 20; C++)
    {
        if (PreviousBriefs[C].TextLabel[0] != 0)
        {
            PreviousBriefs[C].pMessage = TheText.Get(PreviousBriefs[C].TextLabel);
            PreviousBriefs[C].pShortMessage = NULL;
        }
    }
}

void CMessages::InsertNumberInString(GxtChar *pOriginalString, Int32 NumberToInsert, Int32 NumberToInsert2,
                                     Int32 NumberToInsert3, Int32 NumberToInsert4, Int32 NumberToInsert5,
                                     Int32 NumberToInsert6, GxtChar *pNewString)
{
    char NumberAsAsciiString[10];
    GxtChar NumberAsGxtString[10];
    UInt32 NumberStringLength, OriginalStringLength;
    UInt32 NewCharLoop, CharLoop, NumberCharLoop;
    GxtChar *pCurrChar;
    UInt8 NumberOfNumbersInserted;

    if (pOriginalString == NULL)
    {
        pNewString[0] = 0;
        return;
    }

    sprintf(NumberAsAsciiString, "%d", NumberToInsert);
    NumberStringLength = strlen(NumberAsAsciiString);
    AsciiToGxtChar(NumberAsAsciiString, NumberAsGxtString);

    pCurrChar = pOriginalString;
    OriginalStringLength = 0;
    while (*pCurrChar != 0)
    {
        pCurrChar++;
        OriginalStringLength++;
    }

    NumberOfNumbersInserted = 0;
    NewCharLoop = 0;
    CharLoop = 0;
    while (CharLoop < OriginalStringLength)
    {
        if (pOriginalString[CharLoop] == '~' && pOriginalString[CharLoop + 1] == '1' &&
            pOriginalString[CharLoop + 2] == '~')
        {
            for (NumberCharLoop = 0; NumberCharLoop < NumberStringLength; NumberCharLoop++)
            {
                pNewString[NewCharLoop++] = NumberAsGxtString[NumberCharLoop];
            }

            CharLoop += 3;
            NumberOfNumbersInserted++;

            switch (NumberOfNumbersInserted)
            {
            case 1:
                sprintf(NumberAsAsciiString, "%d", NumberToInsert2);
                break;
            case 2:
                sprintf(NumberAsAsciiString, "%d", NumberToInsert3);
                break;
            case 3:
                sprintf(NumberAsAsciiString, "%d", NumberToInsert4);
                break;
            case 4:
                sprintf(NumberAsAsciiString, "%d", NumberToInsert5);
                break;
            case 5:
                sprintf(NumberAsAsciiString, "%d", NumberToInsert6);
                break;
            }

            NumberStringLength = strlen(NumberAsAsciiString);
            AsciiToGxtChar(NumberAsAsciiString, NumberAsGxtString);
        }
        else
        {
            pNewString[NewCharLoop] = pOriginalString[CharLoop];
            NewCharLoop++;
            CharLoop++;
        }
    }

    pNewString[NewCharLoop] = 0;
}

void CMessages::InsertStringInString(GxtChar *pBigString, GxtChar *pSmallString)
{
    GxtChar TotalString[400];
    UInt16 BigStringLength, SmallStringLength, TotalLength;
    UInt16 NewCharLoop, CharLoop, SmallStringCharLoop;
    GxtChar *pCurrChar;

    if (pBigString != NULL && pSmallString != NULL && pSmallString != (GxtChar *)-1)
    {
        pCurrChar = pBigString;
        BigStringLength = 0;
        while (*pCurrChar != 0)
        {
            pCurrChar++;
            BigStringLength++;
        }

        pCurrChar = pSmallString;
        SmallStringLength = 0;
        while (*pCurrChar != 0)
        {
            pCurrChar++;
            SmallStringLength++;
        }

        TotalLength = BigStringLength + SmallStringLength;

        NewCharLoop = 0;
        CharLoop = 0;
        while (NewCharLoop < TotalLength)
        {
            if (pBigString[CharLoop] == '~' && pBigString[CharLoop + 1] == 'a' && pBigString[CharLoop + 2] == '~')
            {
                CharLoop += 3;

                for (SmallStringCharLoop = 0; SmallStringCharLoop < SmallStringLength; SmallStringCharLoop++)
                {
                    TotalString[NewCharLoop++] = pSmallString[SmallStringCharLoop];
                }
            }
            else
            {
                TotalString[NewCharLoop] = pBigString[CharLoop];
                CharLoop++;
                NewCharLoop++;
            }
        }

        TotalString[NewCharLoop] = 0;

        for (CharLoop = 0; CharLoop < TotalLength; CharLoop++)
        {
            pBigString[CharLoop] = TotalString[CharLoop];
        }

        for (; CharLoop < 400; CharLoop++)
        {
            pBigString[CharLoop] = 0;
        }
    }
}

void CMessages::AddMessageWithNumber(const char *Label, GxtChar *pText, UInt32 Duration, UInt16 Colour,
                                     Int32 NumToInsert, Int32 NumToInsert2, Int32 NumToInsert3, Int32 NumToInsert4,
                                     Int32 NumToInsert5, Int32 NumToInsert6, bool bAddToPrevBriefs)
{
    Int16 Index;
    GxtChar TestString[800];

    InsertNumberInString(pText, NumToInsert, NumToInsert2, NumToInsert3, NumToInsert4, NumToInsert5, NumToInsert6,
                         TestString);

    Index = 0;
    while (Index < 8 && BriefMessages[Index].pMessage != NULL)
        Index++;

    if (Index < 8)
    {
        if (Label)
            strncpy(BriefMessages[Index].TextLabel, Label, 8);
        else
            BriefMessages[Index].TextLabel[0] = 0;
        BriefMessages[Index].TextLabel[7] = 0;
        BriefMessages[Index].pMessage = pText;
        BriefMessages[Index].Colour = Colour;
        BriefMessages[Index].Duration = Duration;
        BriefMessages[Index].WhenStarted = CTimer::GetTimeInMilliseconds();
        BriefMessages[Index].NumberToInsert = NumToInsert;
        BriefMessages[Index].NumberToInsert2 = NumToInsert2;
        BriefMessages[Index].NumberToInsert3 = NumToInsert3;
        BriefMessages[Index].NumberToInsert4 = NumToInsert4;
        BriefMessages[Index].NumberToInsert5 = NumToInsert5;
        BriefMessages[Index].NumberToInsert6 = NumToInsert6;
        BriefMessages[Index].pShortMessage = NULL;
        BriefMessages[Index].bAddToPreviousBriefs = bAddToPrevBriefs;

        if (Index == 0 && bAddToPrevBriefs)
        {
            AddToPreviousBriefArray(
                BriefMessages[0].TextLabel, BriefMessages[0].pMessage, BriefMessages[0].NumberToInsert,
                BriefMessages[0].NumberToInsert2, BriefMessages[0].NumberToInsert3, BriefMessages[0].NumberToInsert4,
                BriefMessages[0].NumberToInsert5, BriefMessages[0].NumberToInsert6, BriefMessages[0].pShortMessage);
        }
    }
}

void CMessages::AddMessageJumpQWithNumber(GxtChar *pText, UInt32 Duration, UInt16 Colour, Int32 NumToInsert,
                                          Int32 NumToInsert2, Int32 NumToInsert3, Int32 NumToInsert4,
                                          Int32 NumToInsert5, Int32 NumToInsert6, bool bAddToPrevBriefs)
{
    GxtChar TestString[800];

    InsertNumberInString(pText, NumToInsert, NumToInsert2, NumToInsert3, NumToInsert4, NumToInsert5, NumToInsert6,
                         TestString);

    BriefMessages[0].pMessage = pText;
    BriefMessages[0].Colour = Colour;
    BriefMessages[0].Duration = Duration;
    BriefMessages[0].WhenStarted = CTimer::GetTimeInMilliseconds();
    BriefMessages[0].NumberToInsert = NumToInsert;
    BriefMessages[0].NumberToInsert2 = NumToInsert2;
    BriefMessages[0].NumberToInsert3 = NumToInsert3;
    BriefMessages[0].NumberToInsert4 = NumToInsert4;
    BriefMessages[0].NumberToInsert5 = NumToInsert5;
    BriefMessages[0].NumberToInsert6 = NumToInsert6;
    BriefMessages[0].pShortMessage = NULL;
    BriefMessages[0].bAddToPreviousBriefs = bAddToPrevBriefs;

    if (bAddToPrevBriefs)
    {
        AddToPreviousBriefArray(BriefMessages[0].TextLabel, pText, NumToInsert, NumToInsert2, NumToInsert3,
                                NumToInsert4, NumToInsert5, NumToInsert6, NULL);
    }
}

void CMessages::AddBigMessageWithNumber(GxtChar *pText, UInt32 Duration, UInt16 Row, Int32 NumToInsert,
                                        Int32 NumToInsert2, Int32 NumToInsert3, Int32 NumToInsert4, Int32 NumToInsert5,
                                        Int32 NumToInsert6)
{
    GxtChar TestString[800];

    InsertNumberInString(pText, NumToInsert, NumToInsert2, NumToInsert3, NumToInsert4, NumToInsert5, NumToInsert6,
                         TestString);

    BIGMessages[Row][0].pMessage = pText;
    BIGMessages[Row][0].Colour = 0;
    BIGMessages[Row][0].Duration = Duration;
    BIGMessages[Row][0].WhenStarted = CTimer::GetTimeInMilliseconds();
    BIGMessages[Row][0].NumberToInsert = NumToInsert;
    BIGMessages[Row][0].NumberToInsert2 = NumToInsert2;
    BIGMessages[Row][0].NumberToInsert3 = NumToInsert3;
    BIGMessages[Row][0].NumberToInsert4 = NumToInsert4;
    BIGMessages[Row][0].NumberToInsert5 = NumToInsert5;
    BIGMessages[Row][0].NumberToInsert6 = NumToInsert6;
    BIGMessages[Row][0].pShortMessage = NULL;
}

void CMessages::AddBigMessageWithNumberQ(GxtChar *pText, UInt32 Duration, UInt16 Row, Int32 NumToInsert,
                                         Int32 NumToInsert2, Int32 NumToInsert3, Int32 NumToInsert4, Int32 NumToInsert5,
                                         Int32 NumToInsert6)
{
    Int16 Index;
    GxtChar TestString[800];

    InsertNumberInString(pText, NumToInsert, NumToInsert2, NumToInsert3, NumToInsert4, NumToInsert5, NumToInsert6,
                         TestString);

    Index = 0;
    while (Index < 4 && BIGMessages[Row][Index].pMessage != NULL)
        Index++;

    if (Index < 4)
    {
        BIGMessages[Row][Index].pMessage = pText;
        BIGMessages[Row][Index].Colour = 0;
        BIGMessages[Row][Index].Duration = Duration;
        BIGMessages[Row][Index].WhenStarted = CTimer::GetTimeInMilliseconds();
        BIGMessages[Row][Index].NumberToInsert = NumToInsert;
        BIGMessages[Row][Index].NumberToInsert2 = NumToInsert2;
        BIGMessages[Row][Index].NumberToInsert3 = NumToInsert3;
        BIGMessages[Row][Index].NumberToInsert4 = NumToInsert4;
        BIGMessages[Row][Index].NumberToInsert5 = NumToInsert5;
        BIGMessages[Row][Index].NumberToInsert6 = NumToInsert6;
        BIGMessages[Row][Index].pShortMessage = NULL;
    }
}

void CMessages::AddMessageWithString(GxtChar *pText, UInt32 Duration, UInt16 Colour, GxtChar *pShortText,
                                     bool bAddToPrevBriefs)
{
    Int16 Index;
    GxtChar TestString[800];

    GxtStringCopy(TestString, pText, 400);
    InsertStringInString(TestString, pShortText);

    Index = 0;
    while (Index < 8 && BriefMessages[Index].pMessage != NULL)
        Index++;

    if (Index < 8)
    {
        BriefMessages[Index].pMessage = pText;
        BriefMessages[Index].Colour = Colour;
        BriefMessages[Index].Duration = Duration;
        BriefMessages[Index].WhenStarted = CTimer::GetTimeInMilliseconds();
        BriefMessages[Index].NumberToInsert = -1;
        BriefMessages[Index].NumberToInsert2 = -1;
        BriefMessages[Index].NumberToInsert3 = -1;
        BriefMessages[Index].NumberToInsert4 = -1;
        BriefMessages[Index].NumberToInsert5 = -1;
        BriefMessages[Index].NumberToInsert6 = -1;
        BriefMessages[Index].pShortMessage = pShortText;
        BriefMessages[Index].bAddToPreviousBriefs = bAddToPrevBriefs;

        if (Index == 0 && bAddToPrevBriefs)
        {
            AddToPreviousBriefArray(
                BriefMessages[0].TextLabel, BriefMessages[0].pMessage, BriefMessages[0].NumberToInsert,
                BriefMessages[0].NumberToInsert2, BriefMessages[0].NumberToInsert3, BriefMessages[0].NumberToInsert4,
                BriefMessages[0].NumberToInsert5, BriefMessages[0].NumberToInsert6, BriefMessages[0].pShortMessage);
        }
    }
}

void CMessages::AddMessageJumpQWithString(GxtChar *pText, UInt32 Duration, UInt16 Colour, GxtChar *pShortText,
                                          bool bAddToPrevBriefs)
{
    GxtChar TestString[800];

    GxtStringCopy(TestString, pText, 400);
    InsertStringInString(TestString, pShortText);

    BriefMessages[0].pMessage = pText;
    BriefMessages[0].Colour = Colour;
    BriefMessages[0].Duration = Duration;
    BriefMessages[0].WhenStarted = CTimer::GetTimeInMilliseconds();
    BriefMessages[0].NumberToInsert = -1;
    BriefMessages[0].NumberToInsert2 = -1;
    BriefMessages[0].NumberToInsert3 = -1;
    BriefMessages[0].NumberToInsert4 = -1;
    BriefMessages[0].NumberToInsert5 = -1;
    BriefMessages[0].NumberToInsert6 = -1;
    BriefMessages[0].pShortMessage = pShortText;
    BriefMessages[0].bAddToPreviousBriefs = bAddToPrevBriefs;

    if (bAddToPrevBriefs)
    {
        AddToPreviousBriefArray(BriefMessages[0].TextLabel, pText, -1, -1, -1, -1, -1, -1, pShortText);
    }
}

void CMessages::ClearThisPrint(GxtChar *pText)
{
    Int16 Index, CopyIndex;
    Bool8 bAStringHasBeenCleared, bStringsMatch;
    GxtChar *HandyTextToClearPointer, *HandyBriefPointer;

    do
    {
        bAStringHasBeenCleared = false;
        Index = 0;
        bStringsMatch = false;

        while (!bStringsMatch && BriefMessages[Index].pMessage != NULL && Index < 8)
        {
            HandyTextToClearPointer = pText;
            HandyBriefPointer = BriefMessages[Index].pMessage;

            while (!bStringsMatch && *HandyBriefPointer == *HandyTextToClearPointer)
            {
                HandyBriefPointer++;
                HandyTextToClearPointer++;

                if (*HandyTextToClearPointer == 0 && *HandyBriefPointer == 0)
                {
                    bStringsMatch = true;
                    bAStringHasBeenCleared = true;
                }
            }

            if (!bStringsMatch)
                Index++;
        }

        if (bStringsMatch)
        {
            if (Index == 0)
            {
                BriefMessages[0].pMessage = NULL;

                CopyIndex = 0;
                while (CopyIndex < 7 && BriefMessages[CopyIndex + 1].pMessage != NULL)
                {
                    BriefMessages[CopyIndex] = BriefMessages[CopyIndex + 1];
                    CopyIndex++;
                }

                BriefMessages[CopyIndex].pMessage = NULL;

                BriefMessages[0].WhenStarted = CTimer::GetTimeInMilliseconds();

                if (BriefMessages[0].pMessage != NULL && BriefMessages[0].bAddToPreviousBriefs)
                {
                    AddToPreviousBriefArray(BriefMessages[0].TextLabel, BriefMessages[0].pMessage,
                                            BriefMessages[0].NumberToInsert, BriefMessages[0].NumberToInsert2,
                                            BriefMessages[0].NumberToInsert3, BriefMessages[0].NumberToInsert4,
                                            BriefMessages[0].NumberToInsert5, BriefMessages[0].NumberToInsert6,
                                            BriefMessages[0].pShortMessage);
                }
            }
            else
            {
                BriefMessages[Index].pMessage = NULL;

                while (Index < 7 && BriefMessages[Index + 1].pMessage != NULL)
                {
                    BriefMessages[Index] = BriefMessages[Index + 1];
                    Index++;
                }

                BriefMessages[Index].pMessage = NULL;
            }
        }
    } while (bAStringHasBeenCleared);
}

void CMessages::ClearThisBigPrint(GxtChar *pText)
{
    Int16 Index, CopyIndex, RowIndex;
    Bool8 bAStringHasBeenCleared, bStringsMatch;
    GxtChar *HandyTextToClearPointer, *HandyBIGPointer;

    bAStringHasBeenCleared = false;

    do
    {
        RowIndex = 0;
        Index = 0;
        bStringsMatch = false;

        while (RowIndex < 8 && Index < 4 && !bStringsMatch)
        {
            if (BIGMessages[RowIndex][Index].pMessage != NULL)
            {
                HandyTextToClearPointer = pText;
                HandyBIGPointer = BIGMessages[RowIndex][Index].pMessage;

                while (!bStringsMatch && *HandyBIGPointer == *HandyTextToClearPointer)
                {
                    HandyBIGPointer++;
                    HandyTextToClearPointer++;

                    if (*HandyTextToClearPointer == 0 && *HandyBIGPointer == 0)
                    {
                        bStringsMatch = true;
                        bAStringHasBeenCleared = true;
                    }
                }
            }

            if (!bStringsMatch)
            {
                Index++;
                if (Index == 4)
                {
                    RowIndex++;
                    Index = 0;
                }
            }
        }

        if (bStringsMatch)
        {
            if (Index == 0)
            {
                BIGMessages[RowIndex][0].pMessage = NULL;

                CopyIndex = 0;
                while (CopyIndex < 3 && BIGMessages[RowIndex][CopyIndex + 1].pMessage != NULL)
                {
                    BIGMessages[RowIndex][CopyIndex] = BIGMessages[RowIndex][CopyIndex + 1];
                    CopyIndex++;
                }

                BIGMessages[RowIndex][CopyIndex].pMessage = NULL;

                BIGMessages[RowIndex][0].WhenStarted = CTimer::GetTimeInMilliseconds();
            }
            else
            {
                BIGMessages[RowIndex][Index].pMessage = NULL;

                while (Index < 3 && BIGMessages[RowIndex][Index + 1].pMessage != NULL)
                {
                    BIGMessages[RowIndex][Index] = BIGMessages[RowIndex][Index + 1];
                    Index++;
                }

                BIGMessages[RowIndex][Index].pMessage = NULL;
            }
        }
    } while (bAStringHasBeenCleared);
}

void CMessages::ClearThisBigPrintNow(UInt32 Row)
{
    if (BIGMessages[Row][0].pMessage != NULL)
    {
        ClearThisBigPrint(BIGMessages[Row][0].pMessage);
    }

    CHud::m_BigMessage[Row][0] = 0;
    BigMessageInUse[Row] = 0.0f;
}

void CMessages::ClearAllMessagesDisplayedByGame(bool8 bIgnoreMissionTitle)
{
    ClearMessages(bIgnoreMissionTitle);
    ClearPreviousBriefArray();
    CHud::GetRidOfAllHudMessages(bIgnoreMissionTitle);
}
