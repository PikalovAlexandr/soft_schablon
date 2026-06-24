cmake_minimum_required(VERSION 3.16)
project(schablon-rzd_rosa VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" OR CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    add_compile_options(-finput-charset=UTF-8 -fexec-charset=UTF-8)
elseif(MSVC)
    add_compile_options(/utf-8)
endif()

if(CMAKE_CROSSCOMPILING)
    find_program(QT_HOST_MOC moc)
    find_program(QT_HOST_RCC rcc)
    if(NOT QT_HOST_MOC OR NOT QT_HOST_RCC)
        message(FATAL_ERROR "Cross-build needs host Qt tools: sudo apt install qttools5-dev-tools")
    endif()
    set(Qt5Core_MOC_EXECUTABLE ${QT_HOST_MOC} CACHE FILEPATH "" FORCE)
    set(Qt5Core_RCC_EXECUTABLE ${QT_HOST_RCC} CACHE FILEPATH "" FORCE)
    set(CMAKE_AUTOMOC_EXECUTABLE ${QT_HOST_MOC} CACHE FILEPATH "" FORCE)
    set(CMAKE_AUTORCC_EXECUTABLE ${QT_HOST_RCC} CACHE FILEPATH "" FORCE)
endif()

find_package(Qt5 REQUIRED COMPONENTS Core Gui Widgets Qml Quick Network)
set(QT_COMPONENTS Qt5::Core Qt5::Gui Qt5::Widgets Qt5::Qml Qt5::Quick Qt5::Network)

find_package(Qt5SerialPort QUIET)
if(Qt5SerialPort_FOUND)
    list(APPEND QT_COMPONENTS Qt5::SerialPort)
    add_compile_definitions(RZD_HAS_SERIALPORT=1)
    message(STATUS "schablon-rzd_rosa: Qt SerialPort enabled")
else()
    message(STATUS "schablon-rzd_rosa: Qt SerialPort not found — USB serial disabled")
endif()

find_package(Qt5Bluetooth QUIET)
if(Qt5Bluetooth_FOUND)
    list(APPEND QT_COMPONENTS Qt5::Bluetooth)
    add_compile_definitions(RZD_HAS_BLUETOOTH=1)
    message(STATUS "schablon-rzd_rosa: Qt Bluetooth enabled")
else()
    message(STATUS "schablon-rzd_rosa: Qt Bluetooth not found")
endif()

find_package(Qt5DBus QUIET)
if(Qt5DBus_FOUND)
    list(APPEND QT_COMPONENTS Qt5::DBus)
endif()

find_package(Qt5GraphicalEffects QUIET)
if(Qt5GraphicalEffects_FOUND)
    list(APPEND QT_COMPONENTS Qt5::GraphicalEffects)
endif()

option(RZD_DEBUG_BUILD "Enable debug transports (USB, emulator)" OFF)

set(SOURCES
    src/main.cpp
    src/core/JsonMeasurementParser.cpp
    src/core/MeasurementModel.cpp
    src/core/RzdAppController.cpp
    src/core/RzdSerialPorts.cpp
    src/transport/ITransport.cpp
    src/transport/RzdEmulatorTransport.cpp
    src/transport/BluetoothTransport.cpp
    src/transport/UsbSerialTransport.cpp
    src/transport/WifiTransport.cpp
    src/connection/ConnectionManager.cpp
    resources/qml.qrc
)

add_executable(schablon-rzd_rosa ${SOURCES})
target_include_directories(schablon-rzd_rosa PRIVATE src)
target_link_libraries(schablon-rzd_rosa PRIVATE ${QT_COMPONENTS})

if(RZD_DEBUG_BUILD)
    message(STATUS "schablon-rzd_rosa: debug build (USB, emulator)")
    target_compile_definitions(schablon-rzd_rosa PRIVATE RZD_DEBUG_BUILD=1)
else()
    target_compile_definitions(schablon-rzd_rosa PRIVATE RZD_DEBUG_BUILD=0)
endif()

if(CMAKE_SYSTEM_NAME STREQUAL "Windows")
    set_target_properties(schablon-rzd_rosa PROPERTIES WIN32_EXECUTABLE TRUE)
endif()

install(TARGETS schablon-rzd_rosa RUNTIME DESTINATION bin)
if(UNIX AND NOT APPLE)
    install(FILES metainfo/rosa.schablon-rzd.desktop DESTINATION share/applications)
    install(FILES metainfo/rosa.schablon-rzd.appdata.xml DESTINATION share/metainfo)
    install(FILES metainfo/rosa.schablon-rzd.svg
            DESTINATION share/icons/hicolor/scalable/apps)
    if(EXISTS "${CMAKE_SOURCE_DIR}/resources/icons/hicolor/128x128/apps/rosa.schablon-rzd.png")
        install(FILES resources/icons/hicolor/128x128/apps/rosa.schablon-rzd.png
                DESTINATION share/pixmaps
                RENAME rosa.schablon-rzd.png)
        foreach(_icon_size 16 32 48 64 128 192 256 512)
            if(EXISTS "${CMAKE_SOURCE_DIR}/resources/icons/hicolor/${_icon_size}x${_icon_size}/apps/rosa.schablon-rzd.png")
                install(FILES resources/icons/hicolor/${_icon_size}x${_icon_size}/apps/rosa.schablon-rzd.png
                        DESTINATION share/icons/hicolor/${_icon_size}x${_icon_size}/apps)
            endif()
        endforeach()
    endif()
endif()
