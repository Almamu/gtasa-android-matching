#include <stdio.h>
#include "BugstarPC.h"

void CBugstarPC::Init()
{
    m_port = 3490;
    ReadConfigData();
}

void CBugstarPC::ReadConfigData()
{
    char *buff = new char[100];
    const char *dir = "bugstar.cnf";

    FILE *file = fopen(dir, "r");
    if (file)
    {
        char c;

        for (int i = 0; i < 4; i++)
        {
            int count = 0;

            do
            {
                c = fgetc(file);
                buff[count++] = c;
            } while (c != '\n');

            buff[count] = '\0';
            ParseParameterLine(buff);
        }

        fclose(file);
        delete[] buff;
    }
}
