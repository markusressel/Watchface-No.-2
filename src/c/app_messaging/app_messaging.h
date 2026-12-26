#pragma once

#include <stdbool.h>

void app_messaging_initialize();

// Call this when the phone connects or disconnects. Requests are only sent and retried while it is connected, and the
// pending ones are sent on reconnect.
void app_messaging_connection_changed(bool connected);

// The functions below return immediately. Requests are sent as soon as the outbox is free and retried if sending fails.

void app_messaging_send_app_ready();

void app_messaging_send_app_ready_and_request_settings();

void app_messaging_request_weather();
