idf_component_register(SRCS "app_main.c" "ble_beacon.c"
    INCLUDE_DIRS "." PRIV_REQUIRES bt nvs_flash esp_hw_support esp_driver_gpio)
