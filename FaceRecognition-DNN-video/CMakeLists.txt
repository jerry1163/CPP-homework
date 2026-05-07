cmake_minimum_required(VERSION 3.19)
project(FaceRecognition-DNN-video LANGUAGES CXX)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets)
find_package(Qt6 REQUIRED COMPONENTS Widgets)

qt_standard_project_setup()

# 请将 OpenCV_DIR 修改为你本地 OpenCV 的安装路径
# 例如：set(OpenCV_DIR D:/opencv/build) 或 set(OpenCV_DIR /usr/local/lib/cmake/opencv4)
set(OpenCV_DIR C:/opencv/build)
find_package(OpenCV REQUIRED)
include_directories(${OpenCV_INCLUDE_DIRS})

qt_add_executable(FaceRecognition-DNN-video
    WIN32 MACOSX_BUNDLE
    main.cpp
    mainwindow.h
    mainwindow.cpp


)

target_link_libraries(FaceRecognition-DNN-video
    PRIVATE
        Qt::Core
        Qt::Widgets
        ${OpenCV_LIBRARIES}
)
target_link_libraries(FaceRecognition-DNN-video PRIVATE Qt6::Widgets)

include(GNUInstallDirs)

install(TARGETS FaceRecognition-DNN-video
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET FaceRecognition-DNN-video
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})
