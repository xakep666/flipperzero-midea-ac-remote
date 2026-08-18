#include "../ac_remote_app_i.h"

#include <furi_hal.h>

#define AC_REMOTE_SCHEDULE_LIST_ADD_INDEX AC_REMOTE_SCHEDULE_MAX_ENTRIES

static uint16_t ac_remote_scene_schedule_list_shown_mask = 0;
static uint32_t ac_remote_scene_schedule_list_last_refresh = 0;

static void ac_remote_scene_schedule_list_submenu_callback(void* context, uint32_t index) {
    AC_RemoteApp* app = context;
    view_dispatcher_send_custom_event(app->view_dispatcher, index);
}

static void ac_remote_scene_schedule_list_refresh(AC_RemoteApp* app, bool force) {
    uint16_t mask = 0;
    for(size_t i = 0; i < AC_REMOTE_SCHEDULE_MAX_ENTRIES; i++) {
        if(app->schedule_entries[i].active) {
            mask |= (uint16_t)(1u << i);
        }
    }

    char label[32];
    if(force || mask != ac_remote_scene_schedule_list_shown_mask) {
        submenu_reset(app->schedule_list_submenu);
        submenu_set_header(app->schedule_list_submenu, "AC Timers");
        for(size_t i = 0; i < AC_REMOTE_SCHEDULE_MAX_ENTRIES; i++) {
            if(!(mask & (1u << i))) {
                continue;
            }
            ac_remote_schedule_format_entry(&app->schedule_entries[i], label, sizeof(label));
            submenu_add_item(
                app->schedule_list_submenu,
                label,
                i,
                ac_remote_scene_schedule_list_submenu_callback,
                app);
        }
        submenu_add_item(
            app->schedule_list_submenu,
            "+ Add timer",
            AC_REMOTE_SCHEDULE_LIST_ADD_INDEX,
            ac_remote_scene_schedule_list_submenu_callback,
            app);
        ac_remote_scene_schedule_list_shown_mask = mask;
    } else {
        for(size_t i = 0; i < AC_REMOTE_SCHEDULE_MAX_ENTRIES; i++) {
            if(!(mask & (1u << i))) {
                continue;
            }
            ac_remote_schedule_format_entry(&app->schedule_entries[i], label, sizeof(label));
            submenu_change_item_label(app->schedule_list_submenu, i, label);
        }
    }
}

void ac_remote_scene_schedule_list_on_enter(void* context) {
    AC_RemoteApp* app = context;
    ac_remote_scene_schedule_list_last_refresh = furi_hal_rtc_get_timestamp();
    ac_remote_scene_schedule_list_refresh(app, true);
    view_dispatcher_switch_to_view(app->view_dispatcher, AC_RemoteAppViewScheduleList);
}

bool ac_remote_scene_schedule_list_on_event(void* context, SceneManagerEvent event) {
    AC_RemoteApp* app = context;
    bool consumed = false;

    if(event.type == SceneManagerEventTypeCustom) {
        if(event.event == AC_REMOTE_SCHEDULE_LIST_ADD_INDEX) {
            scene_manager_next_scene(app->scene_manager, AC_RemoteSceneScheduleAddType);
        } else if(event.event < AC_REMOTE_SCHEDULE_MAX_ENTRIES) {
            ac_remote_schedule_remove(app, event.event);
            ac_remote_scene_schedule_list_refresh(app, true);
        }
        consumed = true;
    } else if(event.type == SceneManagerEventTypeTick) {
        uint32_t now = furi_hal_rtc_get_timestamp();
        if(now != ac_remote_scene_schedule_list_last_refresh) {
            ac_remote_scene_schedule_list_last_refresh = now;
            ac_remote_scene_schedule_list_refresh(app, false);
        }
        consumed = true;
    }

    return consumed;
}

void ac_remote_scene_schedule_list_on_exit(void* context) {
    AC_RemoteApp* app = context;
    submenu_reset(app->schedule_list_submenu);
}
