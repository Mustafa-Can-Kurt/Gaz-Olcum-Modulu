idf_component_register(SRCS "main.cpp"
                            "device_context.cpp"
                            "sensor_queue.cpp"
                            "mq7_sensor.cpp"
                            "mq4_sensor.cpp"
                            "mq5_sensor.cpp"
                            "lcd_display.cpp"
                    INCLUDE_DIRS "."
                    PRIV_REQUIRES esp_adc esp_driver_i2c esp_driver_gpio esp_timer)
