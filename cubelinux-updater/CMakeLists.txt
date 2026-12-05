cmake_minimum_required(VERSION 3.25)
project(cubelinux-updater VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Gui Qml Quick Widgets)

qt_add_executable(cubelinux-updater
    src/main.cpp
    src/updatecontroller.cpp
    src/updatecontroller.h
)

qt_add_qml_module(cubelinux-updater
    URI CubeLinux.Updater
    VERSION 1.0
    QML_FILES qml/Main.qml
)

target_link_libraries(cubelinux-updater PRIVATE
    Qt6::Core Qt6::Gui Qt6::Qml Qt6::Quick Qt6::Widgets
)

qt_add_executable(cubelinux-updater-helper src/update-helper.cpp)
target_link_libraries(cubelinux-updater-helper PRIVATE Qt6::Core)

install(TARGETS cubelinux-updater RUNTIME DESTINATION bin)
install(TARGETS cubelinux-updater-helper RUNTIME DESTINATION libexec)
install(FILES data/org.cubelinux.Updater.desktop DESTINATION share/applications)
install(FILES data/cubelinux-updater-autostart.desktop DESTINATION /etc/xdg/autostart)
install(FILES data/org.cubelinux.Updater.policy DESTINATION share/polkit-1/actions)
install(FILES data/50-cubelinux-updater.rules DESTINATION share/polkit-1/rules.d)
