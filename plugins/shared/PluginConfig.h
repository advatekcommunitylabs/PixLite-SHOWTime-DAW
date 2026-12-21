#pragma once
#define PLUG_NAME "PixLite Mk3"
#define PLUG_MFR "Advatek Community Labs"
#include "PluginVersion.h"
#define PLUG_UNIQUE_ID 'PsTD'
#define PLUG_MFR_ID 'AdLb'
#define PLUG_URL_STR "https://www.advateklighting.com/advatek-community-labs"
#define PLUG_EMAIL_STR "support@advateklighting.com"
#define PLUG_COPYRIGHT_STR "Copyright 2026 Advatek Community Labs"
#define PLUG_CLASS_NAME PixLiteSHOWTimeDAW
// Keep the existing host bundle identity when the display name changes.
#define BUNDLE_NAME "PixLite-SHOWTime-DAW"
#define BUNDLE_MFR "advatekcommunitylabs"
#define BUNDLE_DOMAIN "com"
#define SHARED_RESOURCES_SUBPATH BUNDLE_NAME
#define PLUG_CHANNEL_IO "1-1 2-2"
#define PLUG_LATENCY 0
#define PLUG_TYPE 0
#if defined(VST3_API)
#define PLUG_DOES_MIDI_IN 1
#else
// Preserve the existing AU effect identity.
#define PLUG_DOES_MIDI_IN 0
#endif
#define PLUG_DOES_MIDI_OUT 0
#define PLUG_DOES_MPE 0
#define PLUG_DOES_STATE_CHUNKS 1
#define PLUG_HAS_UI 1
#define PLUG_WIDTH 640
#define PLUG_HEIGHT 440
#define PLUG_FPS 30
#define PLUG_SHARED_RESOURCES 0
#define PLUG_HOST_RESIZE 0
