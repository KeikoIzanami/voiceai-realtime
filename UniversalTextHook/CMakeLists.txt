cmake_minimum_required(VERSION 3.20)
project(UniversalTextHook LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(
    minhook
    GIT_REPOSITORY https://github.com/TsudaKageyu/minhook.git
    GIT_TAG        master
)
FetchContent_MakeAvailable(minhook)

add_library(UniversalTextHook SHARED
    src/dllmain.cpp
    src/hook_manager.cpp
    src/text_filter.cpp
    src/text_output.cpp
    src/engine_detect.cpp
    src/hooks/gdi_hooks.cpp
    src/hooks/dwrite_hooks.cpp
)

target_include_directories(UniversalTextHook PRIVATE src)
target_link_libraries(UniversalTextHook PRIVATE minhook dwrite)

add_executable(TextHookInjector injector/inject.cpp)
