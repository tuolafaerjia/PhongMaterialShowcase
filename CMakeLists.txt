cmake_minimum_required(VERSION 3.10)
project(PhongMaterialShowcase LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Choose the type of build (Debug or Release)" FORCE)
endif()

set(CMAKE_MODULE_PATH ${CMAKE_MODULE_PATH} "${CMAKE_SOURCE_DIR}/cmake/modules/")

# 依赖
find_package(GLM REQUIRED)
find_package(GLFW3 REQUIRED)

link_directories(${CMAKE_SOURCE_DIR}/lib)
include_directories(${CMAKE_SOURCE_DIR}/includes)
include_directories(${CMAKE_SOURCE_DIR})

# filesystem.h 需要一个由 CMake 生成的 root_directory.h
configure_file(${CMAKE_SOURCE_DIR}/configuration/root_directory.h.in
               ${CMAKE_BINARY_DIR}/configuration/root_directory.h)
include_directories(${CMAKE_BINARY_DIR}/configuration)

# 第三方库
add_library(GLAD src/glad.c)
add_library(STB_IMAGE src/stb_image.cpp)

set(IMGUI_DIR ${CMAKE_SOURCE_DIR}/imgui)
add_library(IMGUI STATIC
    ${IMGUI_DIR}/imgui.cpp
    ${IMGUI_DIR}/imgui_demo.cpp
    ${IMGUI_DIR}/imgui_draw.cpp
    ${IMGUI_DIR}/imgui_tables.cpp
    ${IMGUI_DIR}/imgui_widgets.cpp
    ${IMGUI_DIR}/backends/imgui_impl_glfw.cpp
    ${IMGUI_DIR}/backends/imgui_impl_opengl3.cpp
)
target_include_directories(IMGUI PUBLIC ${IMGUI_DIR})
if(WIN32)
    target_compile_definitions(IMGUI PRIVATE GLFW_EXPOSE_NATIVE_WGL)
endif()

# 主程序
add_executable(${PROJECT_NAME} src/main.cpp)
target_link_libraries(${PROJECT_NAME} GLAD STB_IMAGE IMGUI glfw3 opengl32)

if(MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE /utf-8 /MP)
    target_link_options(${PROJECT_NAME} PUBLIC /ignore:4099)
    configure_file(${CMAKE_SOURCE_DIR}/configuration/visualstudio.vcxproj.user.in
                   ${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}.vcxproj.user @ONLY)
endif()

set_target_properties(${PROJECT_NAME} PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/bin")

# 把着色器和资源拷到可执行文件旁边
add_custom_command(TARGET ${PROJECT_NAME} PRE_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_SOURCE_DIR}/src/shaders $<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders)
add_custom_command(TARGET ${PROJECT_NAME} PRE_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_SOURCE_DIR}/resources $<TARGET_FILE_DIR:${PROJECT_NAME}>/resources)
