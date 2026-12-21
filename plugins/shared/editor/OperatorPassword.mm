#include "OperatorPassword.h"
#include "localisation/Localisation.h"
using namespace pixlite::i18n;
#import <AppKit/AppKit.h>

std::optional<std::string> promptOperatorPassword(int locale) {
  @autoreleasepool {
    NSAlert* alert = [NSAlert new];
    alert.messageText = @"PixLite Mk3";
    alert.informativeText = [NSString stringWithUTF8String:text(locale, Key::password)];
    [alert addButtonWithTitle:[NSString stringWithUTF8String:text(locale, Key::connect)]];
    [alert addButtonWithTitle:[NSString stringWithUTF8String:text(locale, Key::cancel)]];
    NSSecureTextField* field = [[NSSecureTextField alloc] initWithFrame:NSMakeRect(0, 0, 300, 24)];
    alert.accessoryView = field;
    [alert.window setInitialFirstResponder:field];
    std::optional<std::string> password;
    if ([alert runModal] == NSAlertFirstButtonReturn && field.stringValue.length > 0) {
      if (const char* value = field.stringValue.UTF8String) password = value;
    }
    field.stringValue = @"";
#if !__has_feature(objc_arc)
    [field release];
    [alert release];
#endif
    return password;
  }
}
