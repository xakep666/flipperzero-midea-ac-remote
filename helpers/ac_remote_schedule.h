#pragma once

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#include "../ac_remote_app.h"

#define AC_REMOTE_SCHEDULE_MAX_ENTRIES 8

typedef enum {
    AcRemoteScheduleActionOff = 0,
    AcRemoteScheduleActionOn = 1,
} AcRemoteScheduleAction;

typedef struct {
    bool active;
    bool absolute; // true: fires at hour:minute (next occurrence); false: fires due_timestamp seconds from creation
    AcRemoteScheduleAction action;
    uint8_t hour;
    uint8_t minute;
    uint32_t due_timestamp; // RTC unix timestamp when this entry should fire
} AcRemoteScheduleEntry;

// Loads schedule entries from disk into app->schedule_entries, dropping any entry whose
// due_timestamp has already passed. Also used to zero-initialize the array on first run,
// since AC_RemoteApp is malloc'd (not calloc'd) - always call this once at startup.
bool ac_remote_schedule_load(AC_RemoteApp* app);

bool ac_remote_schedule_store(AC_RemoteApp* app);

bool ac_remote_schedule_add_absolute(
    AC_RemoteApp* app,
    uint8_t hour,
    uint8_t minute,
    AcRemoteScheduleAction action);

bool ac_remote_schedule_add_relative(
    AC_RemoteApp* app,
    uint32_t minutes_from_now,
    AcRemoteScheduleAction action);

void ac_remote_schedule_remove(AC_RemoteApp* app, size_t index);

// Checks pending entries against the current RTC time and fires (sends IR + updates power
// state) any that are due. Rate-limited internally to once per RTC second. Safe to call from
// the app's existing tick callback regardless of which scene is active.
void ac_remote_schedule_process_tick(AC_RemoteApp* app);

void ac_remote_schedule_format_entry(
    const AcRemoteScheduleEntry* entry,
    char* buffer,
    size_t buffer_size);
