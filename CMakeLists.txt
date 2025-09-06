# Set the minimum required version of CMake. 3.10 is a safe, modern choice.
cmake_minimum_required(VERSION 3.10)

# Define the name of your project. This will be the name of your final executable.
project(MugShot)

#========================================================================
# FIND LIBRARIES & ADDONS
#========================================================================

# Find the openFrameworks library package.
# The 'REQUIRED' keyword will cause CMake to stop with an error if it's not found.
find_package(openFrameworks REQUIRED)

# Add the openFrameworks project generator. This is a standard OF step.
add_subdirectory(${OF_PATH}/libs/openFrameworksCompiled/project/cmake/)

# Add the ofxdlib addon, which you should have in your `addons` folder.
# This addon is configured to automatically find the main dlib library and
# include its headers and libraries in the build process.
add_subdirectory(${OF_PATH}/addons/ofxdlib/src)

#========================================================================
# DEFINE PROJECT SOURCE FILES
#========================================================================

# Use GLOB_RECURSE to automatically find all .cpp and .h files within the 'src'
# directory and add them to a variable called PROJECT_SOURCES.
# This means you don't have to manually list every new file you create.
file(GLOB_RECURSE PROJECT_SOURCES
    "src/*.cpp"
    "src/*.h"
)

# Add the 'src' directory to the list of include paths.
# This allows you to use #include "ofApp.h" instead of #include "src/ofApp.h".
include_directories(src)

#========================================================================
# CREATE EXECUTABLE & LINK LIBRARIES
#========================================================================

# Create the final executable file using the project name and the source files we found.
add_executable(${PROJECT_NAME} ${PROJECT_SOURCES})

# Link the necessary openFrameworks and dlib libraries to your executable.
# The ${OF_LIBS} variable conveniently contains everything needed by both
# openFrameworks and any included addons (like ofxdlib).
target_link_libraries(${PROJECT_NAME} PRIVATE ${OF_LIBS})

#========================================================================
# COPY RUNTIME ASSETS
#========================================================================

# This is the crucial step for your dlib models.
# It copies the specified files from your project's 'resources' folder into
# the 'bin/data' directory where your application expects to find them.
# This command runs automatically every time you build.

# First, ensure you have this folder structure:
# YourProject/
# ├── resources/
# │   ├── dlib_face_recognition_resnet_model_v1.dat
# │   └── shape_predictor_68_face_landmarks.dat
# └── src/
#     └── ...

file(COPY
    resources/dlib_face_recognition_resnet_model_v1.dat
    resources/shape_predictor_68_face_landmarks.dat
    DESTINATION ${CMAKE_BINARY_DIR}/data
)

# CMAKE_BINARY_DIR is a special variable that points to your output 'bin' folder.
