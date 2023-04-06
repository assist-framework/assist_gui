cmake_minimum_required(VERSION 3.5)
project(assist_gui)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_FLAGS -Wl,--no-as-needed)
add_compile_options(-Wall -Wextra -Wpedantic)
#set(CMAKE_BUILD_TYPE RelWithDebInfo)


find_package( Eigen3 REQUIRED )
include_directories(${EIGEN3_INCLUDE_DIR})

find_package(Threads REQUIRED)

include_directories(src/)

file(GLOB_RECURSE HEADER_FILES
    "src/*.h"
    "src/*.inl"
)

file(GLOB_RECURSE SOURCE_FILES
    "src/*.cpp"
    "src/*.c"
)

find_package(assist_core REQUIRED)
find_package(assist_glfw REQUIRED)
find_package(assist_imgui REQUIRED)
find_package(assist_node-editor REQUIRED)

add_executable(${PROJECT_NAME} ${SOURCE_FILES} ${HEADER_FILES})
target_link_libraries(${PROJECT_NAME}
                      assist_core
                      assist_glfw
                      assist_imgui
                      assist_node-editor
                      Threads::Threads
                      GL dl
                      )


set_target_properties(${PROJECT_NAME} PROPERTIES LINK_FLAGS "-Wl,-rpath,../lib")
