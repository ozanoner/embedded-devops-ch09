idf_component_register(SRCS "main.c" "stub_link.c" "stub_frames.c" "sensor.c" "faults.c" "stress.c" "button.c"
                       INCLUDE_DIRS "."
                       REQUIRES tlv_protocol esp_driver_uart espressif__button)
