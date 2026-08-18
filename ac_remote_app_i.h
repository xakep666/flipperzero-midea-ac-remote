#pragma once

#include <gui/gui.h>
#include <gui/view.h>
#include <gui/view_stack.h>
#include <gui/view_dispatcher.h>
#include <gui/scene_manager.h>
#include <gui/modules/submenu.h>
#include <gui/modules/date_time_input.h>
#include <gui/modules/number_input.h>
#include <gui/modules/variable_item_list.h>
#include <storage/storage.h>
#include <flipper_format/flipper_format.h>
#include <notification/notification_messages.h>
#include <datetime.h>
#include <hvac_midea.h>

#include "ac_remote_app.h"
#include "scenes/ac_remote_scene.h"
#include "ac_remote_custom_event.h"
#include "views/ac_remote_panel.h"
#include "helpers/ac_remote_schedule.h"
#include "midea_ac_remote_icons.h"

#define AC_REMOTE_APP_SETTINGS APP_DATA_PATH("settings.txt")

typedef struct {
    uint32_t power;
    uint32_t mode;
    uint32_t temperature;
    uint32_t fan;
    uint32_t silent_mode; // not stored in file, only in-memory
} ACRemoteAppSettings;

struct AC_RemoteApp {
    Gui* gui;
    ViewDispatcher* view_dispatcher;
    SceneManager* scene_manager;
    ViewStack* view_stack;
    ACRemotePanel* ac_remote_panel;
    Submenu* schedule_list_submenu;
    Submenu* schedule_add_type_submenu;
    DateTimeInput* schedule_date_time_input;
    NumberInput* schedule_number_input;
    VariableItemList* schedule_weekday_list;
    ACRemoteAppSettings app_state;

    AcRemoteScheduleEntry schedule_entries[AC_REMOTE_SCHEDULE_MAX_ENTRIES];
    uint32_t schedule_last_check_timestamp;
    // scratch state while the user is building a new schedule entry across scenes
    AcRemoteScheduleAction pending_schedule_action;
    DateTime pending_schedule_datetime;
};

typedef enum {
    AC_RemoteAppViewStack,
    AC_RemoteAppViewScheduleList,
    AC_RemoteAppViewScheduleAddType,
    AC_RemoteAppViewScheduleAddTime,
    AC_RemoteAppViewScheduleAddMinutes,
    AC_RemoteAppViewScheduleAddWeekdays,
} AC_RemoteAppView;
