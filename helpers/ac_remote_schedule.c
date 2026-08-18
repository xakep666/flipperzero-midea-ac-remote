#include "ac_remote_schedule.h"

#include <furi_hal.h>
#include <datetime.h>
#include <storage/storage.h>
#include <flipper_format/flipper_format.h>
#include <stdio.h>

#include "../ac_remote_app_i.h"
#include "ac_remote_settings.h"

#define AC_REMOTE_SCHEDULE_FILE APP_DATA_PATH("schedule.txt")

static int ac_remote_schedule_find_free_slot(AC_RemoteApp* app) {
    for(size_t i = 0; i < AC_REMOTE_SCHEDULE_MAX_ENTRIES; i++) {
        if(!app->schedule_entries[i].active) {
            return (int)i;
        }
    }
    return -1;
}

static bool ac_remote_schedule_day_enabled(uint32_t timestamp, uint8_t days_mask) {
    DateTime dt;
    datetime_timestamp_to_datetime(timestamp, &dt);
    uint8_t bit = (uint8_t)(1u << (dt.weekday - 1));
    return (days_mask & bit) != 0;
}

// Finds the next timestamp (at most 6 days later) whose weekday is enabled in days_mask,
// checking timestamp's own day first. Used when creating a new entry, since its due date
// was only computed for "later today or tomorrow" without knowing which days are allowed.
static uint32_t ac_remote_schedule_align_to_mask(uint32_t timestamp, uint8_t days_mask) {
    for(int i = 0; i < 7; i++) {
        if(ac_remote_schedule_day_enabled(timestamp, days_mask)) {
            return timestamp;
        }
        timestamp += 24 * 60 * 60;
    }
    return timestamp;
}

// Same, but always advances by at least one day first - used when rescheduling an entry
// that just fired, since firing again on the same day would be wrong.
static uint32_t ac_remote_schedule_advance_to_mask(uint32_t timestamp, uint8_t days_mask) {
    for(int i = 0; i < 7; i++) {
        timestamp += 24 * 60 * 60;
        if(ac_remote_schedule_day_enabled(timestamp, days_mask)) {
            return timestamp;
        }
    }
    return timestamp;
}

bool ac_remote_schedule_load(AC_RemoteApp* app) {
    for(size_t i = 0; i < AC_REMOTE_SCHEDULE_MAX_ENTRIES; i++) {
        app->schedule_entries[i].active = false;
    }

    Storage* storage = furi_record_open(RECORD_STORAGE);
    FlipperFormat* ff = flipper_format_buffered_file_alloc(storage);
    FuriString* header = furi_string_alloc();

    uint32_t version = 0;
    bool success = false;
    do {
        if(!flipper_format_buffered_file_open_existing(ff, AC_REMOTE_SCHEDULE_FILE)) break;
        if(!flipper_format_read_header(ff, header, &version)) break;
        if(!furi_string_equal(header, "AC Remote Schedule") || (version != 1)) break;

        uint32_t count = 0;
        if(!flipper_format_read_uint32(ff, "Count", &count, 1)) break;
        if(count > AC_REMOTE_SCHEDULE_MAX_ENTRIES) {
            count = AC_REMOTE_SCHEDULE_MAX_ENTRIES;
        }

        if(count == 0) {
            success = true;
            break;
        }

        uint32_t actions[AC_REMOTE_SCHEDULE_MAX_ENTRIES];
        uint32_t absolutes[AC_REMOTE_SCHEDULE_MAX_ENTRIES];
        uint32_t repeats[AC_REMOTE_SCHEDULE_MAX_ENTRIES];
        uint32_t hours[AC_REMOTE_SCHEDULE_MAX_ENTRIES];
        uint32_t minutes[AC_REMOTE_SCHEDULE_MAX_ENTRIES];
        uint32_t dues[AC_REMOTE_SCHEDULE_MAX_ENTRIES];

        if(!flipper_format_read_uint32(ff, "Action", actions, count)) break;
        if(!flipper_format_read_uint32(ff, "Absolute", absolutes, count)) break;
        // Added later than the rest of the schema, written right after "Absolute" -
        // tolerate its absence in older files saved before repeat support existed,
        // defaulting every entry to one-shot. Must be read in this exact position
        // (matching write order) since flipper_format reads scan forward only.
        if(!flipper_format_read_uint32(ff, "RepeatMask", repeats, count)) {
            for(size_t i = 0; i < count; i++) repeats[i] = 0;
        }
        if(!flipper_format_read_uint32(ff, "Hour", hours, count)) break;
        if(!flipper_format_read_uint32(ff, "Minute", minutes, count)) break;
        if(!flipper_format_read_uint32(ff, "Due", dues, count)) break;

        uint32_t now = furi_hal_rtc_get_timestamp();
        size_t slot = 0;
        for(size_t i = 0; i < count && slot < AC_REMOTE_SCHEDULE_MAX_ENTRIES; i++) {
            uint8_t mask = (uint8_t)repeats[i];
            if((dues[i] <= now) && (mask == 0)) {
                // Entry's time already passed while the app wasn't running - drop it
                // rather than firing it retroactively. Repeating entries get rolled
                // forward instead, since they're meant to keep firing on schedule.
                continue;
            }

            uint32_t due = dues[i];
            if((mask != 0) && (due <= now)) {
                due = ac_remote_schedule_advance_to_mask(due, mask);
                // advance_to_mask only guarantees landing on an enabled weekday within
                // the next 7 days - if the file was stale for longer than that, keep
                // jumping a week at a time (same weekday, still respects the mask).
                while(due <= now) {
                    due += 7 * 24 * 60 * 60;
                }
            }

            app->schedule_entries[slot].active = true;
            app->schedule_entries[slot].action = (AcRemoteScheduleAction)actions[i];
            app->schedule_entries[slot].absolute = absolutes[i] != 0;
            app->schedule_entries[slot].repeat_days_mask = mask;
            app->schedule_entries[slot].hour = (uint8_t)hours[i];
            app->schedule_entries[slot].minute = (uint8_t)minutes[i];
            app->schedule_entries[slot].due_timestamp = due;
            slot++;
        }

        success = true;
    } while(false);

    furi_record_close(RECORD_STORAGE);
    furi_string_free(header);
    flipper_format_free(ff);
    return success;
}

bool ac_remote_schedule_store(AC_RemoteApp* app) {
    Storage* storage = furi_record_open(RECORD_STORAGE);
    FlipperFormat* ff = flipper_format_file_alloc(storage);

    bool success = false;
    do {
        if(!flipper_format_file_open_always(ff, AC_REMOTE_SCHEDULE_FILE)) break;
        if(!flipper_format_write_header_cstr(ff, "AC Remote Schedule", 1)) break;

        uint32_t actions[AC_REMOTE_SCHEDULE_MAX_ENTRIES];
        uint32_t absolutes[AC_REMOTE_SCHEDULE_MAX_ENTRIES];
        uint32_t repeats[AC_REMOTE_SCHEDULE_MAX_ENTRIES];
        uint32_t hours[AC_REMOTE_SCHEDULE_MAX_ENTRIES];
        uint32_t minutes[AC_REMOTE_SCHEDULE_MAX_ENTRIES];
        uint32_t dues[AC_REMOTE_SCHEDULE_MAX_ENTRIES];
        uint32_t count = 0;

        for(size_t i = 0; i < AC_REMOTE_SCHEDULE_MAX_ENTRIES; i++) {
            const AcRemoteScheduleEntry* entry = &app->schedule_entries[i];
            if(!entry->active) {
                continue;
            }
            actions[count] = entry->action;
            absolutes[count] = entry->absolute ? 1 : 0;
            repeats[count] = entry->repeat_days_mask;
            hours[count] = entry->hour;
            minutes[count] = entry->minute;
            dues[count] = entry->due_timestamp;
            count++;
        }

        if(!flipper_format_write_uint32(ff, "Count", &count, 1)) break;

        bool entries_ok = true;
        if(count > 0) {
            entries_ok = flipper_format_write_uint32(ff, "Action", actions, count) &&
                         flipper_format_write_uint32(ff, "Absolute", absolutes, count) &&
                         flipper_format_write_uint32(ff, "RepeatMask", repeats, count) &&
                         flipper_format_write_uint32(ff, "Hour", hours, count) &&
                         flipper_format_write_uint32(ff, "Minute", minutes, count) &&
                         flipper_format_write_uint32(ff, "Due", dues, count);
        }
        success = entries_ok;
    } while(false);

    furi_record_close(RECORD_STORAGE);
    flipper_format_free(ff);
    return success;
}

bool ac_remote_schedule_add_absolute(
    AC_RemoteApp* app,
    uint8_t hour,
    uint8_t minute,
    AcRemoteScheduleAction action,
    uint8_t repeat_days_mask) {
    int slot = ac_remote_schedule_find_free_slot(app);
    if(slot < 0) {
        return false;
    }

    DateTime due_dt;
    furi_hal_rtc_get_datetime(&due_dt);
    uint32_t now_ts = datetime_datetime_to_timestamp(&due_dt);

    due_dt.hour = hour;
    due_dt.minute = minute;
    due_dt.second = 0;
    uint32_t due_ts = datetime_datetime_to_timestamp(&due_dt);

    if(due_ts <= now_ts) {
        due_ts += 24 * 60 * 60;
    }

    if(repeat_days_mask != 0) {
        due_ts = ac_remote_schedule_align_to_mask(due_ts, repeat_days_mask);
    }

    app->schedule_entries[slot].active = true;
    app->schedule_entries[slot].absolute = true;
    app->schedule_entries[slot].repeat_days_mask = repeat_days_mask;
    app->schedule_entries[slot].action = action;
    app->schedule_entries[slot].hour = hour;
    app->schedule_entries[slot].minute = minute;
    app->schedule_entries[slot].due_timestamp = due_ts;

    return ac_remote_schedule_store(app);
}

bool ac_remote_schedule_add_relative(
    AC_RemoteApp* app,
    uint32_t minutes_from_now,
    AcRemoteScheduleAction action) {
    int slot = ac_remote_schedule_find_free_slot(app);
    if(slot < 0) {
        return false;
    }

    app->schedule_entries[slot].active = true;
    app->schedule_entries[slot].absolute = false;
    app->schedule_entries[slot].repeat_days_mask = 0;
    app->schedule_entries[slot].action = action;
    app->schedule_entries[slot].hour = 0;
    app->schedule_entries[slot].minute = 0;
    app->schedule_entries[slot].due_timestamp =
        furi_hal_rtc_get_timestamp() + minutes_from_now * 60;

    return ac_remote_schedule_store(app);
}

void ac_remote_schedule_remove(AC_RemoteApp* app, size_t index) {
    if(index >= AC_REMOTE_SCHEDULE_MAX_ENTRIES) {
        return;
    }
    app->schedule_entries[index].active = false;
    ac_remote_schedule_store(app);
}

void ac_remote_schedule_process_tick(AC_RemoteApp* app) {
    uint32_t now = furi_hal_rtc_get_timestamp();
    if(now == app->schedule_last_check_timestamp) {
        return;
    }
    app->schedule_last_check_timestamp = now;

    bool changed = false;
    for(size_t i = 0; i < AC_REMOTE_SCHEDULE_MAX_ENTRIES; i++) {
        AcRemoteScheduleEntry* entry = &app->schedule_entries[i];
        if(!entry->active || entry->due_timestamp > now) {
            continue;
        }

        app->app_state.power = (entry->action == AcRemoteScheduleActionOn) ? 1 : 0;
        ac_remote_send_settings(&app->app_state);
        ac_remote_store_settings(&app->app_state);
        if(entry->repeat_days_mask != 0) {
            entry->due_timestamp =
                ac_remote_schedule_advance_to_mask(entry->due_timestamp, entry->repeat_days_mask);
        } else {
            entry->active = false;
        }
        changed = true;
    }

    if(changed) {
        ac_remote_schedule_store(app);
    }
}

void ac_remote_schedule_format_entry(
    const AcRemoteScheduleEntry* entry,
    char* buffer,
    size_t buffer_size) {
    const char* action_str = entry->action == AcRemoteScheduleActionOn ? "ON" : "OFF";
    if(entry->absolute) {
        if(entry->repeat_days_mask == 0) {
            snprintf(buffer, buffer_size, "%s @ %02u:%02u", action_str, entry->hour, entry->minute);
        } else if(entry->repeat_days_mask == AC_REMOTE_SCHEDULE_DAY_ALL) {
            snprintf(
                buffer,
                buffer_size,
                "%s @ %02u:%02u (daily)",
                action_str,
                entry->hour,
                entry->minute);
        } else {
            static const char day_letters[7] = "MTWTFSS";
            char days[8];
            for(int i = 0; i < 7; i++) {
                days[i] = (entry->repeat_days_mask & (1 << i)) ? day_letters[i] : '-';
            }
            days[7] = '\0';
            snprintf(
                buffer,
                buffer_size,
                "%s @ %02u:%02u %s",
                action_str,
                entry->hour,
                entry->minute,
                days);
        }
    } else {
        uint32_t now = furi_hal_rtc_get_timestamp();
        uint32_t remaining = entry->due_timestamp > now ? (entry->due_timestamp - now) : 0;
        snprintf(
            buffer, buffer_size, "%s in %lu min", action_str, (unsigned long)((remaining + 59) / 60));
    }
}
