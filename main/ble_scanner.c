#include <string.h>
#include <stdio.h>
#include "esp_log.h"
#include "nvs_flash.h"
#include "esp_bt.h"
#include "esp_gap_ble_api.h"
#include "esp_bt_main.h"

#define MAX_DEVICES 50
static const char *TAG = "BLE_SCANNER";

typedef struct {
    esp_bd_addr_t address;
    int rssi;
} device_t;

device_t devices[MAX_DEVICES];
int device_count = 0;

// Renamed from gap_cb to my_gap_callback to avoid conflict
void my_gap_callback(esp_gap_ble_cb_event_t event, esp_ble_gap_cb_param_t *param) {
    if (event == ESP_GAP_BLE_SCAN_RESULT_EVT) {
        esp_ble_gap_cb_param_t *res = param;

        if (res->scan_rst.search_evt == ESP_GAP_SEARCH_INQ_RES_EVT) {
            char addr[18];
            snprintf(addr, sizeof(addr),
                     "%02X:%02X:%02X:%02X:%02X:%02X",
                     res->scan_rst.bda[0], res->scan_rst.bda[1], res->scan_rst.bda[2],
                     res->scan_rst.bda[3], res->scan_rst.bda[4], res->scan_rst.bda[5]);

    // Device name
            uint8_t name_len = 0;
            uint8_t *name = esp_ble_resolve_adv_data(res->scan_rst.ble_adv,
                                                     ESP_BLE_AD_TYPE_NAME_CMPL,
                                                     &name_len);

            // Manufacturer data
            uint8_t manu_len = 0;
            uint8_t *manu_data = esp_ble_resolve_adv_data(res->scan_rst.ble_adv,
                                                          ESP_BLE_AD_MANUFACTURER_SPECIFIC_TYPE,
                                                          &manu_len);

            // TX Power
            uint8_t txp_len = 0;
            uint8_t *tx_power = esp_ble_resolve_adv_data(res->scan_rst.ble_adv,
                                                         ESP_BLE_AD_TYPE_TX_PWR,
                                                         &txp_len);

            ESP_LOGI(TAG, "Device found: %s, RSSI: %d", addr, res->scan_rst.rssi);

            if (name && name_len > 0) {
                char name_str[32] = {0};
                memcpy(name_str, name, name_len > 31 ? 31 : name_len);
                ESP_LOGI(TAG, "  Name: %s", name_str);
            }

            if (manu_data && manu_len > 0) {
                ESP_LOGI(TAG, "  Manufacturer Data:");
                for (int i = 0; i < manu_len; i++) {
                    printf("%02X ", manu_data[i]);
   }
                printf("\n");
            }

            if (tx_power && txp_len > 0) {
                ESP_LOGI(TAG, "  TX Power: %d dBm", tx_power[0]);
            }
        }
    }
}


void app_main(void) {
    esp_err_t ret;

    ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ESP_ERROR_CHECK(nvs_flash_init());
    } else {
        ESP_ERROR_CHECK(ret);
    }

    ESP_ERROR_CHECK(esp_bt_controller_mem_release(ESP_BT_MODE_CLASSIC_BT));

    esp_bt_controller_config_t bt_cfg = BT_CONTROLLER_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_bt_controller_init(&bt_cfg));
    ESP_ERROR_CHECK(esp_bt_controller_enable(ESP_BT_MODE_BLE));
    ESP_ERROR_CHECK(esp_bluedroid_init());
    ESP_ERROR_CHECK(esp_bluedroid_enable());
  // Updated to match new function name
    ESP_ERROR_CHECK(esp_ble_gap_register_callback(my_gap_callback));

    esp_ble_scan_params_t scan_params = {
        .scan_type = BLE_SCAN_TYPE_ACTIVE,
        .own_addr_type = BLE_ADDR_TYPE_PUBLIC,
        .scan_filter_policy = BLE_SCAN_FILTER_ALLOW_ALL,
        .scan_interval = 0x50,
        .scan_window = 0x30,
        .scan_duplicate = BLE_SCAN_DUPLICATE_DISABLE
    };

    ESP_ERROR_CHECK(esp_ble_gap_set_scan_params(&scan_params));

esp_ble_gap_set_device_name("ESP32_Scanner");

ESP_ERROR_CHECK(esp_ble_gap_start_scanning(0));
}

