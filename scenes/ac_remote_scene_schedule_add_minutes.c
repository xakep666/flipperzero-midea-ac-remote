#include "../ac_remote_app_i.h"

#define AC_REMOTE_SCHEDULE_MINUTES_MIN     1
#define AC_REMOTE_SCHEDULE_MINUTES_MAX     720
#define AC_REMOTE_SCHEDULE_MINUTES_DEFAULT 30

static void ac_remote_scene_schedule_add_minutes_callback(void* context, int32_t number) {
    AC_RemoteApp* app = context;
    ac_remote_schedule_add_relative(app, (uint32_t)number, app->pending_schedule_action);
    scene_manager_search_and_switch_to_previous_scene(
        app->scene_manager, AC_RemoteSceneScheduleList);
}

void ac_remote_scene_schedule_add_minutes_on_enter(void* context) {
    AC_RemoteApp* app = context;
    NumberInput* number_input = app->schedule_number_input;

    number_input_set_header_text(number_input, "Minutes from now");
    number_input_set_result_callback(
        number_input,
        ac_remote_scene_schedule_add_minutes_callback,
        app,
        AC_REMOTE_SCHEDULE_MINUTES_DEFAULT,
        AC_REMOTE_SCHEDULE_MINUTES_MIN,
        AC_REMOTE_SCHEDULE_MINUTES_MAX);

    view_dispatcher_switch_to_view(app->view_dispatcher, AC_RemoteAppViewScheduleAddMinutes);
}

bool ac_remote_scene_schedule_add_minutes_on_event(void* context, SceneManagerEvent event) {
    UNUSED(context);
    UNUSED(event);
    return false;
}

void ac_remote_scene_schedule_add_minutes_on_exit(void* context) {
    UNUSED(context);
}
