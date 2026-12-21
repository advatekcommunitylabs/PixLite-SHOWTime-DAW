#pragma once

#include <array>
#include <string>
#include <string_view>

namespace pixlite::i18n {

enum class Key {
#define L(name, value) name,
#include "locales/en-US.inc"
#undef L
  count
};

enum class Script { latin, arabic, eastAsian };
using Catalogue = std::array<const char*, static_cast<size_t>(Key::count)>;

struct Language {
  const char* tag;
  const char* nativeName;
  const char* code;
  bool beta;
  Script script;
  Catalogue messages;

  bool rtl() const { return script == Script::arabic; }
  bool nativeText() const { return script != Script::latin; }
};

extern const std::array<Language, 14> languages;

constexpr int systemChoice = -1;
int preference(std::string_view tag);
int resolve(std::string tag);
const char* text(int locale, Key key);

} // namespace pixlite::i18n
