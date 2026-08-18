#include "../ac_remote_app_i.h"

#include <furi_hal.h>

static void ac_remote_scene_schedule_add_time_done_callback(void* context) {
    AC_RemoteApp* app = context;
    ac_remote_schedule_add_absolute(
        app,
        app->pending_schedule_datetime.hour,
        app->pending_schedule_datetime.minute,
        app->pending_schedule_action);
    scene_manager_search_and_switch_to_previous_scene(
        app->scene_manager, AC_RemoteSceneScheduleList);
}

void ac_remote_scene_schedule_add_time_on_enter(void* context) {
    AC_RemoteApp* app = context;
    furi_hal_rtc_get_datetime(&app->pending_schedule_datetime);

    DateTimeInput* date_time_input = app->schedule_date_time_input;
    date_time_input_set_editable_fields(date_time_input, false, false, false, true, true, false);
    date_time_input_set_result_callback(
        date_time_input,
        NULL,
        ac_remote_scene_schedule_add_time_done_callback,
        app,
        &app->pending_schedule_datetime);

    view_dispatcher_switch_to_view(app->view_dispatcher, AC_RemoteAppViewScheduleAddTime);
}

bool ac_remote_scene_schedule_add_time_on_event(void* context, SceneManagerEvent event) {
    UNUSED(context);
    UNUSED(event);
    return false;
}

void ac_remote_scene_schedule_add_time_on_exit(void* context) {
    UNUSED(context);
}
