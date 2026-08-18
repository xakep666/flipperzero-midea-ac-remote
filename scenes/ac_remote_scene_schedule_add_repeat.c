#include "../ac_remote_app_i.h"

typedef enum {
    ScheduleAddRepeatOnce,
    ScheduleAddRepeatDaily,
    ScheduleAddRepeatChooseDays,
} ScheduleAddRepeatIndex;

static void ac_remote_scene_schedule_add_repeat_submenu_callback(void* context, uint32_t index) {
    AC_RemoteApp* app = context;
    view_dispatcher_send_custom_event(app->view_dispatcher, index);
}

void ac_remote_scene_schedule_add_repeat_on_enter(void* context) {
    AC_RemoteApp* app = context;
    Submenu* submenu = app->schedule_add_type_submenu;

    submenu_set_header(submenu, "Repeat?");
    submenu_add_item(
        submenu,
        "Just once",
        ScheduleAddRepeatOnce,
        ac_remote_scene_schedule_add_repeat_submenu_callback,
        app);
    submenu_add_item(
        submenu,
        "Every day",
        ScheduleAddRepeatDaily,
        ac_remote_scene_schedule_add_repeat_submenu_callback,
        app);
    submenu_add_item(
        submenu,
        "Choose days...",
        ScheduleAddRepeatChooseDays,
        ac_remote_scene_schedule_add_repeat_submenu_callback,
        app);

    view_dispatcher_switch_to_view(app->view_dispatcher, AC_RemoteAppViewScheduleAddType);
}

bool ac_remote_scene_schedule_add_repeat_on_event(void* context, SceneManagerEvent event) {
    AC_RemoteApp* app = context;
    if(event.type != SceneManagerEventTypeCustom) {
        return false;
    }

    if(event.event == ScheduleAddRepeatChooseDays) {
        scene_manager_next_scene(app->scene_manager, AC_RemoteSceneScheduleAddWeekdays);
        return true;
    }

    uint8_t repeat_days_mask = event.event == ScheduleAddRepeatDaily ? AC_REMOTE_SCHEDULE_DAY_ALL : 0;
    ac_remote_schedule_add_absolute(
        app,
        app->pending_schedule_datetime.hour,
        app->pending_schedule_datetime.minute,
        app->pending_schedule_action,
        repeat_days_mask);

    scene_manager_search_and_switch_to_previous_scene(
        app->scene_manager, AC_RemoteSceneScheduleList);

    return true;
}

void ac_remote_scene_schedule_add_repeat_on_exit(void* context) {
    AC_RemoteApp* app = context;
    submenu_reset(app->schedule_add_type_submenu);
}
