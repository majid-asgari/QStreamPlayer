
cmake_minimum_required(VERSION 3.16)

project(QtFFmpegPlayer VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Quick)

qt_standard_project_setup()

find_package(PkgConfig QUIET)
if(PkgConfig_FOUND)
    pkg_check_modules(FFMPEG QUIET IMPORTED_TARGET
        libavformat
        libavcodec
        libavutil
        libswscale
    )
endif()

if(TARGET PkgConfig::FFMPEG)
    set(FFMPEG_TARGET PkgConfig::FFMPEG)
else()
    set(FFMPEG_ROOT "" CACHE PATH "Root directory of the FFmpeg installation")

    find_path(FFMPEG_INCLUDE_DIR
        NAMES libavformat/avformat.h
        HINTS "${FFMPEG_ROOT}" ENV FFMPEG_ROOT
        PATH_SUFFIXES include
    )

    foreach(component IN ITEMS avformat avcodec avutil swscale)
        find_library(FFMPEG_${component}_LIBRARY
            NAMES ${component}
            HINTS "${FFMPEG_ROOT}" ENV FFMPEG_ROOT
            PATH_SUFFIXES lib lib64
        )
    endforeach()

    if(NOT FFMPEG_INCLUDE_DIR OR
       NOT FFMPEG_avformat_LIBRARY OR
       NOT FFMPEG_avcodec_LIBRARY OR
       NOT FFMPEG_avutil_LIBRARY OR
       NOT FFMPEG_swscale_LIBRARY)
        message(FATAL_ERROR
            "FFmpeg development files were not found. Install FFmpeg with "
            "libavformat, libavcodec, libavutil, and libswscale, or set "
            "FFMPEG_ROOT to its installation prefix."
        )
    endif()

    add_library(FFmpeg::FFmpeg INTERFACE IMPORTED)
    set_target_properties(FFmpeg::FFmpeg PROPERTIES
        INTERFACE_INCLUDE_DIRECTORIES "${FFMPEG_INCLUDE_DIR}"
        INTERFACE_LINK_LIBRARIES
            "${FFMPEG_avformat_LIBRARY};${FFMPEG_avcodec_LIBRARY};${FFMPEG_avutil_LIBRARY};${FFMPEG_swscale_LIBRARY}"
    )
    set(FFMPEG_TARGET FFmpeg::FFmpeg)
endif()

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
    ${FFMPEG_TARGET}
)

target_compile_features(QtFFmpegPlayer PRIVATE cxx_std_20)

set_target_properties(QtFFmpegPlayer PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)
