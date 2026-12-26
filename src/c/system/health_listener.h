#pragma once

// last known heartrate in bpm, 0 if there is none
int health_get_heartrate();

// step count of today
int health_get_step_count();

// load the current step count from the health service
void health_refresh_step_count();

// register a single event listener for the application
// there can only be one single callback
void register_health_event_listener();

// unregister the event listener
void unregister_health_event_listener();
