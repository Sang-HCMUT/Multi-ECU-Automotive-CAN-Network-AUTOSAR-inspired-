cmake_minimum_required(VERSION 3.10)
project(AutosarCommon)

# ECU-agnostic AUTOSAR Core library linked by ABS, Airbag, and EPS nodes.
set(SOURCES
    mcal/Can_Drv.c
    mcal/Gpt.c
    mcal/Pwm.c
    mcal/Adc.c
    mcal/I2c.c
    mcal/Dio.c
    mcal/Mpu6050.c
    bsw/CanIf.c
    bsw/Com.c
    bsw/Diagnostic.c
    bsw/EcuM.c
    services/Det.c
    services/SchM.c
)

add_library(autosar_core STATIC ${SOURCES})

target_include_directories(autosar_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/base
    ${CMAKE_CURRENT_SOURCE_DIR}/config
    ${CMAKE_CURRENT_SOURCE_DIR}/services
    ${CMAKE_CURRENT_SOURCE_DIR}/mcal
    ${CMAKE_CURRENT_SOURCE_DIR}/bsw
)

if(TARGET stm32cubemx)
    target_link_libraries(autosar_core PUBLIC stm32cubemx)
endif()
