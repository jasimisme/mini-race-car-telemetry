#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#include "app/app.h"

void setup() {
    if (!App::init()) {
        Serial.println("[Main] System initialization failed! Halting loop.");
        return;
    }

    // Free Arduino loopTask stack once FreeRTOS tasks are running
    vTaskDelete(nullptr);
}

void loop() {
    vTaskDelay(pdMS_TO_TICKS(1000));
}
