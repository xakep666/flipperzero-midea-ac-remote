#include "../ac_remote_app_i.h"

static void ac_remote_scene_schedule_add_native_submenu_callback(void* context, uint32_t index) {
    AC_RemoteApp* app = context;
    view_dispatcher_send_custom_event(app->view_dispatcher, index);
}

void ac_remote_scene_schedule_add_native_on_enter(void* context) {
    AC_RemoteApp* app = context;
    Submenu* submenu = app->schedule_add_type_submenu;

    submenu_set_header(
        submenu,
        app->pending_schedule_action == AcRemoteScheduleActionOn ? "Native ON in..." :
                                                                     "Native OFF in...");

    char label[8];
    for(uint8_t steps = HVAC_MIDEA_TIMER_STEPS_MIN; steps <= HVAC_MIDEA_TIMER_STEPS_MAX; steps++) {
        snprintf(label, sizeof(label), "%u.%uh", steps / 2, (steps % 2) * 5);
        submenu_add_item(
            submenu, label, steps, ac_remote_scene_schedule_add_native_submenu_callback, app);
    }

    view_dispatcher_switch_to_view(app->view_dispatcher, AC_RemoteAppViewScheduleAddType);
}

bool ac_remote_scene_schedule_add_native_on_event(void* context, SceneManagerEvent event) {
    AC_RemoteApp* app = context;
    if(event.type != SceneManagerEventTypeCustom) {
        return false;
    }

    uint8_t steps = (uint8_t)event.event;
    if((steps >= HVAC_MIDEA_TIMER_STEPS_MIN) && (steps <= HVAC_MIDEA_TIMER_STEPS_MAX)) {
        HvacMideaPacket packet = hvac_midea_create_packet(HvacMideaPacketSettings);
        if(app->pending_schedule_action == AcRemoteScheduleActionOn) {
            hvac_midea_set_timer_on(packet, steps);
        } else {
            hvac_midea_set_timer_off(packet, steps);
        }
        hvac_midea_send(packet);
        hvac_midea_free_packet(packet);

        scene_manager_search_and_switch_to_previous_scene(
            app->scene_manager, AC_RemoteSceneScheduleList);
    }

    return true;
}

void ac_remote_scene_schedule_add_native_on_exit(void* context) {
    AC_RemoteApp* app = context;
    submenu_reset(app->schedule_add_type_submenu);
}
