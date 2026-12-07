cmake_minimum_required(VERSION 3.16)
project(SDCppPainter LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# Default to Vulkan backend as specified in agent.md
option(ENABLE_VULKAN "Enable Vulkan GPU backend for stable-diffusion.cpp" ON)

if(ENABLE_VULKAN)
    set(SD_VULKAN ON CACHE BOOL "Enable Vulkan backend" FORCE)
    set(GGML_VULKAN ON CACHE BOOL "Enable Vulkan backend in ggml" FORCE)
    add_compile_definitions(SD_ENABLE_VULKAN)
endif()

# Build stable-diffusion as static library without standalone CLI/server examples
set(SD_BUILD_EXAMPLES OFF CACHE BOOL "Disable examples in sd.cpp" FORCE)
set(SD_BUILD_SHARED_LIBS OFF CACHE BOOL "Build static library" FORCE)

add_subdirectory(third_party/stable-diffusion.cpp)

# Find Qt6 or fallback to Qt5
find_package(Qt6 COMPONENTS Widgets Core Gui QUIET)
if(Qt6_FOUND)
    message(STATUS "Found Qt6: version ${Qt6_VERSION}")
    set(QT_LIBRARIES Qt6::Widgets Qt6::Core Qt6::Gui)
else()
    find_package(Qt5 COMPONENTS Widgets Core Gui REQUIRED)
    message(STATUS "Found Qt5: version ${Qt5_VERSION}")
    set(QT_LIBRARIES Qt5::Widgets Qt5::Core Qt5::Gui)
endif()

set(SOURCES
    src/main.cpp
    src/backend/AppConfig.cpp
    src/backend/LoraLoader.cpp
    src/backend/SDBackend.cpp
    src/backend/SDWorkerThread.cpp
    src/backend/PNGInfoReader.cpp
    src/ui/MainWindow.cpp
    src/ui/Txt2ImgView.cpp
    src/ui/Img2ImgView.cpp
    src/ui/InfoTab.cpp
    src/ui/ExtraTab.cpp
    src/ui/LoraWidget.cpp
    src/ui/LoraOverviewDialog.cpp
    src/ui/SettingsDialog.cpp
    src/ui/ControlNetWidget.cpp
    src/ui/ADetailerWidget.cpp
    src/ui/HiresFixWidget.cpp
    src/ui/ImageGalleryWidget.cpp
)

set(HEADERS
    src/backend/AppConfig.h
    src/backend/LoraLoader.h
    src/backend/SDTypes.h
    src/backend/SDBackend.h
    src/backend/SDWorkerThread.h
    src/backend/PNGInfoReader.h
    src/ui/MainWindow.h
    src/ui/Txt2ImgView.h
    src/ui/Img2ImgView.h
    src/ui/InfoTab.h
    src/ui/ExtraTab.h
    src/ui/LoraWidget.h
    src/ui/LoraOverviewDialog.h
    src/ui/SettingsDialog.h
    src/ui/ControlNetWidget.h
    src/ui/ADetailerWidget.h
    src/ui/HiresFixWidget.h
    src/ui/ImageGalleryWidget.h
)

add_executable(SDCppPainter ${SOURCES} ${HEADERS})

target_include_directories(SDCppPainter PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/stable-diffusion.cpp/include
)

target_compile_definitions(SDCppPainter PRIVATE
    $<$<CONFIG:Debug>:SD_BUILD_DEBUG>
)

target_link_libraries(SDCppPainter PRIVATE
    ${QT_LIBRARIES}
    stable-diffusion
    pthread
)
