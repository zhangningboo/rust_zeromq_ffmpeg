cmake_minimum_required(VERSION 3.16)
project(cpp_ffmpeg)

# 设置 C++ 标准
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(libsophon REQUIRED)
include_directories(${LIBSOPHON_INCLUDE_DIRS})
link_directories(${LIBSOPHON_LIB_DIRS})
# add sophon-ffmpeg

set(FFMPEG_DIR $ENV{FFMPEG_HOME}/lib/cmake)
find_package(FFMPEG REQUIRED NO_DEFAULT_PATH)
include_directories(${FFMPEG_INCLUDE_DIRS})
link_directories(${FFMPEG_LIB_DIRS})

set(OpenCV_DIR $ENV{OpenCV_HOME}/lib/cmake/opencv4)
find_package(OpenCV REQUIRED)
include_directories(${OpenCV_INCLUDE_DIRS})

set(spdlog_DIR $ENV{spdlog_HOME}/lib/cmake/spdlog)
find_package(spdlog REQUIRED)
include_directories($ENV{spdlog_HOME}/include)

# 生成静态库（或 SHARED 动态库）
add_library(${PROJECT_NAME} STATIC src/rtsp.cpp)
# 头文件路径（供 Rust FFI 使用）
target_include_directories(${PROJECT_NAME} PUBLIC include)
target_link_directories(${PROJECT_NAME} PUBLIC
    ${LIBSOPHON_LIB_DIRS}
    ${FFMPEG_LIB_DIRS}
)
target_link_libraries(${PROJECT_NAME}
    ${FFMPEG_LIBS}
    ${OpenCV_LIBS}
    spdlog::spdlog 
    pthread
    stdc++
)
install(TARGETS ${PROJECT_NAME} DESTINATION .)

# 生成可执行文件
set(PROJECT_EXEC_NAME ${PROJECT_NAME}_bin)
add_executable(${PROJECT_EXEC_NAME} src/main.cpp src/rtsp.cpp)
target_include_directories(${PROJECT_EXEC_NAME} PUBLIC include)
target_link_directories(${PROJECT_EXEC_NAME} PUBLIC
    ${LIBSOPHON_LIB_DIRS}
    ${FFMPEG_LIB_DIRS}
)
target_link_libraries(${PROJECT_EXEC_NAME}
    ${OpenCV_LIBS}
    ${FFMPEG_LIBS}
    spdlog::spdlog
    pthread
    stdc++
)