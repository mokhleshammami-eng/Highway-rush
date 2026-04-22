cmake_minimum_required(VERSION 3.22)
project(Game C)

set(CMAKE_C_STANDARD 11)

# Set paths to SDL2
set(SDL2_INCLUDE_DIR "D:/mokhles/download/SDL2-devel-2.30.9-mingw/SDL2-2.30.9/x86_64-w64-mingw32/include/SDL2")
set(SDL2_LIB_DIR "D:/mokhles/download/SDL2-devel-2.30.9-mingw/SDL2-2.30.9/x86_64-w64-mingw32/lib")
set(SDL2_BIN_DIR "D:/mokhles/download/SDL2-devel-2.30.9-mingw/SDL2-2.30.9/x86_64-w64-mingw32/bin")

# Set paths to SDL2_image library
set(SDL2_IMAGE_INCLUDE_DIR "D:/mokhles/download/SDL2_image-devel-2.8.2-mingw/SDL2_image-2.8.2/x86_64-w64-mingw32/include/SDL2")
set(SDL2_IMAGE_LIB_DIR "D:/mokhles/download/SDL2_image-devel-2.8.2-mingw/SDL2_image-2.8.2/x86_64-w64-mingw32/lib")
set(SDL2_IMAGE_BIN_DIR "D:/mokhles/download/SDL2_image-devel-2.8.2-mingw/SDL2_image-2.8.2/x86_64-w64-mingw32/bin")

# Set paths to SDL2_ttf library
set(SDL2_TTF_INCLUDE_DIR "D:/mokhles/download/SDL2_ttf-devel-2.22.0-mingw/SDL2_ttf-2.22.0/x86_64-w64-mingw32/include/SDL2")
set(SDL2_TTF_LIB_DIR "D:/mokhles/download/SDL2_ttf-devel-2.22.0-mingw/SDL2_ttf-2.22.0/x86_64-w64-mingw32/lib")
set(SDL2_TTF_BIN_DIR "D:/mokhles/download/SDL2_ttf-devel-2.22.0-mingw/SDL2_ttf-2.22.0/x86_64-w64-mingw32/bin")

# Set paths to SDL2_mixer library
set(SDL2_MIXER_INCLUDE_DIR "D:/mokhles/download/SDL2_mixer-devel-2.8.0-mingw/SDL2_mixer-2.8.0/x86_64-w64-mingw32/include/SDL2")
set(SDL2_MIXER_LIB_DIR "D:/mokhles/download/SDL2_mixer-devel-2.8.0-mingw/SDL2_mixer-2.8.0/x86_64-w64-mingw32/lib")
set(SDL2_MIXER_BIN_DIR "D:/mokhles/download/SDL2_mixer-devel-2.8.0-mingw/SDL2_mixer-2.8.0/x86_64-w64-mingw32/bin")

# Include directories for SDL2, SDL2_image, SDL2_ttf, SDL2_mixer
include_directories(${SDL2_INCLUDE_DIR})
include_directories(${SDL2_IMAGE_INCLUDE_DIR})
include_directories(${SDL2_TTF_INCLUDE_DIR})
include_directories(${SDL2_MIXER_INCLUDE_DIR})

# Link directories for SDL2, SDL2_image, SDL2_ttf, SDL2_mixer
link_directories(${SDL2_LIB_DIR})
link_directories(${SDL2_IMAGE_LIB_DIR})
link_directories(${SDL2_TTF_LIB_DIR})
link_directories(${SDL2_MIXER_LIB_DIR})

# Add the executable
add_executable(Game main.c)

# Link SDL2, SDL2_image, SDL2_ttf, and SDL2_mixer libraries
target_link_libraries(Game -lmingw32 -lSDL2main -lSDL2)
target_link_libraries(Game SDL2_image SDL2_ttf SDL2_mixer)

# Copy DLLs to build directory after build
add_custom_command(TARGET Game POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${SDL2_BIN_DIR}/SDL2.dll"
        "${SDL2_IMAGE_BIN_DIR}/SDL2_image.dll"
        "${SDL2_TTF_BIN_DIR}/SDL2_ttf.dll"
        "${SDL2_MIXER_BIN_DIR}/SDL2_mixer.dll"
        $<TARGET_FILE_DIR:Game>
        COMMENT "Copying SDL2 DLLs to build directory..."
)

# ============ NEW: Copy assets folder to build directory (only if it exists) ============
if(EXISTS ${CMAKE_SOURCE_DIR}/assets)
    add_custom_command(TARGET Game POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${CMAKE_SOURCE_DIR}/assets
            $<TARGET_FILE_DIR:Game>/assets
            COMMENT "Copying assets to build directory..."
    )
    message(STATUS "Assets folder found - will be copied on build")
else()
    message(WARNING "Assets folder not found at ${CMAKE_SOURCE_DIR}/assets")
endif()

# Optional: Copy player car texture if it's in root directory
if(EXISTS ${CMAKE_SOURCE_DIR}/player_car.png)
    add_custom_command(TARGET Game POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
            ${CMAKE_SOURCE_DIR}/player_car.png
            $<TARGET_FILE_DIR:Game>/player_car.png
            COMMENT "Copying player car texture..."
    )
endif()