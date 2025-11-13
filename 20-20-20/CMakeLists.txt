cmake_minimum_required(VERSION 3.10)
project(20-20-20)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 设置源文件编码为UTF-8（解决中文乱码问题）
if(MSVC)
    add_compile_options(/utf-8)
endif()

# 源文件（修正路径，指向src目录）
set(SOURCES
    src/main.cpp
    src/e_check.cpp
    src/timer_manager.cpp
    src/config_manager.cpp
    src/system_tray.cpp
)

# 创建可执行文件
add_executable(eye_protect ${SOURCES})

# 添加包含目录，使编译器能找到头文件
target_include_directories(eye_protect PRIVATE src)

# 链接库
target_link_libraries(eye_protect 
    runtimeobject.lib
    shell32.lib
    comctl32.lib
)

# Windows 子系统（避免显示控制台窗口）
set_target_properties(eye_protect PROPERTIES
    WIN32_EXECUTABLE TRUE
)