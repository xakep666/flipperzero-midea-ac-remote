#include "../ac_remote_app_i.h"

typedef enum {
    ScheduleAddTypeOnAtTime,
    ScheduleAddTypeOffAtTime,
    ScheduleAddTypeOnInMinutes,
    ScheduleAddTypeOffInMinutes,
    ScheduleAddTypeNativeOn,
    ScheduleAddTypeNativeOff,
    ScheduleAddTypeNativeCancel,
} ScheduleAddTypeIndex;

static void ac_remote_scene_schedule_add_type_submenu_callback(void* context, uint32_t index) {
    AC_RemoteApp* app = context;
    view_dispatcher_send_custom_event(app->view_dispatcher, index);
}

void ac_remote_scene_schedule_add_type_on_enter(void* context) {
    AC_RemoteApp* app = context;
    Submenu* submenu = app->schedule_add_type_submenu;

    submenu_set_header(submenu, "New timer");
    submenu_add_item(
        submenu,
        "Turn ON at time",
        ScheduleAddTypeOnAtTime,
        ac_remote_scene_schedule_add_type_submenu_callback,
        app);
    submenu_add_item(
        submenu,
        "Turn OFF at time",
        ScheduleAddTypeOffAtTime,
        ac_remote_scene_schedule_add_type_submenu_callback,
        app);
    submenu_add_item(
        submenu,
        "Turn ON in N min",
        ScheduleAddTypeOnInMinutes,
        ac_remote_scene_schedule_add_type_submenu_callback,
        app);
    submenu_add_item(
        submenu,
        "Turn OFF in N min",
        ScheduleAddTypeOffInMinutes,
        ac_remote_scene_schedule_add_type_submenu_callback,
        app);
    submenu_add_item(
        submenu,
        "Native ON (AC timer)",
        ScheduleAddTypeNativeOn,
        ac_remote_scene_schedule_add_type_submenu_callback,
        app);
    submenu_add_item(
        submenu,
        "Native OFF (AC timer)",
        ScheduleAddTypeNativeOff,
        ac_remote_scene_schedule_add_type_submenu_callback,
        app);
    submenu_add_item(
        submenu,
        "Cancel native AC timer",
        ScheduleAddTypeNativeCancel,
        ac_remote_scene_schedule_add_type_submenu_callback,
        app);

    view_dispatcher_switch_to_view(app->view_dispatcher, AC_RemoteAppViewScheduleAddType);
}

bool ac_remote_scene_schedule_add_type_on_event(void* context, SceneManagerEvent event) {
    AC_RemoteApp* app = context;
    if(event.type != SceneManagerEventTypeCustom) {
        return false;
    }

    switch(event.event) {
    case ScheduleAddTypeOnAtTime:
        app->pending_schedule_action = AcRemoteScheduleActionOn;
        scene_manager_next_scene(app->scene_manager, AC_RemoteSceneScheduleAddTime);
        break;
    case ScheduleAddTypeOffAtTime:
        app->pending_schedule_action = AcRemoteScheduleActionOff;
        scene_manager_next_scene(app->scene_manager, AC_RemoteSceneScheduleAddTime);
        break;
    case ScheduleAddTypeOnInMinutes:
        app->pending_schedule_action = AcRemoteScheduleActionOn;
        scene_manager_next_scene(app->scene_manager, AC_RemoteSceneScheduleAddMinutes);
        break;
    case ScheduleAddTypeOffInMinutes:
        app->pending_schedule_action = AcRemoteScheduleActionOff;
        scene_manager_next_scene(app->scene_manager, AC_RemoteSceneScheduleAddMinutes);
        break;
    case ScheduleAddTypeNativeOn:
        app->pending_schedule_action = AcRemoteScheduleActionOn;
        scene_manager_next_scene(app->scene_manager, AC_RemoteSceneScheduleAddNative);
        break;
    case ScheduleAddTypeNativeOff:
        app->pending_schedule_action = AcRemoteScheduleActionOff;
        scene_manager_next_scene(app->scene_manager, AC_RemoteSceneScheduleAddNative);
        break;
    case ScheduleAddTypeNativeCancel: {
        HvacMideaPacket packet = hvac_midea_create_packet(HvacMideaPacketSettings);
        hvac_midea_set_timer_cancel(packet);
        hvac_midea_send(packet);
        hvac_midea_free_packet(packet);
        scene_manager_previous_scene(app->scene_manager);
        break;
    }
    default:
        break;
    }

    return true;
}

void ac_remote_scene_schedule_add_type_on_exit(void* context) {
    AC_RemoteApp* app = context;
    submenu_reset(app->schedule_add_type_submenu);
}
