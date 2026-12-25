/* RECON: partial */ #line 1 "Core/MsvcCrtCompat.h"
 
 
 
 
 
#ifndef CORE_MSVCCRTCOMPAT_H
#define CORE_MSVCCRTCOMPAT_H

#if !defined(_MSC_VER)

#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <cwchar>
#include <string>
#include <vector>

namespace bf2crt {

 
 
 
 
inline std::wstring translateWideFormat(const wchar_t* fmt)
/* RECON: unverified */ {
    std::wstring out;
    if (!fmt)
        return out;
    for (const wchar_t* p = fmt; *p; ) {
        if (*p != L'%') {
            out += *p++;
            continue;
        }
        out += *p++;                                    
        if (*p == L'%') {
            out += *p++;
            continue;
        }
        while (*p && wcschr(L"-+ #0", *p))         
            out += *p++;
        while (*p == L'*' || (*p >= L'0' && *p <= L'9'))   
            out += *p++;
        if (*p == L'.') {                               
            out += *p++;
            while (*p == L'*' || (*p >= L'0' && *p <= L'9'))
                out += *p++;
        }
         
        wchar_t size = 0;
        std::wstring lengthText;
        for (;;) {
            if (p[0] == L'I' && p[1] == L'6' && p[2] == L'4') { lengthText += L"ll"; p += 3; continue; }
            if (p[0] == L'I' && p[1] == L'3' && p[2] == L'2') { p += 3; continue; }
            if (p[0] == L'I') { lengthText += L"z"; ++p; continue; }
            if (*p == L'h') { size = L'h'; lengthText += *p++; continue; }
            if (*p == L'l') { if (size == 0) size = L'l'; lengthText += *p++; continue; }
            if (*p == L'w') { size = L'w'; ++p; continue; }
            if (*p == L'L' || *p == L'j' || *p == L'z' || *p == L't') { lengthText += *p++; continue; }
            break;
        }
        const wchar_t conv = *p;
        if (!conv)
            break;
        ++p;
        switch (conv) {
        case L's':
            out += (size == L'h') ? L"s" : L"ls";
            break;
        case L'S':
            out += (size == L'l' || size == L'w') ? L"ls" : L"s";
            break;
        case L'c':
            out += (size == L'h') ? L"c" : L"lc";
            break;
        case L'C':
            out += (size == L'l' || size == L'w') ? L"lc" : L"c";
            break;
        default:
            out += lengthText;
            out += conv;
            break;
        }
    }
    return out;
}

 
 
inline bool formatWideFully(std::vector<wchar_t>& out, int& length, const wchar_t* fmt, va_list args)
/* RECON: unverified */ {
    const std::wstring format = translateWideFormat(fmt);
    std::size_t capacity = 256;
    for (;;) {
        out.assign(capacity, L'\0');
        va_list copy;
        va_copy(copy, args);
        const int n = vswprintf(&out[0], capacity, format.c_str(), copy);
        va_end(copy);
        if (n >= 0) {
            length = n;
            return true;
        }
        if (capacity >= (std::size_t(1) << 24))
            return false;
        capacity *= 4;
    }
}

}  

 
 
 
 
inline int _vsnwprintf(wchar_t* buffer, std::size_t count, const wchar_t* fmt, va_list args)
/* RECON: unverified */ {
    std::vector<wchar_t> full;
    int length = 0;
    if (!bf2crt::formatWideFully(full, length, fmt, args))
        return -1;
    const std::size_t len = static_cast<std::size_t>(length);
    if (len < count) {
        wmemcpy(buffer, &full[0], len + 1);
        return length;
    }
    wmemcpy(buffer, &full[0], count);
    return len == count ? length : -1;
}

 
 
inline int _swprintf(wchar_t* buffer, const wchar_t* fmt, ...)
/* RECON: unverified */ {
    va_list args;
    va_start(args, fmt);
    std::vector<wchar_t> full;
    int length = 0;
    const bool ok = bf2crt::formatWideFully(full, length, fmt, args);
    va_end(args);
    if (!ok)
        return -1;
    wmemcpy(buffer, &full[0], static_cast<std::size_t>(length) + 1);
    return length;
}

 
 
 
 
#ifndef _TRUNCATE
#define _TRUNCATE (static_cast<std::size_t>(-1))
#endif
inline int _vsnprintf_s(char* buffer, std::size_t sizeInBytes, std::size_t count, const char* fmt, va_list args)
/* RECON: unverified */ {
    if (!buffer || sizeInBytes == 0)
        return -1;
    std::size_t limit = sizeInBytes - 1;
    if (count != _TRUNCATE && count < limit)
        limit = count;
    va_list copy;
    va_copy(copy, args);
    const int n = vsnprintf(buffer, limit + 1, fmt, copy);
    va_end(copy);
    if (n < 0) {
        buffer[0] = '\0';
        return -1;
    }
    return static_cast<std::size_t>(n) > limit ? -1 : n;
}
inline int _snprintf_s(char* buffer, std::size_t sizeInBytes, std::size_t count, const char* fmt, ...)
/* RECON: unverified */ {
    va_list args;
    va_start(args, fmt);
    const int n = _vsnprintf_s(buffer, sizeInBytes, count, fmt, args);
    va_end(args);
    return n;
}

 
 
 
template <std::size_t N>
inline int sprintf_s(char (&buffer)[N], const char* fmt, ...)
/* RECON: unverified */ {
    va_list args;
    va_start(args, fmt);
    const int n = vsnprintf(buffer, N, fmt, args);
    va_end(args);
    if (n < 0 || static_cast<std::size_t>(n) >= N) {
        buffer[0] = '\0';
        std::fprintf(stderr, "sprintf_s: buffer of %u bytes too small for \"%s\" (invalid parameter)\n",
                     static_cast<unsigned>(N), fmt);
        std::fflush(stderr);
        std::abort();
    }
    return n;
}

 
 
typedef int32_t __time32_t;
inline __time32_t _time32(__time32_t* out)
/* RECON: unverified */ {
    const std::time_t now = std::time(0);
    const __time32_t value = (now < 0 || now > static_cast<std::time_t>(0x7fffffff))
                                 ? static_cast<__time32_t>(-1) : static_cast<__time32_t>(now);
    if (out)
        *out = value;
    return value;
}

 
inline long long _time64(long long* out)
/* RECON: unverified */ {
    const long long value = static_cast<long long>(std::time(0));
    if (out)
        *out = value;
    return value;
}

 
 
 
 
 
inline void _splitpath(const char* path, char* drive, char* dir, char* fname, char* ext)
/* RECON: unverified */ {
    const std::size_t maxDrive = 3, maxDir = 256, maxFname = 256, maxExt = 256;
    if (std::strlen(path) >= maxDrive - 2 && path[maxDrive - 2] == ':') {
        if (drive) {
            std::strncpy(drive, path, maxDrive - 1);
            drive[maxDrive - 1] = '\0';
        }
        path += maxDrive - 1;
    } else if (drive) {
        *drive = '\0';
    }
    const char* lastSlash = 0;
    const char* dot = 0;
    const char* p = path;
    for (; *p; ++p) {
        if (*p == '/' || *p == '\\')
            lastSlash = p + 1;
        else if (*p == '.')
            dot = p;
    }
    if (lastSlash) {
        if (dir) {
            std::size_t len = static_cast<std::size_t>(lastSlash - path);
            if (len > maxDir - 1) len = maxDir - 1;
            std::strncpy(dir, path, len);
            dir[len] = '\0';
        }
        path = lastSlash;
    } else if (dir) {
        *dir = '\0';
    }
    if (dot && dot >= path) {
        if (fname) {
            std::size_t len = static_cast<std::size_t>(dot - path);
            if (len > maxFname - 1) len = maxFname - 1;
            std::strncpy(fname, path, len);
            fname[len] = '\0';
        }
        if (ext) {
            std::size_t len = static_cast<std::size_t>(p - dot);
            if (len > maxExt - 1) len = maxExt - 1;
            std::strncpy(ext, dot, len);
            ext[len] = '\0';
        }
    } else {
        if (fname) {
            std::size_t len = static_cast<std::size_t>(p - path);
            if (len > maxFname - 1) len = maxFname - 1;
            std::strncpy(fname, path, len);
            fname[len] = '\0';
        }
        if (ext)
            *ext = '\0';
    }
}

#endif  
#endif  
