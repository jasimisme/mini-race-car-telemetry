#pragma once

namespace App {

    /**
     * @brief Initialize hardware buses, drivers, services, queues, and FreeRTOS tasks.
     * @return true if core RTOS primitives and tasks were created successfully.
     */
    bool init();

} // namespace App
