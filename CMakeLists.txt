cmake_minimum_required(VERSION 3.24)
project(PixLite-SHOWTime-DAW VERSION 0.5.3 LANGUAGES C CXX)
# iPlug2 and Audio Unit versions pack major, minor and patch into 16/8/8 bits.
if(PROJECT_VERSION_MAJOR GREATER 65535 OR PROJECT_VERSION_MINOR GREATER 255 OR PROJECT_VERSION_PATCH GREATER 255)
  message(FATAL_ERROR "Version exceeds the Audio Unit version format")
endif()
math(EXPR PIXLITE_VERSION_NUMBER "(${PROJECT_VERSION_MAJOR} << 16) | (${PROJECT_VERSION_MINOR} << 8) | ${PROJECT_VERSION_PATCH}")
math(EXPR PIXLITE_VERSION_HEX "${PIXLITE_VERSION_NUMBER}" OUTPUT_FORMAT HEXADECIMAL)
string(SUBSTRING "${PIXLITE_VERSION_HEX}" 2 -1 version_digits)
set(version_digits "00000000${version_digits}")
string(LENGTH "${version_digits}" version_length)
math(EXPR version_start "${version_length} - 8")
string(SUBSTRING "${version_digits}" ${version_start} 8 version_digits)
set(PIXLITE_VERSION_HEX "0x${version_digits}")
configure_file(plugins/shared/PluginVersion.h.in generated/PluginVersion.h @ONLY)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
option(PIXLITE_BUILD_PLUGIN "Build the iPlug2 plug-in formats" ${APPLE})
option(PIXLITE_BUILD_AU "Build the macOS AUv2 plug-in" ${APPLE})
option(PIXLITE_BUILD_VST3 "Build the VST3 plug-in" ON)
option(IPLUG_DEPLOY_PLUGINS "Install plug-ins during build" OFF)
if(MSVC)
  add_compile_options(/utf-8)
  # iPlug2 uses the static MSVC runtime for its plug-in bundles.
  set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

include(FetchContent)
set(JSON_BuildTests OFF CACHE INTERNAL "")
FetchContent_Declare(nlohmann_json
  URL https://codeload.github.com/nlohmann/json/tar.gz/refs/tags/v3.12.0
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
FetchContent_MakeAvailable(nlohmann_json)
find_package(Threads REQUIRED)

add_library(pixlite_core STATIC
  src/discovery/Adar.cpp
  src/automation/Automation.cpp
  src/playback/CueEngine.cpp
  src/api/Controller.cpp
  src/api/PlaybackCommands.cpp
  src/api/Requests.cpp
  src/api/StatisticsHttp.cpp
  src/localisation/Localisation.cpp
  src/localisation/EditorMessages.cpp)
set_target_properties(pixlite_core PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_include_directories(pixlite_core PUBLIC src)
target_link_libraries(pixlite_core PRIVATE nlohmann_json::nlohmann_json Threads::Threads)
if(WIN32)
  target_link_libraries(pixlite_core PRIVATE ws2_32 winhttp bcrypt)
else()
  find_package(CURL REQUIRED)
  target_link_libraries(pixlite_core PRIVATE CURL::libcurl)
  if(NOT APPLE)
    find_package(OpenSSL REQUIRED)
    target_link_libraries(pixlite_core PRIVATE OpenSSL::Crypto)
  endif()
endif()

include(CTest)
if(BUILD_TESTING)
  add_executable(pixlite_tests tests/TestMain.cpp
    tests/unit/AdarTests.cpp tests/unit/AutomationTests.cpp tests/unit/ColourTests.cpp
    tests/unit/EngineTests.cpp tests/unit/LocalisationTests.cpp tests/unit/StatisticsTests.cpp
    tests/integration/PhysicalControlTests.cpp)
  target_include_directories(pixlite_tests PRIVATE tests plugins/shared/controls)
  target_link_libraries(pixlite_tests PRIVATE pixlite_core nlohmann_json::nlohmann_json)
  foreach(suite IN ITEMS adar automation colour engine localisation statistics physicalControl)
    add_test(NAME pixlite_${suite} COMMAND pixlite_tests ${suite})
  endforeach()
endif()

if(PIXLITE_BUILD_PLUGIN)
  if(PIXLITE_BUILD_AU AND NOT APPLE)
    message(FATAL_ERROR "AUv2 requires macOS. Configure with PIXLITE_BUILD_AU=OFF on this platform.")
  endif()
  set(formats)
  if(PIXLITE_BUILD_AU)
    list(APPEND formats AU)
  endif()
  if(PIXLITE_BUILD_VST3)
    list(APPEND formats VST3)
  endif()
  if(NOT formats)
    message(FATAL_ERROR "Select AUv2, VST3, or set PIXLITE_BUILD_PLUGIN=OFF for core-only builds.")
  endif()
  if(NOT EXISTS "${IPLUG2_DIR}/iPlug2.cmake")
    message(FATAL_ERROR "Set IPLUG2_DIR to the prepared iPlug2 checkout described in README.md.")
  endif()
  include("${IPLUG2_DIR}/iPlug2.cmake")
  find_package(iPlug2 REQUIRED)
  if(APPLE)
    enable_language(OBJCXX)
    set(CMAKE_OBJCXX_STANDARD 17)
    set(CMAKE_OBJCXX_STANDARD_REQUIRED ON)
    set(PIXLITE_PLATFORM_SOURCE plugins/shared/editor/OperatorPassword.mm plugins/shared/editor/PlatformText.mm)
    set(PIXLITE_PLATFORM_LIB "-framework AppKit")
  elseif(WIN32)
    set(PIXLITE_PLATFORM_SOURCE plugins/shared/editor/OperatorPassword.cpp plugins/shared/editor/PlatformText.cpp)
    set(PIXLITE_PLATFORM_LIB credui gdi32)
  endif()
  if(BUILD_TESTING AND (APPLE OR WIN32))
    add_executable(pixlite_text_tests tests/integration/LocaleRendering.cpp ${PIXLITE_PLATFORM_SOURCE})
    target_include_directories(pixlite_text_tests PRIVATE plugins/shared/editor)
    target_link_libraries(pixlite_text_tests PRIVATE pixlite_core ${PIXLITE_PLATFORM_LIB})
    add_test(NAME pixlite_native_text COMMAND pixlite_text_tests)
  endif()
  set(PIXLITE_FONT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/assets/fonts")
  set(PIXLITE_COLOUR_LOGO "${CMAKE_CURRENT_SOURCE_DIR}/assets/branding/AdvatekColour.png")
  set(PIXLITE_LOGO "${CMAKE_CURRENT_SOURCE_DIR}/assets/branding/AdvatekWhiteOrange.png")
  include_directories(plugins/shared plugins/shared/editor "${CMAKE_CURRENT_BINARY_DIR}/generated")
  # Register both formats with the same product and bundle name.
  iplug_add_plugin(${PROJECT_NAME}
    SOURCES plugins/shared/PixLiteSHOWTimeDAWPlugin.cpp plugins/shared/PixLiteSHOWTimeDAWPlugin.h
      plugins/shared/editor/Editor.cpp plugins/shared/state/ProjectState.cpp
      plugins/shared/editor/EditorText.cpp plugins/shared/editor/EditorText.h
      ${PIXLITE_PLATFORM_SOURCE}
    RESOURCES "${PIXLITE_FONT_DIR}/Inter-Regular.ttf" "${PIXLITE_FONT_DIR}/Inter-SemiBold.ttf"
      "${PIXLITE_FONT_DIR}/Inter-OFL.txt" "${PIXLITE_LOGO}" "${PIXLITE_COLOUR_LOGO}"
    FORMATS ${formats}
    LINK pixlite_core ${PIXLITE_PLATFORM_LIB})
  if(APPLE)
    # iPlug2 derives Objective-C class prefixes from the hyphenated bundle name.
    # Keep all bundle IDs stable, but make the generated class token legal.
    foreach(format IN LISTS formats)
      string(TOLOWER "${format}" suffix)
      set(target "${PROJECT_NAME}-${suffix}")
      get_target_property(defs "${target}" COMPILE_DEFINITIONS)
      list(FILTER defs EXCLUDE REGEX "^OBJC_PREFIX=")
      set_property(TARGET "${target}" PROPERTY COMPILE_DEFINITIONS "${defs}" OBJC_PREFIX=vPixLiteSHOWTimeDAW)
    endforeach()
  endif()
  if(PIXLITE_BUILD_AU)
    add_subdirectory(plugins/au)
  endif()
  if(PIXLITE_BUILD_VST3)
    add_subdirectory(plugins/vst3)
  endif()
endif()
