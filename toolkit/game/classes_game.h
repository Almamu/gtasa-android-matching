// What the generated accessors (classes.game.gen.cpp, from toolkit/api/classes.csv) need: src/'s headers for the
// classes they reach, and the few helpers that do what a script command does in several steps.
#pragma once

#include "Code/Control/carctrl.h"
#include "Code/Core/World.h"
#include "Code/Core/player.h"
#include "Code/ModelInfo/BaseModelInfo.h"
#include "Code/ModelInfo/ModelInfo.h"
#include "Code/Peds/Ped.h"
#include "Code/Renderer/Streaming.h"
#include "Code/Vehicles/Vehicle.h"

namespace gta_toolkit
{
namespace classes
{

// A model COMMAND_CREATE_CAR can create now: a vehicle model that is loaded. The scripts load it first when it isn't
// (CStreaming::RequestModel, LoadAllRequestedModels); a mod can't block the frame for that, so it's refused instead.
inline bool IsLoadedVehicleModel(int32_t model)
{
    if (model < 0 || model >= NUM_MODEL_INFOS)
        return false;
    CBaseModelInfo *info = CModelInfo::GetModelInfo(model);
    return info && info->GetModelType() == MI_TYPE_VEHICLE && CStreaming::HasModelLoaded(model);
}

// COMMAND_DELETE_CAR (src/Code/Control/script.cpp) without its mission clean-up list, which mods aren't on.
inline void DeleteCarForScript(CVehicle *vehicle)
{
    CWorld::Remove(vehicle);
    CWorld::RemoveReferencesToDeletedObject(vehicle);
    delete vehicle;
}

}  // namespace classes
}  // namespace gta_toolkit
