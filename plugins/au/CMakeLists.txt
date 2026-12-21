if(NOT TARGET PixLite-SHOWTime-DAW-au)
  message(FATAL_ERROR "iPlug2 did not create the macOS AUv2 target.")
endif()

configure_file(resources/PixLite-SHOWTime-DAW-AU-Info.plist.in PixLite-SHOWTime-DAW-AU-Info.plist @ONLY)

target_sources(PixLite-SHOWTime-DAW-au PRIVATE PixLiteSHOWTimeDAWAU.cpp config.h)
target_include_directories(PixLite-SHOWTime-DAW-au PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
set_target_properties(PixLite-SHOWTime-DAW-au PROPERTIES
  MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_BINARY_DIR}/PixLite-SHOWTime-DAW-AU-Info.plist")
