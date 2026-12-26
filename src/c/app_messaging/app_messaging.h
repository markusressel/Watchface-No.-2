#pragma once

void app_messaging_initialize();

// The functions below return immediately. Requests are sent as soon as the outbox is free and retried if sending fails.

void app_messaging_send_app_ready();

void app_messaging_send_app_ready_and_request_settings();

void app_messaging_request_weather();
