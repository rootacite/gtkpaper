cmake_minimum_required(VERSION 3.28.1)
project(gtkpaper)

set(CMAKE_CXX_STANDARD 23)

find_package(PkgConfig REQUIRED)

pkg_check_modules(GTK4 REQUIRED gtkmm-4.0)
include_directories(${GTK4_INCLUDE_DIRS})
link_directories(${GTK4_LIBRARY_DIRS})
add_definitions(${GTK4_CFLAGS_OTHER})

pkg_check_modules(FF_UTL REQUIRED libavutil)
include_directories(${FF_UTL_INCLUDE_DIRS})
link_directories(${FF_UTL_LIBRARY_DIRS})
add_definitions(${FF_UTL_CFLAGS_OTHER})

pkg_check_modules(FF_AVF REQUIRED libavformat)
include_directories(${FF_AVF_INCLUDE_DIRS})
link_directories(${FF_AVF_LIBRARY_DIRS})
add_definitions(${FF_AVF_CFLAGS_OTHER})

pkg_check_modules(FF_AVC REQUIRED libavcodec)
include_directories(${FF_AVC_INCLUDE_DIRS})
link_directories(${FF_AVC_LIBRARY_DIRS})
add_definitions(${FF_AVC_CFLAGS_OTHER})

pkg_check_modules(FF_AVS REQUIRED libswscale)
include_directories(${FF_AVS_INCLUDE_DIRS})
link_directories(${FF_AVS_LIBRARY_DIRS})
add_definitions(${FF_AVS_CFLAGS_OTHER})

pkg_check_modules(FF_AVSR REQUIRED libswresample)
include_directories(${FF_AVSR_INCLUDE_DIRS})
link_directories(${FF_AVSR_LIBRARY_DIRS})
add_definitions(${FF_AVSR_CFLAGS_OTHER})

pkg_check_modules(EPOXY REQUIRED epoxy)
include_directories(${EPOXY_INCLUDE_DIRS})
link_directories(${EPOXY_LIBRARY_DIRS})
add_definitions(${EPOXY_CFLAGS_OTHER})

pkg_check_modules(PORTAUDIO REQUIRED portaudiocpp)
include_directories(${PORTAUDIO_INCLUDE_DIRS})
link_directories(${PORTAUDIO_LIBRARY_DIRS})
add_definitions(${PORTAUDIO_CFLAGS_OTHER})

pkg_check_modules(GLEW REQUIRED glew)
include_directories(${GLEW_INCLUDE_DIRS})
link_directories(${GLEW_LIBRARY_DIRS})
add_definitions(${GLEW_CFLAGS_OTHER})

pkg_check_modules(LAYER_SHELL REQUIRED gtk4-layer-shell-0)
include_directories(
        ${LAYER_SHELL_INCLUDE_DIRS}
)
add_compile_options(
        ${LAYER_SHELL_CFLAGS_OTHER}
)

add_executable(gtkpaper main.cpp MainWindow.cpp media/av_video.cpp)
target_link_libraries(gtkpaper ${GTK4_LIBRARIES} ${EPOXY_LIBRARIES} ${FF_AVF_LIBRARIES} ${GLEW_LIBRARIES}
        ${LAYER_SHELL_LIBRARIES} ${FF_AVC_LIBRARIES} ${FF_UTL_LIBRARIES} ${FF_AVS_LIBRARIES} ${FF_AVSR_LIBRARIES} ${PORTAUDIO_LIBRARIES})
target_compile_options(gtkpaper PRIVATE ${LAYER_SHELL_CFLAGS_OTHER})