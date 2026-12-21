if(NOT TARGET PixLite-SHOWTime-DAW-vst3)
  message(FATAL_ERROR "VST3 target missing. Prepare the VST3 SDK in IPLUG2_DIR.")
endif()

configure_file(resources/PixLite-SHOWTime-DAW-VST3-Info.plist.in PixLite-SHOWTime-DAW-VST3-Info.plist @ONLY)

target_sources(PixLite-SHOWTime-DAW-vst3 PRIVATE PixLiteSHOWTimeDAWVST3.cpp config.h)
target_include_directories(PixLite-SHOWTime-DAW-vst3 PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")

if(APPLE)
  set_target_properties(PixLite-SHOWTime-DAW-vst3 PROPERTIES
    MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_BINARY_DIR}/PixLite-SHOWTime-DAW-VST3-Info.plist")
elseif(WIN32)
  configure_file(resources/PixLite-SHOWTime-DAW.rc.in PixLite-SHOWTime-DAW.rc @ONLY)
  target_sources(PixLite-SHOWTime-DAW-vst3 PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/PixLite-SHOWTime-DAW.rc")
endif()
