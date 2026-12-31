
cmake_minimum_required(VERSION 3.16)

project(QtFFmpegPlayer VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Quick)

find_package(PkgConfig REQUIRED)

pkg_check_modules(FFMPEG REQUIRED IMPORTED_TARGET
    libavformat
    libavcodec
    libavutil
    libswscale
)

qt_standard_project_setup()

qt_add_executable(QtFFmpegPlayer
    main.cpp
    player/VideoProvider.h
    player/QImageVideoFrame.h
    player/StreamStatus.h
    decoder/VideoFrame.h
    decoder/VideoDecoder.h
    decoder/VideoDecoder.cpp
)

qt_add_qml_module(QtFFmpegPlayer
    URI QtFFmpegPlayer
    VERSION 1.0

    QML_FILES
        Main.qml
)

target_link_libraries(QtFFmpegPlayer PRIVATE
    Qt6::Quick
    PkgConfig::FFMPEG
)

set_target_properties(QtFFmpegPlayer PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)
