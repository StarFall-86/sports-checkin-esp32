#include "ble_beacon.h"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"

#define LED_PIN GPIO_NUM_8
#define LED_ON_MS 100
#define LED_OFF_MS 1900

void app_main(void)
{
    ESP_ERROR_CHECK(nvs_flash_init());
    ESP_ERROR_CHECK(beacon_init());
    ESP_ERROR_CHECK(beacon_set_enabled(true));

    gpio_deep_sleep_hold_dis();
    ESP_ERROR_CHECK(gpio_hold_dis(LED_PIN));
    ESP_ERROR_CHECK(gpio_set_level(LED_PIN, 1));
    ESP_ERROR_CHECK(gpio_set_direction(LED_PIN, GPIO_MODE_OUTPUT));
    for (;;) {
        ESP_ERROR_CHECK(gpio_set_level(LED_PIN, 0));
        vTaskDelay(pdMS_TO_TICKS(LED_ON_MS));
        ESP_ERROR_CHECK(gpio_set_level(LED_PIN, 1));
        vTaskDelay(pdMS_TO_TICKS(LED_OFF_MS));
    }
}
