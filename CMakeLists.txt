cmake_minimum_required(VERSION 3.22)
project(mh_scales LANGUAGES C ASM)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

set(MH1706_SDK_ROOT "$ENV{MH1706_SDK_ROOT}" CACHE PATH "Path to the external MH1706 SDK")
set(sdk_drivers "${MH1706_SDK_ROOT}/MHSCPU_Driver")
if(NOT EXISTS "${sdk_drivers}/src/mhscpu_sysctrl.c")
    message(FATAL_ERROR "Set MH1706_SDK_ROOT to the SDK from the working MH1706 GCC reference project")
endif()

add_library(mh1706_sdk STATIC
    "${sdk_drivers}/src/misc.c"
    "${sdk_drivers}/src/mhscpu_gpio.c"
    "${sdk_drivers}/src/mhscpu_i2c.c"
    "${sdk_drivers}/src/mhscpu_sysctrl.c"
    "${sdk_drivers}/src/mhscpu_timer.c"
)
set_property(TARGET mh1706_sdk PROPERTY C_EXTENSIONS ON)
target_include_directories(mh1706_sdk SYSTEM PUBLIC
    "${MH1706_SDK_ROOT}/CMSIS/Include"
    "${MH1706_SDK_ROOT}/Device/MegaHunt/mhscpu/Include"
    "${MH1706_SDK_ROOT}/BSP/inc"
    "${sdk_drivers}/inc"
)
target_compile_definitions(mh1706_sdk PUBLIC CONFIG_MHSCPU CONFIG_MHSCPU_MH1706 USE_FULL_ASSERT)
target_compile_options(mh1706_sdk PRIVATE -ffunction-sections -fdata-sections)

add_executable(mh_scales
    firmware/platform/startup.S
    firmware/src/main.c
    firmware/src/hw_config.c
    firmware/src/acc_drv.c
    firmware/src/adc_drv.c
    firmware/src/delay.c
    firmware/src/lcd_drv.c
    firmware/src/scale_math.c
)
set_target_properties(mh_scales PROPERTIES SUFFIX ".elf")
target_include_directories(mh_scales PRIVATE firmware/include)
target_compile_options(mh_scales PRIVATE
    $<$<COMPILE_LANGUAGE:C>:-Wall;-Wextra;-Werror;-ffunction-sections;-fdata-sections>
)
target_link_libraries(mh_scales PRIVATE mh1706_sdk)

set(linker_script "${CMAKE_CURRENT_SOURCE_DIR}/firmware/platform/mh1706.ld")
set_property(TARGET mh_scales APPEND PROPERTY LINK_DEPENDS "${linker_script}")
target_link_options(mh_scales PRIVATE
    -nostartfiles
    "-T${linker_script}"
    "LINKER:--gc-sections,-z,noexecstack,-Map,${CMAKE_CURRENT_BINARY_DIR}/mh_scales.map"
)

add_custom_command(TARGET mh_scales POST_BUILD
    COMMAND "${CMAKE_OBJCOPY}" -O binary "$<TARGET_FILE:mh_scales>" "${CMAKE_CURRENT_BINARY_DIR}/mh_scales.bin"
    COMMAND "${CMAKE_SIZE}" "$<TARGET_FILE:mh_scales>"
    BYPRODUCTS "${CMAKE_CURRENT_BINARY_DIR}/mh_scales.bin"
    VERBATIM
)
