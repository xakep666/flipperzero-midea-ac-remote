#pragma once

#include "../ac_remote_app_i.h"

bool ac_remote_load_settings(ACRemoteAppSettings* app_state);
bool ac_remote_store_settings(ACRemoteAppSettings* app_state);
void ac_remote_send_settings(const ACRemoteAppSettings* settings);
