cmake_minimum_required(VERSION 3.21)

file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/VERSION" UQTASKS_VERSION LIMIT_COUNT 1)
project(uqtasks VERSION ${UQTASKS_VERSION} LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

option(UQTASKS_TESTS "Build the core tests" ON)

# Qt 6.7+ only: no KDE frameworks. Network for Hyprland's socket and the one-window socket,
# DBus for scdr.
find_package(Qt6 6.7 REQUIRED COMPONENTS Core Gui Quick QuickControls2 Network DBus)

qt_standard_project_setup(REQUIRES 6.7)

# Everything that needs no window: reading /proc and /sys, grouping into apps, the list's rows,
# settings, scdr's rule edits, ending processes. The CLI and the tests use only this.
add_library(uqtasks_core STATIC
    src/procfs.cpp src/procfs.h
    src/system.cpp src/system.h
    src/gpuuse.cpp src/gpuuse.h
    src/cards.cpp src/cards.h
    src/perf.cpp src/perf.h
    src/apps.cpp src/apps.h
    src/windows.cpp src/windows.h
    src/sampler.cpp src/sampler.h
    src/listing.cpp src/listing.h
    src/scdrrules.cpp src/scdrrules.h
    src/endtask.cpp src/endtask.h
    src/config.cpp src/uqsettings.cpp src/uqsettings.h src/config.h
    src/cli.cpp src/cli.h
    src/theme.h src/uqtheme.cpp src/uqtheme.h
    src/uqdiag.cpp src/uqdiag.h
)
target_include_directories(uqtasks_core PUBLIC src)
target_compile_definitions(uqtasks_core PUBLIC UQTASKS_VERSION="${PROJECT_VERSION}")
target_link_libraries(uqtasks_core PUBLIC Qt6::Core Qt6::Network)

qt_add_executable(uqtasks
    src/main.cpp
    src/uqwheel_quick.cpp src/uqwheel.h
    src/app.cpp src/app.h
    src/worker.cpp src/worker.h
    src/meters.cpp src/meters.h
    src/performance.cpp src/performance.h
    src/taskmodel.cpp src/taskmodel.h
    src/scdr.cpp src/scdr.h
    src/instance.cpp src/instance.h
    src/iconprovider.cpp src/iconprovider.h
)

# Must be set before the module is defined, or qmldir lists Theme as a plain type.
set_source_files_properties(qml/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_qml_module(uqtasks
    URI Uqtasks
    VERSION 1.0
    QML_FILES
        qml/ActionBar.qml
        qml/ConfirmEnd.qml
        qml/IconButton.qml
        qml/KeysHelp.qml
        qml/Main.qml
        qml/MeterCard.qml
        qml/MeterRow.qml
        qml/PerfDetail.qml
        qml/PerfGraph.qml
        qml/PerfTile.qml
        qml/PerfView.qml
        qml/PillButton.qml
        qml/PriorityDialog.qml
        qml/SettingsDialog.qml
        qml/TaskList.qml
        qml/TaskRow.qml
        qml/Theme.qml
        qml/ThemedSwitch.qml
        qml/Toast.qml
        qml/TopBar.qml
        qml/UqChangedMark.qml
        qml/UqMenuItem.qml
        qml/UqScrollBar.qml
        qml/UqScrollView.qml
        qml/UqPick.qml
        qml/UqCopy.qml
        qml/UqErrorLine.qml
        qml/UqThemeBase.qml
        qml/logic.js
        qml/perf.js
    RESOURCES
        icons/app.svg icons/apps.svg icons/chevron-down.svg icons/chevron-up.svg icons/close.svg
        icons/copy.svg icons/cpu.svg icons/disk.svg icons/end.svg icons/force.svg icons/gpu.svg icons/list.svg
        icons/memory.svg icons/menu.svg icons/network.svg icons/pause.svg icons/performance.svg icons/play.svg
        icons/priority.svg icons/refresh.svg icons/search.svg
        icons/settings.svg icons/uqtasks.svg icons/wifi.svg
)

target_link_libraries(uqtasks PRIVATE uqtasks_core Qt6::Gui Qt6::Quick Qt6::QuickControls2
    Qt6::Network Qt6::DBus)

include(GNUInstallDirs)
install(TARGETS uqtasks RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES packaging/desktop/io.github.asafelobotomy.uqtasks.desktop
    DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES packaging/desktop/io.github.asafelobotomy.uqtasks.metainfo.xml
    DESTINATION ${CMAKE_INSTALL_DATADIR}/metainfo)
install(FILES icons/uqtasks.svg
    DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps
    RENAME io.github.asafelobotomy.uqtasks.svg)
# uQ's integration files: inert without uQ.
install(DIRECTORY uq/pages/uqtasks DESTINATION ${CMAKE_INSTALL_DATADIR}/uq/settings/pages)
install(FILES uq/diag/uqtasks.toml DESTINATION ${CMAKE_INSTALL_DATADIR}/uq/diag)

if(UQTASKS_TESTS)
    enable_testing()
    find_package(Qt6 REQUIRED COMPONENTS Test)
    foreach(t procfs system cards perf apps listing scdrrules config)
        add_executable(tst_${t} tests/core/tst_${t}.cpp)
        target_link_libraries(tst_${t} PRIVATE uqtasks_core Qt6::Test)
        add_test(NAME ${t} COMMAND tst_${t})
    endforeach()
endif()
