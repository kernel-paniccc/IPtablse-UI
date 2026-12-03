cmake_minimum_required(VERSION 3.16)

project(IptablesUiDemo VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Network)

qt_add_executable(iptables-ui
    src/profile/ruleprofile.cpp
    src/main.cpp
    src/ui/mainwindow.cpp
    src/ui/mainwindow.h
    src/monitoring/iptablesrule.h
    src/monitoring/iptablesloader.cpp
    src/monitoring/iptablesloader.h
    src/monitoring/networkmonitor.cpp
    src/monitoring/networkmonitor.h
    src/ui/trafficwidget.cpp
    src/ui/trafficwidget.h
    src/storage/profilestorage_json.cpp
)

target_include_directories(iptables-ui PRIVATE src)
target_link_libraries(iptables-ui PRIVATE Qt6::Widgets Qt6::Network)

