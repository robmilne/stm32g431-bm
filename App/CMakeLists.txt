cmake_minimum_required(VERSION 3.22)
# Enable CMake support for ASM and C languages
enable_language(C ASM)

set(App_Include_Dirs
    ${CMAKE_CURRENT_SOURCE_DIR}/Inc
)

set(App_Application_Src
    ${CMAKE_CURRENT_SOURCE_DIR}/Src/timer.c
    ${CMAKE_CURRENT_SOURCE_DIR}/Src/blink.c
    ${CMAKE_CURRENT_SOURCE_DIR}/Src/lpuart1.c
    ${CMAKE_CURRENT_SOURCE_DIR}/Src/usart1.c
    ${CMAKE_CURRENT_SOURCE_DIR}/Src/cmd.c
    ${CMAKE_CURRENT_SOURCE_DIR}/Src/tests.c
    ${CMAKE_CURRENT_SOURCE_DIR}/Src/iofunc.c
)

target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE ${App_Include_Dirs})

target_sources(${CMAKE_PROJECT_NAME} PRIVATE ${App_Application_Src})

# Validate that STM32CubeMX code is compatible with C standard
if((CMAKE_C_STANDARD EQUAL 90) OR (CMAKE_C_STANDARD EQUAL 99))
    message(ERROR "Generated code requires C11 or higher")
endif()
