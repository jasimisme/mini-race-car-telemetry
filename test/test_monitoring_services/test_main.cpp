#include <Arduino.h>
#include <math.h>
#include <unity.h>

#include "../../src/services/light_monitoring_service.cpp"
#include "../../src/services/power_monitoring_service.cpp"
#include "../../src/services/temperature_monitoring_service.cpp"

void setUp() {}
void tearDown() {}

void test_power_calculation_and_energy_integration() {
    PowerMonitoringService service;

    // Sample 0 at t = 0 s: initializes baseline without energy jump
    auto out0 = service.update(20.0f, 0.5f, true, 0LL);
    TEST_ASSERT_TRUE(out0.valid);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 10.0f, out0.power_w);
    TEST_ASSERT_DOUBLE_WITHIN(0.000001, 0.0, out0.energy_wh);

    // Sample 1 at t = 1 s (1,000,000 us): 10 W * (1/3600) h = 0.002777... Wh
    auto out1 = service.update(20.0f, 0.5f, true, 1000000LL);
    TEST_ASSERT_TRUE(out1.valid);
    TEST_ASSERT_FLOAT_WITHIN(0.001f, 10.0f, out1.power_w);
    TEST_ASSERT_DOUBLE_WITHIN(0.00001, 10.0 / 3600.0, out1.energy_wh);

    // Sample 2 at t = 2 s: another 10 W * (1/3600) h
    auto out2 = service.update(20.0f, 0.5f, true, 2000000LL);
    TEST_ASSERT_TRUE(out2.valid);
    TEST_ASSERT_DOUBLE_WITHIN(0.00001, 20.0 / 3600.0, out2.energy_wh);
}

void test_power_rejects_invalid_and_skips_long_gaps() {
    PowerMonitoringService service;
    service.update(18.0f, 0.5f, true, 0LL);
    service.update(18.0f, 0.5f, true, 1000000LL);
    const double energy_before = service.energyWh();

    // Out-of-range voltage (> 26.5 V for INA219)
    auto invalid = service.update(30.0f, 0.5f, true, 2000000LL);
    TEST_ASSERT_FALSE(invalid.valid);
    TEST_ASSERT_EQUAL_UINT32(1, service.consecutiveErrors());
    TEST_ASSERT_DOUBLE_WITHIN(0.000001, energy_before, invalid.energy_wh);

    // Long gap (> 10 s) after recovery should not integrate across missing samples
    auto after_gap = service.update(18.0f, 0.5f, true, 20000000LL);
    TEST_ASSERT_TRUE(after_gap.valid);
    TEST_ASSERT_EQUAL_UINT32(0, service.consecutiveErrors());
    TEST_ASSERT_DOUBLE_WITHIN(0.000001, energy_before, after_gap.energy_wh);
}

void test_light_service_validation() {
    LightMonitoringService service;

    auto ok = service.update(45000.0f, true);
    TEST_ASSERT_TRUE(ok.valid);
    TEST_ASSERT_FLOAT_WITHIN(0.1f, 45000.0f, ok.light_lux);

    auto err = service.update(-2.0f, true);
    TEST_ASSERT_FALSE(err.valid);
    TEST_ASSERT_EQUAL_UINT32(1, service.consecutiveErrors());

    auto recovered = service.update(1200.0f, true);
    TEST_ASSERT_TRUE(recovered.valid);
    TEST_ASSERT_EQUAL_UINT32(0, service.consecutiveErrors());
}

void test_temperature_service_fault_detection() {
    TemperatureMonitoringService service;

    auto ok = service.update(42.3f, 0x00, true);
    TEST_ASSERT_TRUE(ok.valid);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 42.3f, ok.temperature_c);

    // Non-zero MAX31856 fault register (e.g., open thermocouple 0x01)
    auto fault = service.update(42.3f, 0x01, true);
    TEST_ASSERT_FALSE(fault.valid);
    TEST_ASSERT_EQUAL_UINT8(0x01, service.lastFaultCode());
    TEST_ASSERT_EQUAL_UINT32(1, service.consecutiveErrors());
}

void setup() {
    delay(2000);
    UNITY_BEGIN();
    RUN_TEST(test_power_calculation_and_energy_integration);
    RUN_TEST(test_power_rejects_invalid_and_skips_long_gaps);
    RUN_TEST(test_light_service_validation);
    RUN_TEST(test_temperature_service_fault_detection);
    UNITY_END();
}

void loop() {}
