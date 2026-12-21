#include "PlatformText.h"
#include "OutputMotion.h"
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <algorithm>

bool pixlite::editor::motionAllowed() {
  BOOL enabled = FALSE;
  return SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &enabled, 0) && enabled;
}

namespace pixlite::i18n {
std::string systemTag() {
  ULONG count = 0, size = 0;
  GetUserPreferredUILanguages(MUI_LANGUAGE_NAME, &count, nullptr, &size);
  std::vector<wchar_t> names(size);
  if (!size || !GetUserPreferredUILanguages(MUI_LANGUAGE_NAME, &count, names.data(), &size)) return {};
  char first[LOCALE_NAME_MAX_LENGTH]{};
  if (!WideCharToMultiByte(CP_UTF8, 0, names.data(), -1, first, sizeof(first), nullptr, nullptr)) return {};
  return first;
}

GlyphRun shape(const std::string& utf8, const std::string& tag, int pixels, bool bold) {
  const int length = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, utf8.c_str(), -1, nullptr, 0);
  if (length < 2) return {};
  std::wstring str(length, 0);
  MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), -1, str.data(), length);
  const auto family = tag == "ja-JP" ? L"Yu Gothic UI" : tag == "ko-KR" ? L"Malgun Gothic" :
                      tag == "zh-TW" ? L"Microsoft JhengHei UI" :
                      tag == "zh-CN" ? L"Microsoft YaHei UI" : L"Segoe UI";
  HDC dc = CreateCompatibleDC(nullptr);
  if (!dc) return {};
  HFONT font = CreateFontW(-pixels,0,0,0,bold ? FW_SEMIBOLD : FW_NORMAL,FALSE,FALSE,FALSE,
      DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH,family);
  auto oldFont = SelectObject(dc, font);
  const UINT flags = DT_SINGLELINE | DT_NOPREFIX | (tag == "ar" ? DT_RTLREADING : 0);
  RECT bounds{};
  DrawTextW(dc, str.data(), length-1, &bounds, flags | DT_CALCRECT);
  BITMAPINFO bitmap{};
  auto& h = bitmap.bmiHeader;
  h.biSize = sizeof(h);
  h.biWidth = std::min(4096L, bounds.right + 6);
  h.biHeight = -(bounds.bottom + 4);
  h.biPlanes = 1;
  h.biBitCount = 32;
  void* data = nullptr;
  HBITMAP image = CreateDIBSection(dc, &bitmap, DIB_RGB_COLORS, &data, nullptr, 0);
  GlyphRun run;
  if (image && data) {
    auto oldImage = SelectObject(dc, image);
    run.width = h.biWidth;
    run.height = -h.biHeight;
    run.pixels.resize(run.width * run.height * 4, 255);
    PatBlt(dc, 0, 0, run.width, run.height, BLACKNESS);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, RGB(255,255,255));
    RECT area{3,2,run.width-3,run.height-2};
    DrawTextW(dc, str.data(), length-1, &area, flags | DT_END_ELLIPSIS);
    GdiFlush();
    for (size_t i = 0; i < run.pixels.size(); i += 4)
      run.pixels[i+3] = static_cast<unsigned char*>(data)[i];
    SelectObject(dc, oldImage);
  }
  SelectObject(dc, oldFont);
  DeleteObject(image);
  DeleteObject(font);
  DeleteDC(dc);
  return run;
}
}
