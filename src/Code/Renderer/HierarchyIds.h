// Partial: declarations are added as decompiled units need them.
#pragma once

// car frame ids (anonymous in the DWARF, HierarchyIds.h line 22)
enum
{
    CAR_NULL,
    CAR_CHASSIS,
    CAR_WHEEL_RF,
    CAR_WHEEL_RM,
    CAR_WHEEL_RR,
    CAR_WHEEL_LF,
    CAR_WHEEL_LM,
    CAR_WHEEL_LR,
    CAR_DOOR_RF,
    CAR_DOOR_RR,
    CAR_DOOR_LF,
    CAR_DOOR_LR,
    CAR_BUMPFRONT,
    CAR_BUMPREAR,
    CAR_WING_RF,
    CAR_WING_LF,
    CAR_BONNET,
    CAR_BOOT,
    CAR_WINDSCREEN,
    CAR_EXHAUST,
    CAR_MISC_A,
    CAR_MISC_B,
    CAR_MISC_C,
    CAR_MISC_D,
    CAR_MISC_E,
    MAX_CAR_NODES,

    // the quad bike's frames, a later group of the same enum (the DWARF has plane, heli and truck groups in
    // between; each group restarts at its own value, 11 here: how the original spelled it is unconfirmed)
    QUAD_NULL = 11,
    QUAD_BODY_F,
    QUAD_BODY_R,
    QUAD_SUSPENSION_RF,
    QUAD_SUSPENSION_LF,
    QUAD_REAR_AXLE,
    QUAD_HANDLEBARS,
    QUAD_MISC_A,
    QUAD_MISC_B,
    QUAD_MISC_C,
    MAX_QUAD_NODES,
};
