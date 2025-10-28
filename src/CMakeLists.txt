add_executable(${ProjectName}
    main.c
    ../inc/ssd1306.c
    ../inc/ssd1306_fonts.c
    ../inc/ssd1306_bitmaps.c
)

target_include_directories(${ProjectName} PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}
)

pico_enable_stdio_uart(${ProjectName} 0)
pico_enable_stdio_usb(${ProjectName} 1)

target_link_libraries(${ProjectName} 
    pico_stdlib 
    FreeRTOS-Kernel-Heap4 
    hardware_gpio
    hardware_adc
    hardware_pwm
    hardware_i2c
)

pico_add_extra_outputs(${ProjectName})
