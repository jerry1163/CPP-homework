cmake_minimum_required(VERSION 3.16)

project(MyShulteGrid LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 6.2 REQUIRED COMPONENTS Widgets TextToSpeech Multimedia)

set(PROJECT_SOURCES
    main.cpp
    mywidget.cpp
    mywidget.h
)

qt_add_executable(MyShulteGrid
    MANUAL_FINALIZATION
    ${PROJECT_SOURCES}
)


target_link_libraries(MyShulteGrid PRIVATE
    Qt::Widgets
    Qt::TextToSpeech
    Qt::Multimedia
)

install(TARGETS MyShulteGrid
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
