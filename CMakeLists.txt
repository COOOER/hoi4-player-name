cmake_minimum_required(VERSION 3.20)
project(hoi4_player_name LANGUAGES C)

if(NOT CMAKE_SYSTEM_NAME STREQUAL "Windows")
    message(FATAL_ERROR "hoi4_player_name must be built for Windows")
endif()

if(CMAKE_SIZEOF_VOID_P EQUAL 8 OR
   CMAKE_C_COMPILER_TARGET MATCHES "^(x86_64|amd64)" OR
   CMAKE_SYSTEM_PROCESSOR MATCHES "^(AMD64|amd64|x86_64)$")
    # 64 位目标，继续。
else()
    message(FATAL_ERROR "hoi4_player_name requires a 64-bit toolchain")
endif()

add_library(hoi4_player_name SHARED src/hoi4_player_name.c)

set_target_properties(hoi4_player_name PROPERTIES
    PREFIX ""
    OUTPUT_NAME "hoi4_player_name"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/plugins"
)

target_link_libraries(hoi4_player_name PRIVATE kernel32)
if(MSVC)
    # 无 CRT：关闭栈检查，并按 UTF-8 读取中文状态字符串。
    target_compile_options(hoi4_player_name PRIVATE "/GS-" "/utf-8")
    target_link_options(hoi4_player_name PRIVATE "/ENTRY:DllMainCRTStartup" "/NODEFAULTLIB")
else()
    # Zig/Clang 交叉编译：只链接 kernel32，避免隐式引入 CRT。
    set(CMAKE_C_STANDARD_LIBRARIES "" CACHE STRING "" FORCE)
    target_compile_options(hoi4_player_name PRIVATE "-fno-builtin" "-fno-stack-protector")
    target_link_options(hoi4_player_name PRIVATE "-nostdlib" "-Wl,--entry,DllMainCRTStartup")
endif()

install(TARGETS hoi4_player_name RUNTIME DESTINATION plugins)
