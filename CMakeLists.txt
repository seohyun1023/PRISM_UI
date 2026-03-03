cmake_minimum_required(VERSION 3.16)

project(PRISM_MCS_V1 VERSION 0.1 LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets Network)

# Core data structures
set(CORE_SOURCES
    core/AxisConfig.h
    core/AxisConfig.cpp
    core/MotorState.h
    core/MotorState.cpp
    core/ErrorInfo.h
    core/ErrorInfo.cpp
    core/MotionData.h
    core/MotionData.cpp
    core/SystemStateManager.h
    core/SystemStateManager.cpp
    core/InitOptions.h
    core/InitOptions.cpp
)

# Engine communication
set(ENGINE_SOURCES
    engine/Protocol.h
    engine/Protocol.cpp
    engine/EngineClient.h
    engine/EngineClient.cpp
)

# Common UI elements
set(COMMON_UI_SOURCES
    ui/common/StatusBar.h
    ui/common/StatusBar.cpp
    ui/common/SafetyControl.h
    ui/common/SafetyControl.cpp
    ui/common/LogErrorPanel.h
    ui/common/LogErrorPanel.cpp
    ui/common/AxisStatusPanel.h
    ui/common/AxisStatusPanel.cpp
    ui/common/ThemeManager.h
    ui/common/ThemeManager.cpp
    ui/widgets/XTouchExtenderWidget.h
    ui/widgets/XTouchExtenderWidget.cpp
    ui/widgets/MotionPreviewWidget.h
    ui/widgets/MotionPreviewWidget.cpp
    ui/widgets/AxisLinkWidget.h
    ui/widgets/AxisLinkWidget.cpp
)

# Page UI elements
set(PAGE_SOURCES
    ui/pages/AxisConfigPage.h
    ui/pages/AxisConfigPage.cpp
    ui/pages/RangeLimitPage.h
    ui/pages/RangeLimitPage.cpp
    ui/pages/InitializationPage.h
    ui/pages/InitializationPage.cpp
    ui/pages/RecordingHubPage.h
    ui/pages/RecordingHubPage.cpp
    ui/pages/MotionBuilderPage.h
    ui/pages/MotionBuilderPage.cpp
    ui/pages/OperationSettingsPage.h
    ui/pages/OperationSettingsPage.cpp
)

# MVP Pattern - Models
set(MVP_MODEL_SOURCES
    mvp/models/MotionBuilderModel.h
    mvp/models/MotionBuilderModel.cpp
)

# MVP Pattern - Presenters
set(MVP_PRESENTER_SOURCES
    mvp/presenters/MotionBuilderPresenter.h
    mvp/presenters/MotionBuilderPresenter.cpp
)

# MVP Pattern - Views
set(MVP_VIEW_SOURCES
    mvp/views/IMotionBuilderView.h
    mvp/views/TimelineWidget.h
    mvp/views/TimelineWidget.cpp
    mvp/views/MotionBuilderPageMVP.h
    mvp/views/MotionBuilderPageMVP.cpp
)

# Combine all MVP sources
set(MVP_SOURCES
    ${MVP_MODEL_SOURCES}
    ${MVP_PRESENTER_SOURCES}
    ${MVP_VIEW_SOURCES}
)

# Main application
set(PROJECT_SOURCES
    main.cpp
    mainwindow.cpp
    mainwindow.h
)

if(${QT_VERSION_MAJOR} GREATER_EQUAL 6)
    qt_add_executable(PRISM_MCS_V1
        MANUAL_FINALIZATION
        ${PROJECT_SOURCES}
        ${CORE_SOURCES}
        ${ENGINE_SOURCES}
        ${COMMON_UI_SOURCES}
        ${PAGE_SOURCES}
        ${MVP_SOURCES}
    )
else()
    if(ANDROID)
        add_library(PRISM_MCS_V1 SHARED
            ${PROJECT_SOURCES}
            ${CORE_SOURCES}
            ${ENGINE_SOURCES}
            ${COMMON_UI_SOURCES}
            ${PAGE_SOURCES}
            ${MVP_SOURCES}
        )
    else()
        add_executable(PRISM_MCS_V1
            ${PROJECT_SOURCES}
            ${CORE_SOURCES}
            ${ENGINE_SOURCES}
            ${COMMON_UI_SOURCES}
            ${PAGE_SOURCES}
            ${MVP_SOURCES}
        )
    endif()
endif()

target_include_directories(PRISM_MCS_V1 PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(PRISM_MCS_V1 PRIVATE
    Qt${QT_VERSION_MAJOR}::Widgets
    Qt${QT_VERSION_MAJOR}::Network
)

# Qt for iOS sets MACOSX_BUNDLE_GUI_IDENTIFIER automatically since Qt 6.1.
if(${QT_VERSION} VERSION_LESS 6.1.0)
  set(BUNDLE_ID_OPTION MACOSX_BUNDLE_GUI_IDENTIFIER com.example.PRISM_MCS_V1)
endif()
set_target_properties(PRISM_MCS_V1 PROPERTIES
    ${BUNDLE_ID_OPTION}
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

include(GNUInstallDirs)
install(TARGETS PRISM_MCS_V1
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

if(QT_VERSION_MAJOR EQUAL 6)
    qt_finalize_executable(PRISM_MCS_V1)
endif()
