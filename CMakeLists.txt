cmake_minimum_required(VERSION 3.21)
project(freesbee-disks VERSION 0.45.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(CTest)
include(GNUInstallDirs)

# ---------------------------------------------------------------- Qt 6
find_package(Qt6 6.5 REQUIRED COMPONENTS Core Gui Qml Quick)
qt_standard_project_setup(REQUIRES 6.5)

if(QT_KNOWN_POLICY_QTP0004)
    qt_policy(SET QTP0004 NEW)
endif()
if(QT_KNOWN_POLICY_QTP0005)
    qt_policy(SET QTP0005 NEW)
endif()

# ---------------------------------------------------------------- Core storage library
set(DISKS_CORE_SOURCES
    src/storage_types.h
    src/storage_parsers.h
    src/storage_parsers.cpp
    src/backend/storage_backend.h
    src/backend/demo_backend.h
    src/backend/demo_backend.cpp
)

if(CMAKE_SYSTEM_NAME STREQUAL "FreeBSD")
    list(APPEND DISKS_CORE_SOURCES
        src/backend/freebsd_backend.h
        src/backend/freebsd_backend.cpp
    )
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    list(APPEND DISKS_CORE_SOURCES
        src/backend/linux_backend.h
        src/backend/linux_backend.cpp
    )
endif()

add_library(disks_core STATIC ${DISKS_CORE_SOURCES})
target_include_directories(disks_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(disks_core PUBLIC Qt6::Core)

if(BUILD_TESTING)
    add_executable(test_disks tests/test_disks.cpp)
    target_link_libraries(test_disks PRIVATE disks_core)
    add_test(NAME disks_core COMMAND test_disks)
endif()

# ---------------------------------------------------------------- FreesbeeUI
if(NOT TARGET FreesbeeUI::FreesbeeUI)
    set(FREESBEE_GIT_REPOSITORY "https://github.com/freesbee-desktop/freesbee.git"
        CACHE STRING "Freesbee git repository")
    set(FREESBEE_GIT_TAG "v0.45.0"
        CACHE STRING "Freesbee branch or tag")

    include(FetchContent)
    FetchContent_Declare(freesbee
        GIT_REPOSITORY ${FREESBEE_GIT_REPOSITORY}
        GIT_TAG        ${FREESBEE_GIT_TAG}
    )
    FetchContent_MakeAvailable(freesbee)
endif()

# ---------------------------------------------------------------- Application
qt_add_executable(freesbee-disks
    src/main.cpp
    src/disks_controller.h
    src/disks_controller.cpp
)

set(DISKS_QML_FILES
    qml/Main.qml
    qml/DisksView.qml
    qml/PhysicalDisksPage.qml
    qml/PoolsPage.qml
    qml/DatasetsPage.qml
    qml/BootEnvsPage.qml
    qml/AboutDialog.qml
)
foreach(_qml IN LISTS DISKS_QML_FILES)
    get_filename_component(_qml_name "${_qml}" NAME)
    set_source_files_properties("${_qml}" PROPERTIES QT_RESOURCE_ALIAS "${_qml_name}")
endforeach()

qt_add_qml_module(freesbee-disks
    URI Freesbee.Disks
    VERSION 1.0
    DEPENDENCIES TARGET FreesbeeUI TARGET Mahina
    QML_FILES ${DISKS_QML_FILES}
    RESOURCES
        assets/icons/freesbee-disks.svg
)

target_include_directories(freesbee-disks PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_compile_definitions(freesbee-disks PRIVATE
    DISKS_VERSION="${PROJECT_VERSION}"
    DISKS_BUILD_TRANSLATIONS="${CMAKE_BINARY_DIR}/translations"
    DISKS_INSTALL_TRANSLATIONS="${CMAKE_INSTALL_FULL_DATADIR}/freesbee-disks/translations"
)

target_link_libraries(freesbee-disks PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
    FreesbeeUI::FreesbeeUI
    disks_core
)

add_subdirectory(translations)

# ---------------------------------------------------------------- Install
install(TARGETS freesbee-disks RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES freesbee-disks.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES assets/icons/freesbee-disks.svg DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/docs/help/
        DESTINATION ${CMAKE_INSTALL_DATADIR}/freesbee/help)
