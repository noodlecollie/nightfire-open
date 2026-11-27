#pragma once

#include "EnginePublicAPI/typedefs.h"

qboolean BotProfiles_ParseList(const char* listPath);
void BotProfiles_Clear(void);
size_t BotProfiles_Count(void);
const char* BotProfiles_GetProfileName(size_t profileIndex);
const char* BotProfiles_GetSkin(size_t profileIndex);
const char* BotProfiles_GetPlayerName(size_t profileIndex);
