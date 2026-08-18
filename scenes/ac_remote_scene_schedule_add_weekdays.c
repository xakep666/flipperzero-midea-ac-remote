#include "../ac_remote_app_i.h"

#define AC_REMOTE_SCHEDULE_WEEKDAYS_CONFIRM_INDEX 7

static const char* const ac_remote_weekday_labels[7] =
    {"Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday", "Sunday"};

static void ac_remote_scene_schedule_add_weekdays_change_callback(VariableItem* item) {
    uint8_t index = variable_item_get_current_value_index(item);
    variable_item_set_current_value_text(item, index == 0 ? "No" : "Yes");
}

static void
    ac_remote_scene_schedule_add_weekdays_enter_callback(void* context, uint32_t index) {
    AC_RemoteApp* app = context;
    if(index != AC_REMOTE_SCHEDULE_WEEKDAYS_CONFIRM_INDEX) {
        return;
    }

    uint8_t mask = 0;
    for(uint8_t i = 0; i < 7; i++) {
        VariableItem* item = variable_item_list_get(app->schedule_weekday_list, i);
        if(variable_item_get_current_value_index(item) != 0) {
            mask |= (uint8_t)(1 << i);
        }
    }

    // mask == 0 here just means "just once" (ac_remote_schedule_add_absolute's normal
    // one-shot behavior) - nothing special to do if the user left every day unchecked.
    ac_remote_schedule_add_absolute(
        app,
        app->pending_schedule_datetime.hour,
        app->pending_schedule_datetime.minute,
        app->pending_schedule_action,
        mask);

    scene_manager_search_and_switch_to_previous_scene(
        app->scene_manager, AC_RemoteSceneScheduleList);
}

void ac_remote_scene_schedule_add_weekdays_on_enter(void* context) {
    AC_RemoteApp* app = context;
    VariableItemList* list = app->schedule_weekday_list;

    variable_item_list_set_header(list, "Repeat on...");
    for(uint8_t i = 0; i < 7; i++) {
        VariableItem* item = variable_item_list_add(
            list,
            ac_remote_weekday_labels[i],
            2,
            ac_remote_scene_schedule_add_weekdays_change_callback,
            app);
        variable_item_set_current_value_index(item, 0);
        variable_item_set_current_value_text(item, "No");
    }
    variable_item_list_add(list, "Confirm", 1, NULL, app);

    variable_item_list_set_enter_callback(
        list, ac_remote_scene_schedule_add_weekdays_enter_callback, app);

    view_dispatcher_switch_to_view(app->view_dispatcher, AC_RemoteAppViewScheduleAddWeekdays);
}

bool ac_remote_scene_schedule_add_weekdays_on_event(void* context, SceneManagerEvent event) {
    UNUSED(context);
    UNUSED(event);
    return false;
}

void ac_remote_scene_schedule_add_weekdays_on_exit(void* context) {
    AC_RemoteApp* app = context;
    variable_item_list_reset(app->schedule_weekday_list);
}
