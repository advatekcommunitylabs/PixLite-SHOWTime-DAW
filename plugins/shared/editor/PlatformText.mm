#include "PlatformText.h"
#include "OutputMotion.h"
#import <AppKit/AppKit.h>
#include <cmath>

bool pixlite::editor::motionAllowed() {
  @autoreleasepool {
    return !NSWorkspace.sharedWorkspace.accessibilityDisplayShouldReduceMotion;
  }
}

namespace pixlite::i18n {
std::string systemTag() {
  @autoreleasepool {
    const char* name = NSLocale.preferredLanguages.firstObject.UTF8String;
    return name ? name : "";
  }
}

GlyphRun shape(const std::string& utf8, const std::string& tag, int pixels, bool bold) {
  @autoreleasepool {
    NSString* str = [NSString stringWithUTF8String:utf8.c_str()];
    if (!str.length) return {};
    NSFont* font = [NSFont systemFontOfSize:pixels weight:bold ? NSFontWeightSemibold : NSFontWeightRegular];
    NSMutableParagraphStyle* style = [[NSMutableParagraphStyle alloc] init];
    style.baseWritingDirection = tag == "ar" ? NSWritingDirectionRightToLeft : NSWritingDirectionLeftToRight;
    style.lineBreakMode = NSLineBreakByTruncatingTail;
    NSDictionary* attrs = @{NSFontAttributeName:font, NSForegroundColorAttributeName:NSColor.whiteColor,
        NSParagraphStyleAttributeName:style, @"NSLanguage":[NSString stringWithUTF8String:tag.c_str()]};
    const auto bounds = [str sizeWithAttributes:attrs];
    GlyphRun run;
    run.width = MIN(4096, static_cast<int>(std::ceil(bounds.width)) + 6);
    run.height = static_cast<int>(std::ceil(bounds.height)) + 4;
    run.pixels.resize(run.width * run.height * 4);
    unsigned char* planes[5] = {run.pixels.data()};
    NSBitmapImageRep* bitmap = [[NSBitmapImageRep alloc] initWithBitmapDataPlanes:planes
        pixelsWide:run.width pixelsHigh:run.height bitsPerSample:8 samplesPerPixel:4 hasAlpha:YES
        isPlanar:NO colorSpaceName:NSDeviceRGBColorSpace bytesPerRow:run.width * 4 bitsPerPixel:32];
    [NSGraphicsContext saveGraphicsState];
    [NSGraphicsContext setCurrentContext:[NSGraphicsContext graphicsContextWithBitmapImageRep:bitmap]];
    [str drawInRect:NSMakeRect(3, 2, run.width-6, run.height-4) withAttributes:attrs];
    [NSGraphicsContext restoreGraphicsState];
    for (size_t i = 0; i < run.pixels.size(); i += 4)
      run.pixels[i] = run.pixels[i+1] = run.pixels[i+2] = 255;
#if !__has_feature(objc_arc)
    [bitmap release];
    [style release];
#endif
    return run;
  }
}
}
