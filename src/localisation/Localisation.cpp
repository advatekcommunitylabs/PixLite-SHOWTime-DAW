#include "localisation/Localisation.h"

#include <initializer_list>

namespace pixlite::i18n {
namespace {
struct Entry { Key key; const char* value; };
// Index by key, so translating or reordering a line cannot move a message
// to a different control. Invalid catalogues fail during constant evaluation.
constexpr Catalogue catalogue(std::initializer_list<Entry> entries) {
  Catalogue result{};
  if (entries.size() != result.size()) throw "Incomplete translation";
  for (auto entry : entries) {
    auto& slot = result[static_cast<size_t>(entry.key)];
    if (slot || !*entry.value) throw "Duplicate or empty translation";
    slot = entry.value;
  }
  return result;
}
} // namespace

// Public ToolBox order. The review flag and messages stay together.
#define L(name, value) {Key::name, u8##value},
constexpr std::array<Language, 14> catalogues{{
  {"en-US", "English", "EN", false, Script::latin, catalogue({
#include "locales/en-US.inc"
  })},
  {"es-ES", "Español", "ES", true, Script::latin, catalogue({
#include "locales/es-ES.inc"
  })},
  {"de-DE", "Deutsch", "DE", true, Script::latin, catalogue({
#include "locales/de-DE.inc"
  })},
  {"fr-FR", "Français", "FR", true, Script::latin, catalogue({
#include "locales/fr-FR.inc"
  })},
  {"it-IT", "Italiano", "IT", true, Script::latin, catalogue({
#include "locales/it-IT.inc"
  })},
  {"nl-NL", "Nederlands", "NL", true, Script::latin, catalogue({
#include "locales/nl-NL.inc"
  })},
  {"pl-PL", "Polski", "PL", true, Script::latin, catalogue({
#include "locales/pl-PL.inc"
  })},
  {"pt-PT", "Português", "PT", true, Script::latin, catalogue({
#include "locales/pt-PT.inc"
  })},
  {"ar", "العربية", "AR", true, Script::arabic, catalogue({
#include "locales/ar.inc"
  })},
  {"zh-CN", "简体中文", "简中", true, Script::eastAsian, catalogue({
#include "locales/zh-CN.inc"
  })},
  {"zh-TW", "繁體中文", "繁中", true, Script::eastAsian, catalogue({
#include "locales/zh-TW.inc"
  })},
  {"ja-JP", "日本語", "JA", true, Script::eastAsian, catalogue({
#include "locales/ja-JP.inc"
  })},
  {"ko-KR", "한국어", "KO", true, Script::eastAsian, catalogue({
#include "locales/ko-KR.inc"
  })},
  {"sv-SE", "Svenska", "SV", true, Script::latin, catalogue({
#include "locales/sv-SE.inc"
  })},
}};
#undef L

const std::array<Language, 14> languages = catalogues;

int preference(std::string_view tag) {
  for (int i = 0; i < static_cast<int>(languages.size()); ++i)
    if (tag == languages[i].tag) return i;
  return systemChoice;
}

int resolve(std::string tag) {
  for (char& c : tag) {
    if (c == '_') c = '-';
    if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
  }
  const auto language = tag.substr(0, tag.find('-'));
  if (language == "zh") {
    tag += '-';
    const bool traditional = tag.find("-hant-") != std::string::npos ||
        (tag.find("-hans-") == std::string::npos && (tag.find("-tw-") != std::string::npos ||
         tag.find("-hk-") != std::string::npos || tag.find("-mo-") != std::string::npos));
    return preference(traditional ? "zh-TW" : "zh-CN");
  }
  for (int i = 0; i < static_cast<int>(languages.size()); ++i)
    if (language == std::string_view(languages[i].tag).substr(0,2)) return i;
  return 0;
}

const char* text(int locale, Key key) {
  if (locale < 0 || locale >= static_cast<int>(languages.size())) locale = 0;
  return languages[locale].messages[static_cast<size_t>(key)];
}

} // namespace pixlite::i18n
