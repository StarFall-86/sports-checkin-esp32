#include "ble_beacon.h"
#include "app_config.h"
#include "esp_bt.h"
#include "esp_bt_device.h"
#include "esp_bt_main.h"
#include "esp_gap_ble_api.h"
#include "esp_log.h"
#include "esp_mac.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include <string.h>

#define READY_ADV BIT0
#define READY_SCAN BIT1
#define DONE BIT2
#define FAILED BIT3
static EventGroupHandle_t events;
static bool active, controller_on, host_on;
static const char *TAG = "beacon";
static uint8_t adv[] = {0x02, 0x01, 0x06, 0x1a, 0xff, 0x4c, 0x00, 0x02, 0x15, 0xfd,
                        0xa5, 0x06, 0x93, 0xa4, 0xe2, 0x4f, 0xb1, 0xaf, 0xcf, 0xc6,
                        0xeb, 0x07, 0x64, 0x78, 0x25, 0x27, 0x43, 0x4f, 0x79, 0xb5};
static uint8_t scan[] = {0x0a, 0x09, 'B',  'e',  'e',  'L',  'i',  'n',  'k',
                         'e',  'r',  0x03, 0x03, 0xf0, 0xff, 0x09, 0x16, 0x78,
                         0x25, 0x27, 0x43, 0x4f, 0x79, 0xdb, 0x01};
static esp_ble_adv_params_t params = {.adv_int_min = 320,
                                      .adv_int_max = 320,
                                      .adv_type = ADV_TYPE_SCAN_IND,
                                      .own_addr_type = BLE_ADDR_TYPE_PUBLIC,
                                      .channel_map = ADV_CHNL_ALL,
                                      .adv_filter_policy = ADV_FILTER_ALLOW_SCAN_ANY_CON_ANY};
static void callback(esp_gap_ble_cb_event_t e, esp_ble_gap_cb_param_t *p) {
    esp_bt_status_t result;
    EventBits_t bit;
    switch (e) {
    case ESP_GAP_BLE_ADV_DATA_RAW_SET_COMPLETE_EVT:
        result = p->adv_data_raw_cmpl.status;
        bit = READY_ADV;
        break;
    case ESP_GAP_BLE_SCAN_RSP_DATA_RAW_SET_COMPLETE_EVT:
        result = p->scan_rsp_data_raw_cmpl.status;
        bit = READY_SCAN;
        break;
    case ESP_GAP_BLE_ADV_START_COMPLETE_EVT:
        result = p->adv_start_cmpl.status;
        bit = DONE;
        break;
    case ESP_GAP_BLE_ADV_STOP_COMPLETE_EVT:
        result = p->adv_stop_cmpl.status;
        bit = DONE;
        break;
    default:
        return;
    }
    xEventGroupSetBits(events, result == ESP_BT_STATUS_SUCCESS ? bit : FAILED);
}
static esp_err_t wait_bits(EventBits_t wanted) {
    // Wait for either completion or failure, without losing one of two ready events.
    TickType_t end = xTaskGetTickCount() + pdMS_TO_TICKS(3000);
    while ((int32_t)(end - xTaskGetTickCount()) > 0) {
        EventBits_t bits = xEventGroupGetBits(events);
        if (bits & FAILED)
            return ESP_FAIL;
        if ((bits & wanted) == wanted)
            return ESP_OK;
        vTaskDelay(pdMS_TO_TICKS(10));
    }
    return ESP_ERR_TIMEOUT;
}
esp_err_t beacon_init(void) {
    const uint8_t mac[6] = {0x90, 0x7b, 0xc6, 0x28, 0x1a, 0x41};
    ESP_ERROR_CHECK(esp_iface_mac_addr_set(mac, ESP_MAC_BT));
    events = xEventGroupCreate();
    if (!events)
        return ESP_ERR_NO_MEM;
    esp_bt_controller_config_t c = BT_CONTROLLER_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_bt_controller_init(&c));
    ESP_ERROR_CHECK(esp_bt_controller_enable(ESP_BT_MODE_BLE));
    controller_on = true;
    esp_bluedroid_config_t h = BT_BLUEDROID_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_bluedroid_init_with_cfg(&h));
    ESP_ERROR_CHECK(esp_bluedroid_enable());
    host_on = true;
    ESP_ERROR_CHECK(esp_ble_gap_register_callback(callback));
    ESP_ERROR_CHECK(esp_ble_gap_set_device_name("BeeLinker"));
    ESP_ERROR_CHECK(esp_ble_tx_power_set(ESP_BLE_PWR_TYPE_ADV, BLE_POWER_LEVEL));
    ESP_LOGI(TAG, "Actual MAC " ESP_BD_ADDR_STR, ESP_BD_ADDR_HEX(esp_bt_dev_get_address()));
    ESP_LOGI(TAG, "Requested radio level=%d, readback=%d; calibration byte remains -75",
             BLE_POWER_LEVEL, esp_ble_tx_power_get(ESP_BLE_PWR_TYPE_ADV));
    ESP_ERROR_CHECK(esp_ble_gap_config_adv_data_raw(adv, sizeof adv));
    ESP_ERROR_CHECK(esp_ble_gap_config_scan_rsp_data_raw(scan, sizeof scan));
    return wait_bits(READY_ADV | READY_SCAN);
}
esp_err_t beacon_set_enabled(bool enable) {
    if (enable == active)
        return ESP_OK;
    xEventGroupClearBits(events, DONE | FAILED);
    esp_err_t err =
        enable ? esp_ble_gap_start_advertising(&params) : esp_ble_gap_stop_advertising();
    if (err != ESP_OK)
        return err;
    err = wait_bits(DONE);
    if (err == ESP_OK) {
        active = enable;
        ESP_LOGI(TAG, "advertising=%d", active);
    }
    return err;
}
void beacon_shutdown(void) {
    if (active)
        ESP_ERROR_CHECK(beacon_set_enabled(false));
    if (host_on) {
        ESP_ERROR_CHECK(esp_bluedroid_disable());
        ESP_ERROR_CHECK(esp_bluedroid_deinit());
        host_on = false;
    }
    if (controller_on) {
        ESP_ERROR_CHECK(esp_bt_controller_disable());
        ESP_ERROR_CHECK(esp_bt_controller_deinit());
        controller_on = false;
    }
    if (events) {
        vEventGroupDelete(events);
        events = NULL;
    }
}
