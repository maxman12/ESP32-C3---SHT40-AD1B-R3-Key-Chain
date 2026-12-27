idf_component_register(SRCS "main.cpp" "display.cpp" "canvas.cpp" "hardware.cpp"
                       INCLUDE_DIRS "."
                       PRIV_REQUIRES esp_lcd esp_driver_gpio esp_driver_spi esp_driver_i2c
                                     esp_driver_ledc esp_adc esp_partition esp_timer esp_rom esp_app_format)
