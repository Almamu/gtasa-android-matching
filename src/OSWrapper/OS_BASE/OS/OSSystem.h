// Partial: declarations are added as decompiled units need them.
#pragma once

// defined in OS_AND/ANDMain.cpp; this header declaring it is unconfirmed
void OS_SystemSetEmulatorTitle(const char *title);

typedef enum
{
    OSDF_Tablet,
    OSDF_Phone,
    OSDF_MAX,
} OSDeviceForm;

// defined in OS_AND/ANDSystem.cpp; this header declaring it is unconfirmed
OSDeviceForm OS_SystemForm();
