#pragma once

// last known heartrate in bpm, 0 if there is none
int health_get_heartrate();

// heart rate in bpm during a walk, a run or a workout that the watch has detected or the user has started,
// 0 if there is no activity or no recent reading
int health_get_activity_heartrate();

// step count of today
int health_get_step_count();

// load the current step count from the health service
void health_refresh_step_count();

// register a single event listener for the application
// there can only be one single callback
void register_health_event_listener();

// unregister the event listener
void unregister_health_event_listener();
