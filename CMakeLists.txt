cmake_minimum_required(VERSION 3.16)

project(video2slides LANGUAGES C)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

find_package(PkgConfig REQUIRED)

# Find all required GStreamer components
pkg_check_modules(GSTREAMER REQUIRED IMPORTED_TARGET gstreamer-1.0>=1.20)
pkg_check_modules(GSTREAMER_APP REQUIRED IMPORTED_TARGET gstreamer-app-1.0)
pkg_check_modules(GSTREAMER_VIDEO REQUIRED IMPORTED_TARGET gstreamer-video-1.0)
pkg_check_modules(GSTREAMER_AUDIO REQUIRED IMPORTED_TARGET gstreamer-audio-1.0)
pkg_check_modules(GSTREAMER_PBUTILS REQUIRED IMPORTED_TARGET gstreamer-pbutils-1.0)
# Libav for broad codec support (H.264, H.265, MPEG, etc.)
pkg_check_modules(GSTREAMER_LIBAV IMPORTED_TARGET gstreamer-libav-1.0)

add_executable(video2slides
    src/main.c)

target_link_libraries(video2slides PRIVATE
    PkgConfig::GSTREAMER
    PkgConfig::GSTREAMER_APP
    PkgConfig::GSTREAMER_VIDEO
    PkgConfig::GSTREAMER_AUDIO
    PkgConfig::GSTREAMER_PBUTILS
)

# Link libav if found (optional but recommended for broad codec support)
if(GSTREAMER_LIBAV_FOUND)
    target_link_libraries(video2slides PRIVATE PkgConfig::GSTREAMER_LIBAV)
    target_compile_definitions(video2slides PRIVATE HAVE_GST_LIBAV)
endif()

include(GNUInstallDirs)
install(TARGETS video2slides
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
