cmake_minimum_required(VERSION 3.8)

project(MugShot)

# Find openFrameworks
find_package(openFrameworks REQUIRED)

# Add openFrameworks includes and libraries
add_subdirectory(${OF_PATH}/libs/openFrameworksCompiled/project/cmake/)

# Add project source files
file(GLOB_RECURSE PROJECT_SOURCES
    "src/*.cpp"
    "src/*.h"
)

# Add project includes
include_directories(src)

# Create executable
add_executable(${PROJECT_NAME} ${PROJECT_SOURCES})

# Link openFrameworks libraries
target_link_libraries(${PROJECT_NAME} ${OF_LIBS})

# Find OpenCV
find_package(OpenCV REQUIRED)

# Link OpenCV libraries
target_link_libraries(${PROJECT_NAME} ${OpenCV_LIBS})

# Copy resources (like Haar cascade XML) to the build directory
file(COPY resources/haarcascade_frontalface_default.xml DESTINATION ${CMAKE_BINARY_DIR})
