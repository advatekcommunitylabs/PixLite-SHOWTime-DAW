#include "OperatorPassword.h"
#include "localisation/Localisation.h"
using namespace pixlite::i18n;
#include <windows.h>
#include <wincred.h>

std::optional<std::string> promptOperatorPassword(int locale) {
  CREDUI_INFOW info{};
  info.cbSize = sizeof(info);
  info.hwndParent = GetActiveWindow();
  info.pszCaptionText = L"PixLite Mk3";
  wchar_t message[512]{};
  MultiByteToWideChar(CP_UTF8, 0, text(locale, Key::password), -1, message, ARRAYSIZE(message));
  info.pszMessageText = message;
  wchar_t user[CREDUI_MAX_USERNAME_LENGTH + 1] = L"oper";
  wchar_t password[CREDUI_MAX_PASSWORD_LENGTH + 1]{};
  BOOL save = FALSE;
  const auto result = CredUIPromptForCredentialsW(&info, L"PixLite-SHOWTime-DAW",
      nullptr, 0, user, ARRAYSIZE(user), password, ARRAYSIZE(password), &save,
      CREDUI_FLAGS_GENERIC_CREDENTIALS | CREDUI_FLAGS_DO_NOT_PERSIST |
      CREDUI_FLAGS_ALWAYS_SHOW_UI | CREDUI_FLAGS_KEEP_USERNAME);
  std::optional<std::string> value;
  if (result == NO_ERROR) {
    const int length = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, password, -1,
                                           nullptr, 0, nullptr, nullptr);
    if (length > 1) {
      std::string converted(static_cast<std::size_t>(length), '\0');
      if (WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, password, -1,
                              converted.data(), length, nullptr, nullptr) == length) {
        converted.resize(static_cast<std::size_t>(length - 1));
        value = std::move(converted);
      }
    }
  }
  SecureZeroMemory(password, sizeof(password));
  return value;
}
