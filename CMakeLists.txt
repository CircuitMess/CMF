set(SRC_DIRS
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Containers"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Core"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Devices"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Drivers"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Entity"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Event"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Log"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Memory"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Misc"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Object"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Periphery"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Services"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Statics"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Thread"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Util"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/FileSystem"
        CACHE INTERNAL "" FORCE)

set(EXCLUDED_ITEMS
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Devices/Display.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Devices/Display.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Devices/Camera.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Devices/Camera.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Periphery/WiFi.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Periphery/WiFi.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Services/Audio/AACAudioGenerator.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Services/Audio/AACAudioGenerator.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Services/Audio/FileAudioSource.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Services/Audio/FileAudioSource.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Services/Audio/Audio.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Services/Audio/Audio.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Services/Audio/AudioSource.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Services/Audio/AudioGenerator.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Services/Modules/ModuleDefs.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Services/Modules/ModuleDevice.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Services/Modules/ModuleDevice.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Services/Modules/ModuleService.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Services/Modules/ModuleType.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Services/Modules/ModuleDevices/TempHumModule.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Services/Modules/ModuleDevices/TempHumModule.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Services/Modules/ModuleDevices/LEDModule.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Services/Modules/ModuleDevices/LEDModule.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Services/Modules/ModuleDevices/MotionModule.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Services/Modules/ModuleDevices/MotionModule.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Services/Modules/ModuleDevices/CO2Module.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Services/Modules/ModuleDevices/CO2Module.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Services/Modules/ModuleDevices/IRModule.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Services/Modules/ModuleDevices/IRModule.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Services/Modules/ModuleDevices/PerfboardModule.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Services/Modules/ModuleDevices/PerfboardModule.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Services/Modules/ModuleDevices/PhotoresModule.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Services/Modules/ModuleDevices/PhotoresModule.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Services/Modules/ModuleDevices/AccelerometerModule.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Services/Modules/ModuleDevices/AccelerometerModule.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Drivers/Input/InputTouchGPIO.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Drivers/Input/InputTouchGPIO.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Drivers/Output/OutputMCPWM.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Drivers/Output/OutputMCPWM.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Devices/WS2812B.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Devices/WS2812B.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Drivers/Output/OutputWS2812B.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Drivers/Output/OutputWS2812B.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Devices/VL53L0X.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Devices/VL53L0X.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Devices/AXP2101.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Devices/AXP2101.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Drivers/Input/InputAXP2101.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/Drivers/Input/InputAXP2101.h"
        CACHE INTERNAL "" FORCE)

foreach(SRC IN LISTS SRC_DIRS)
    file(GLOB_RECURSE DIR_SOURCES "${SRC}/*/**.h" "${SRC}/*/**.cpp" "${SRC}/*/**.hpp" "${SRC}/*/**.inl" "${SRC}/**.h" "${SRC}/**.cpp" "${SRC}/**.hpp" "${SRC}/**.inl")
    list(APPEND SOURCES ${DIR_SOURCES})
endforeach()

foreach(SRC IN LISTS EXCLUDED_ITEMS)
    list(REMOVE_ITEM SOURCES "${SRC}")
endforeach()

set(LIBS_INCL "${CMAKE_CURRENT_SOURCE_DIR}/lib/glm/glm" "${CMAKE_CURRENT_SOURCE_DIR}/lib/libhelix-aac/src" CACHE INTERNAL "" FORCE)

# Modules
if(CONFIG_CMF_MODULES)
    list(APPEND SOURCES
            "${CMAKE_CURRENT_SOURCE_DIR}/src/Services/Modules/ModuleDefs.h"
            "${CMAKE_CURRENT_SOURCE_DIR}/src/Services/Modules/ModuleDevice.cpp"
            "${CMAKE_CURRENT_SOURCE_DIR}/src/Services/Modules/ModuleDevice.h"
            "${CMAKE_CURRENT_SOURCE_DIR}/src/Services/Modules/ModuleService.h"
            "${CMAKE_CURRENT_SOURCE_DIR}/src/Services/Modules/ModuleType.h")

    if(CONFIG_CMF_MODULE_TEMPHUM)
        list(APPEND SOURCES
                "${CMAKE_CURRENT_SOURCE_DIR}/src/Services/Modules/ModuleDevices/TempHumModule.cpp"
                "${CMAKE_CURRENT_SOURCE_DIR}/src/Services/Modules/ModuleDevices/TempHumModule.h")
    endif()
    if(CONFIG_CMF_MODULE_LED)
        list(APPEND SOURCES
                "${CMAKE_CURRENT_SOURCE_DIR}/src/Services/Modules/ModuleDevices/LEDModule.cpp"
                "${CMAKE_CURRENT_SOURCE_DIR}/src/Services/Modules/ModuleDevices/LEDModule.h")
    endif()
    if(CONFIG_CMF_MODULE_MOTION)
        list(APPEND SOURCES
                "${CMAKE_CURRENT_SOURCE_DIR}/src/Services/Modules/ModuleDevices/MotionModule.cpp"
                "${CMAKE_CURRENT_SOURCE_DIR}/src/Services/Modules/ModuleDevices/MotionModule.h")
    endif()
    if(CONFIG_CMF_MODULE_CO2)
        list(APPEND SOURCES
                "${CMAKE_CURRENT_SOURCE_DIR}/src/Services/Modules/ModuleDevices/CO2Module.cpp"
                "${CMAKE_CURRENT_SOURCE_DIR}/src/Services/Modules/ModuleDevices/CO2Module.h")
    endif()
    if(CONFIG_CMF_MODULE_IR)
        list(APPEND SOURCES
                "${CMAKE_CURRENT_SOURCE_DIR}/src/Services/Modules/ModuleDevices/IRModule.cpp"
                "${CMAKE_CURRENT_SOURCE_DIR}/src/Services/Modules/ModuleDevices/IRModule.h")
    endif()
    if(CONFIG_CMF_MODULE_PERFBOARD)
        list(APPEND SOURCES
                "${CMAKE_CURRENT_SOURCE_DIR}/src/Services/Modules/ModuleDevices/PerfboardModule.cpp"
                "${CMAKE_CURRENT_SOURCE_DIR}/src/Services/Modules/ModuleDevices/PerfboardModule.h")
    endif()
    if(CONFIG_CMF_MODULE_PHOTORES)
        list(APPEND SOURCES
                "${CMAKE_CURRENT_SOURCE_DIR}/src/Services/Modules/ModuleDevices/PhotoresModule.cpp"
                "${CMAKE_CURRENT_SOURCE_DIR}/src/Services/Modules/ModuleDevices/PhotoresModule.h")
    endif()
    if(CONFIG_CMF_MODULE_ACCELEROMETER)
        list(APPEND SOURCES
                "${CMAKE_CURRENT_SOURCE_DIR}/src/Services/Modules/ModuleDevices/AccelerometerModule.cpp"
                "${CMAKE_CURRENT_SOURCE_DIR}/src/Services/Modules/ModuleDevices/AccelerometerModule.h")
    endif()
endif()

# LVGL specific
if(CONFIG_CMF_LVGL)
    file(GLOB_RECURSE GRAPHICS_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/src/LV_Interface/**.cpp" "${CMAKE_CURRENT_SOURCE_DIR}/src/LV_Interface/**.c" "${CMAKE_CURRENT_SOURCE_DIR}/src/LV_Interface/**.hpp" "${CMAKE_CURRENT_SOURCE_DIR}/src/LV_Interface/**.h")
    list(APPEND SOURCES ${GRAPHICS_SOURCES})
endif()

# LGFX specific
if(CONFIG_CMF_LGFX)
    list(APPEND SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/src/Devices/Display.cpp" "${CMAKE_CURRENT_SOURCE_DIR}/src/Devices/Display.h")
endif()

# Audio specific
if(CONFIG_CMF_AUDIO)
    list(APPEND SOURCES  "${CMAKE_CURRENT_SOURCE_DIR}/src/Services/Audio/AACAudioGenerator.h"
            "${CMAKE_CURRENT_SOURCE_DIR}/src/Services/Audio/AACAudioGenerator.cpp"
            "${CMAKE_CURRENT_SOURCE_DIR}/src/Services/Audio/Audio.h"
            "${CMAKE_CURRENT_SOURCE_DIR}/src/Services/Audio/Audio.cpp"
            "${CMAKE_CURRENT_SOURCE_DIR}/src/Services/Audio/AudioSource.h"
            "${CMAKE_CURRENT_SOURCE_DIR}/src/Services/Audio/AudioGenerator.h"
            "${CMAKE_CURRENT_SOURCE_DIR}/src/Services/Audio/FileAudioSource.h"
            "${CMAKE_CURRENT_SOURCE_DIR}/src/Services/Audio/FileAudioSource.cpp")
    file(GLOB_RECURSE LIBS "${CMAKE_CURRENT_SOURCE_DIR}/lib/libhelix-aac/src/**.cpp" "${CMAKE_CURRENT_SOURCE_DIR}/lib/libhelix-aac/src/**.c")
else()
    set(LIBS "" CACHE INTERNAL "" FORCE)
endif()

# Camera specific
if(CONFIG_CMF_CAMERA)
    list(APPEND SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/src/Devices/Camera.h" "${CMAKE_CURRENT_SOURCE_DIR}/src/Devices/Camera.cpp")
endif()

# WiFi specific
if(CONFIG_CMF_WIFI)
    list(APPEND SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/src/Periphery/WiFi.cpp" "${CMAKE_CURRENT_SOURCE_DIR}/src/Periphery/WiFi.h")
endif()

# Touch specific
if(CONFIG_CMF_TOUCH)
    list(APPEND SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/src/Drivers/Input/InputTouchGPIO.cpp" "${CMAKE_CURRENT_SOURCE_DIR}/src/Drivers/Input/InputTouchGPIO.h")
endif()

# MCPWM specific
if(CONFIG_CMF_MCPWM)
list(APPEND SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/src/Drivers/Output/OutputMCPWM.cpp" "${CMAKE_CURRENT_SOURCE_DIR}/src/Drivers/Output/OutputMCPWM.h")
endif()

if(CONFIG_CMF_WS2812B)
    list(APPEND SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/src/Devices/WS2812B.cpp" "${CMAKE_CURRENT_SOURCE_DIR}/src/Devices/WS2812B.h" "${CMAKE_CURRENT_SOURCE_DIR}/src/Drivers/Output/OutputWS2812B.cpp" "${CMAKE_CURRENT_SOURCE_DIR}/src/Drivers/Output/OutputWS2812B.h")
endif()

if(CONFIG_CMF_VL53L0X)
    list(APPEND SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/src/Devices/VL53L0X.cpp" "${CMAKE_CURRENT_SOURCE_DIR}/src/Devices/VL53L0X.h")
endif()

if(CONFIG_CMF_AXP2101)
    list(APPEND SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/src/Devices/AXP2101.cpp" "${CMAKE_CURRENT_SOURCE_DIR}/src/Devices/AXP2101.h" "${CMAKE_CURRENT_SOURCE_DIR}/src/Drivers/Input/InputAXP2101.cpp" "${CMAKE_CURRENT_SOURCE_DIR}/src/Drivers/Input/InputAXP2101.h")
endif()

set(REQUIRED_COMPONENTS "esp_timer" "driver" "spiffs" "esp_adc" "esp_wifi" CACHE INTERNAL "" FORCE)

idf_component_register(SRCS ${SOURCES}  ${LIBS} INCLUDE_DIRS "src"  ${LIBS_INCL} REQUIRES ${REQUIRED_COMPONENTS})
