cmake_minimum_required(VERSION 3.20)
project(PersonOutliner VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ---- Dependencies ----
# 修复 protobuf 版本兼容性问题
find_package(protobuf CONFIG REQUIRED)
find_package(OpenCV REQUIRED COMPONENTS core imgproc dnn imgcodecs)
message(STATUS "OpenCV: ${OpenCV_VERSION}")

find_package(glfw3 REQUIRED)
message(STATUS "GLFW: ${glfw3_VERSION}")

find_package(imgui REQUIRED)
message(STATUS "ImGui: ${imgui_VERSION}")

find_package(nlohmann_json REQUIRED)
message(STATUS "nlohmann/json: ${nlohmann_json_VERSION}")

# ---- Source files ----
file(GLOB_RECURSE SOURCES
    src/*.cpp
    src/*.h
)

# ---- Executable ----
add_executable(${PROJECT_NAME} ${SOURCES})

target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_SOURCE_DIR}/src
)

target_link_libraries(${PROJECT_NAME} PRIVATE
    ${OpenCV_LIBS}
    glfw
    imgui::imgui
    nlohmann_json::nlohmann_json
)

# ---- OpenGL (Windows: opengl32; Linux: GL) ----
if(WIN32)
    target_link_libraries(${PROJECT_NAME} PRIVATE opengl32)
    target_compile_definitions(${PROJECT_NAME} PRIVATE
        UNICODE _UNICODE
        NOMINMAX
    )
else()
    find_package(OpenGL REQUIRED)
    target_link_libraries(${PROJECT_NAME} PRIVATE OpenGL::GL)
endif()

# ---- Compiler warnings ----
if(MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE /W4 /utf-8 /Zc:char8_t-)
else()
    target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra -Wpedantic)
endif()

# ---- Copy runtime resources ----
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory
        "$<TARGET_FILE_DIR:${PROJECT_NAME}>/models"
    COMMAND ${CMAKE_COMMAND} -E make_directory
        "$<TARGET_FILE_DIR:${PROJECT_NAME}>/training_data/original"
    COMMAND ${CMAKE_COMMAND} -E make_directory
        "$<TARGET_FILE_DIR:${PROJECT_NAME}>/training_data/masks"
    COMMAND ${CMAKE_COMMAND} -E make_directory
        "$<TARGET_FILE_DIR:${PROJECT_NAME}>/resources/fonts"
    COMMAND ${CMAKE_COMMAND} -E make_directory
        "$<TARGET_FILE_DIR:${PROJECT_NAME}>/勾选人物导出"
    COMMENT "Creating runtime directories..."
)
