idf_component_register(
    SRCS
        "main.c"
        "rf_receiver.c"
        "registration.c"
        "sensors.c"
        "ble_service.c"
        "can_bus.c"
    INCLUDE_DIRS "."
    REQUIRES
        driver nvs_flash esp_timer bt
        cc1101 tpms_decoders
)
