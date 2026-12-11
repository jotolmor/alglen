#include "utf8.h"

#include <windows.h>

namespace ui {

std::wstring aAncha(const std::string& utf8) {
    if (utf8.empty()) return std::wstring();
    int n = MultiByteToWideChar(CP_UTF8, 0, utf8.data(), (int)utf8.size(), nullptr, 0);
    if (n <= 0) return std::wstring();
    std::wstring r((size_t)n, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, utf8.data(), (int)utf8.size(), &r[0], n);
    return r;
}

std::string aUtf8(const std::wstring& ancha) {
    if (ancha.empty()) return std::string();
    int n = WideCharToMultiByte(CP_UTF8, 0, ancha.data(), (int)ancha.size(), nullptr, 0, nullptr, nullptr);
    if (n <= 0) return std::string();
    std::string r((size_t)n, '\0');
    WideCharToMultiByte(CP_UTF8, 0, ancha.data(), (int)ancha.size(), &r[0], n, nullptr, nullptr);
    return r;
}

std::wstring normalizar(const std::wstring& s) {
    std::wstring r;
    r.reserve(s.size());
    for (wchar_t c : s) {
        switch (c) {
            case L'á': case L'Á': case L'à': case L'À': case L'ä': case L'Ä': c = L'a'; break;
            case L'é': case L'É': case L'è': case L'È': case L'ë': case L'Ë': c = L'e'; break;
            case L'í': case L'Í': case L'ì': case L'Ì': case L'ï': case L'Ï': c = L'i'; break;
            case L'ó': case L'Ó': case L'ò': case L'Ò': case L'ö': case L'Ö': c = L'o'; break;
            case L'ú': case L'Ú': case L'ù': case L'Ù': case L'ü': case L'Ü': c = L'u'; break;
            case L'ñ': case L'Ñ': c = L'n'; break;
            default:
                if (c >= L'A' && c <= L'Z') c = (wchar_t)(c - L'A' + L'a');
                break;
        }
        r.push_back(c);
    }
    return r;
}

std::wstring saltosARichEdit(const std::wstring& s) {
    std::wstring r;
    r.reserve(s.size());
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == L'\r') {
            r.push_back(L'\r');
            if (i + 1 < s.size() && s[i + 1] == L'\n') ++i;
        } else if (s[i] == L'\n') {
            r.push_back(L'\r');
        } else {
            r.push_back(s[i]);
        }
    }
    return r;
}

std::wstring saltosAMotor(const std::wstring& s) {
    std::wstring r;
    r.reserve(s.size());
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == L'\r') {
            r.push_back(L'\n');
            if (i + 1 < s.size() && s[i + 1] == L'\n') ++i;
        } else {
            r.push_back(s[i]);
        }
    }
    return r;
}

}  // namespace ui
