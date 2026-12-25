/* RECON: partial 33:3939 */ #line 1 "Core/StringUtil.cpp"
 
 

#if (defined(__APPLE__) || defined(BF2_LINUX_CLIENT))
#include <sys/stat.h>
#endif
#include "StringUtil.h"

#include <cstdarg>       
#include <cstdlib>       
#include <cstdio>        
#include <cwchar>
#include <vector>
#include "MsvcCrtCompat.h"    

#ifdef _MSC_VER
#  include <string.h>
#  define strcasecmp  _stricmp
#  define strncasecmp _strnicmp
#else
#  include <strings.h>
#endif

namespace {

 
 
template <typename String>
 
 
String extractFileExt_internal(const String& path)
/* RECON: different 33:23517 33:32871 */ {
    typedef typename String::value_type Char;
    const int dot = static_cast<int>(path.rfind(static_cast<Char>('.')));
    if (dot == -1 || (dot > 1 && path[dot - 1] == static_cast<Char>('.')))
        return String();
    return path.substr(dot + 1);
}

 
 
template <typename String>
String extractFileName_internal(const String& path)
/* RECON: different 33:11242 33:22622 */ {
    typedef typename String::value_type Char;
    int last = static_cast<int>(path.rfind(static_cast<Char>('\\')));
    const int slash = static_cast<int>(path.rfind(static_cast<Char>('/')));
    if (slash > last) last = slash;
    return last == -1 ? path : path.substr(last + 1);
}

 
 
template <typename String, typename Char>
String extractFilePath_internal(const String& path, Char delimiter)
/* RECON: different 33:31178 33:34688 */ {
    int last = static_cast<int>(path.rfind(static_cast<Char>('\\')));
    const int slash = static_cast<int>(path.rfind(static_cast<Char>('/')));
    if (slash > last) last = slash;
    if (last == -1) return String();
    return path.substr(0, last) + delimiter;
}

 
 
 
template <typename String>
String extractFileNameWithoutExt_internal(const String& path)
/* RECON: different 33:13853 33:25859 */ {
    const String name = dice::hfe::extractFileName(path);
    const int dot = static_cast<int>(name.rfind(static_cast<typename String::value_type>('.')));
    return dot == -1 ? name : name.substr(0, dot);
}

 
 
template <typename String>
String extractEverythingExceptExt_internal(const String& path)
/* RECON: different 33:16771 33:40398 */ {
    typedef typename String::value_type Char;
    const String normalized = dice::hfe::getFixPathDelimiters(path, static_cast<Char>('/'));
    const int dot = static_cast<int>(normalized.rfind(static_cast<Char>('.')));
    return dot == -1 ? normalized : normalized.substr(0, dot);
}

 
 
template <typename String, typename Char>
void fixPath_internal(String& path, Char delimiter)
{
    if (!path.empty())
    {
        dice::hfe::fixPathDelimiters(path, delimiter);
        if (path[path.length() - 1] != delimiter)
            path.append(1, delimiter);
    }
}

 
 
template <typename String, typename Char>
 
 
void fixPathDelimiters_internal(String& path, Char delimiter)
{
    const typename String::size_type length = path.length();
    for (typename String::size_type i = 0; i < length; ++i)
        if (path[i] == static_cast<Char>('/') || path[i] == static_cast<Char>('\\'))
            path[i] = delimiter;
}

 
 
template <typename String, typename Char>
String getFixPath_internal(const String& path, Char delimiter)
{
    String result(path);
    dice::hfe::fixPath(result, delimiter);
    return result;
}

 
 
template <typename String, typename Char>
String getFixPathDelimiters_internal(const String& path, Char delimiter)
{
    String result(path);
    dice::hfe::fixPathDelimiters(result, delimiter);
    return result;
}

}  

namespace dice {
namespace hfe {

 
 
float stringToFloat(const std::string& s)
{
    return static_cast<float>(std::atof(s.c_str()));
}

 
 
 
const std::string& getEmptyString()
/* RECON: different 33:65399 */ {
    static const std::string empty;
    return empty;
}

 
std::string formatString(const char* fmt, ...)
/* RECON: different 33:43388 */ {
     
    static char s_buffer[4096];              

    va_list args;
    va_start(args, fmt);
    const int n = vsnprintf(s_buffer, 0xFFF, fmt, args);    
    va_end(args);                                           

    if (n == -1)
        sprintf(s_buffer, "%s",
                "WARNING: The original message was too long for formatString(). \n");
    else
        s_buffer[n] = 0;

    return std::string(s_buffer);
}

 
 
 
 
std::wstring formatWstring(const wchar_t* fmt, ...)
/* RECON: unverified 33:13532 */ {
    static wchar_t buffer[4096];
    va_list args;
    va_start(args, fmt);
    const int count = vswprintf(buffer, 0xFFF, fmt, args);
    va_end(args);
    if (count == -1)
    {
         
        swprintf(buffer, 0x1000, L"%s",
            L"WARNING: The original message was too long for formatString(). \n");
    }
    else
        buffer[count] = 0;
    return std::wstring(buffer);
}

 
 
 
 
 
std::string makeNarrow(const std::wstring& source)
/* RECON: different 33:20800 */ {
    const std::size_t capacity = std::wcstombs(0, source.c_str(), 0) + 1;
    if (capacity == static_cast<std::size_t>(-1))
        return "no_conversion_exists";
    std::vector<char> buffer(capacity, '\0');
    const std::size_t converted = std::wcstombs(&buffer[0], source.c_str(), capacity);
    if (converted == static_cast<std::size_t>(-1))
        return "no_conversion_exists";
    if (converted == 0)
        return "";
    return std::string(&buffer[0], converted);
}

 
std::wstring makeWide(const std::string& source)
/* RECON: different 33:21728 */ {
    const std::size_t capacity = std::mbstowcs(0, source.c_str(), 0) + 1;
    wchar_t* buffer = new wchar_t[capacity];
    const std::size_t converted = std::mbstowcs(buffer, source.c_str(), capacity);

    std::wstring result;
    if (converted != 0)
        result.assign(buffer, converted);

    delete[] buffer;
    return result;
}

#if !DEDICATED
 
 
 
std::wstring formatString(const wchar_t* fmt, ...)
/* RECON: unverified */ {
    static wchar_t buffer[4096];
    va_list args;
    va_start(args, fmt);
    const int count = _vsnwprintf(buffer, 0xFFF, fmt, args);
    va_end(args);
    if (count == -1)
        _swprintf(buffer, L"%s",
            L"WARNING: The original message was too long for formatString(). \n");
    else
        buffer[count] = 0;
    return std::wstring(buffer);
}
#endif

 
 
 
unsigned int calcStringHashValueNoCase(const std::string& s)
/* RECON: different 33:64141 */ {
    unsigned int a    = 39842;
    unsigned int b    = 230498;
    unsigned int hash = 0;

    for (unsigned int i = 0; i < s.size(); )
    {
        unsigned char c = static_cast<unsigned char>(s[i]);
        if (static_cast<unsigned char>(c - 'a') <= 25)
            c -= 32;                                    

        const int shiftA = (b & 7) - (a & 7);
        const unsigned int bPrev = b;
        b -= 1994177228u;

        const unsigned int term = static_cast<unsigned int>(c) << (shiftA + 16);
        const int shiftB = (a & 3) - (bPrev & 3);
        a += 1465131657u;

        hash += (i++) | (((hash << (shiftB + 15)) + term) >> 14);
    }

    return (hash >> 16) + hash;                         
}

 
 
 
 
int compareIgnoreCase(const std::string& a, const std::string& b)
{
    return compareIgnoreCase(a.c_str(), b.c_str());
}

 
int compareIgnoreCase(const char* a, const char* b)
{
    return strcasecmp(a, b);
}

 
 
 
 
int compareIgnoreCase(const std::string& a, const std::string& b, int n)
{
    return compareIgnoreCase(a.c_str(), b.c_str(), n);
}

 
 
 
int compareIgnoreCase(const char* a, const char* b, int n)
{
    if (n == 0)
        return 0;
    return strncasecmp(a, b, n);
}

 
 
bool equalsIgnoreCase(const std::string& a, const std::string& b)
{
    return compareIgnoreCase(a, b) == 0;
}

 
 
 
bool equalsIgnoreCase(const std::string& a, const std::string& b, int n)
{
    return compareIgnoreCase(a, b, n) == 0;
}

 
std::string::size_type lowerCaseFind(const std::string& text, const std::string& pattern)
{
    std::string loweredText(text);
    std::string loweredPattern(pattern);
    setLowerCase(loweredText);
    setLowerCase(loweredPattern);
    return loweredText.find(loweredPattern);
}

 
 
void eraseSubString(std::string& text, const std::string& pattern)
{
    const std::string::size_type at = text.find(pattern);
    if (at != std::string::npos)
        text.erase(at, pattern.length());
}

 
 
 
 
std::string* replaceAll(std::string* text, const std::string& pattern, const std::string& replacement)
{
    std::string::size_type at = 0;
    while ((at = text->find(pattern, at)) != std::string::npos)
    {
        text->replace(at, pattern.length(), replacement);
         
        at += replacement.length();
    }
    return text;
}

 
 
 
bool isPathAbsolute(const std::string& s)
{
#ifdef _WIN32
    return s.find(":\\") != std::string::npos || s.find(":/") != std::string::npos;
#else
    return !s.empty() && s[0] == '/';
#endif
}

#if (defined(__APPLE__) || defined(BF2_LINUX_CLIENT)) && !DEDICATED
 
 
 
 
 
 
bool isHostAbsolutePath(const std::string& path)
/* RECON: unverified */ {
    if (!isPathAbsolute(path))
        return false;
    const std::string::size_type end = path.find('/', 1);
    const std::string first = path.substr(0, end);
    struct stat st;
    return first.size() > 1 && ::stat(first.c_str(), &st) == 0;
}
#endif

 
 
 
void fixPath(std::string& s, char c)
{
    fixPath_internal(s, c);
}

 
void fixPathDelimiters(std::string& s, char c)
{
    fixPathDelimiters_internal(s, c);
}

 
std::string getFixPath(const std::string& s, char c)
{
    return getFixPath_internal(s, c);
}

 
 
std::string getFixPathDelimiters(const std::string& s, char c)
{
    return getFixPathDelimiters_internal(s, c);
}

 
void fixPath(std::wstring& s, wchar_t c) { fixPath_internal(s, c); }
 
void fixPathDelimiters(std::wstring& s, wchar_t c) { fixPathDelimiters_internal(s, c); }
 
 
std::wstring getFixPath(const std::wstring& s, wchar_t c) { return getFixPath_internal(s, c); }
 
std::wstring getFixPathDelimiters(const std::wstring& s, wchar_t c) { return getFixPathDelimiters_internal(s, c); }

 
 

namespace {

 
 
struct CasePair { unsigned char lower; unsigned char upper; };

const CasePair kLatin1CasePairs[] =
{
    { 0xE5, 0xC5 },    
    { 0xE4, 0xC4 },    
    { 0xF6, 0xD6 },    
    { 0xFC, 0xDC },    
    { 0xE9, 0xC9 }     
};

const unsigned int kLatin1CasePairCount = sizeof(kLatin1CasePairs) / sizeof(kLatin1CasePairs[0]);

}  

 
void setUpperCase(std::string& s)
/* RECON: different 33:15588 */ {
    for (std::string::size_type i = 0; i < s.size(); ++i)
    {
        const unsigned char c = static_cast<unsigned char>(s[i]);

        unsigned int p = 0;
        for (; p < kLatin1CasePairCount; ++p)
        {
            if (c == kLatin1CasePairs[p].lower)
            {
                s[i] = static_cast<char>(kLatin1CasePairs[p].upper);
                break;
            }
        }

        if (p == kLatin1CasePairCount)
            s[i] = static_cast<char>(toupper(c));
    }
}

 
 
 
void setLowerCase(std::string& s)
/* RECON: different 33:64568 */ {
    for (std::string::size_type i = 0; i < s.size(); ++i)
    {
        const unsigned char c = static_cast<unsigned char>(s[i]);

        unsigned int p = 0;
        for (; p < kLatin1CasePairCount; ++p)
        {
            if (c == kLatin1CasePairs[p].upper)
            {
                s[i] = static_cast<char>(kLatin1CasePairs[p].lower);
                break;
            }
        }

        if (p == kLatin1CasePairCount)
            s[i] = static_cast<char>(tolower(c));
    }
}

 

 
 
 
 
 
std::string getUpperCase(const std::string& s)
{
    std::string result(s);
    setUpperCase(result);
    return result;
}

 
std::string getLowerCase(const std::string& s)
{
    std::string result(s);
    setLowerCase(result);
    return result;
}

 
 
 
std::string extractFileExt(const std::string& path)
{
    return extractFileExt_internal(path);
}

 
 
 
 
 
 
std::string extractFilePath(const std::string& path, char delimiter)
{
    return extractFilePath_internal(path, delimiter);
}

static int stub_42(int*) /* RECON: stub 33:61221 */ { int a[40]; stub_42(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_42(a); } return x+y+z; }  
void removeDoubleSlashes(std::string& path)
{
    const std::string::size_type at = path.find("//");
    if (at != std::string::npos)
    {
        path.erase(at, 1);
        removeDoubleSlashes(path);
    }
}

namespace {
 
void goUpInPath_worker(std::string& path)
/* RECON: different 33:61221 */ {
    removeDoubleSlashes(path);

    if (!path.empty() && path[0] == '/')
        path.erase(0, 1);

    const std::string::size_type found = path.find("/../");
    if (found == std::string::npos)
        return;

    std::string::size_type start = path.rfind("/", found - 1);
    if (start == std::string::npos)
        start = 0;

    std::string::size_type count = (found + 3) - start;
    if (count > path.size() - start)
        count = path.size() - start;

    path.erase(start, count);

    goUpInPath_worker(path);
}
}  

 
 
 
 
static int stub_44(int*) /* RECON: stub 33:66271 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; stub_44(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_44(a); } return x+y+z; }  
void goUpInPath(std::string& path)
{
#if defined(_WIN32)
    goUpInPath_worker(path);
#else
#if (defined(__APPLE__) || defined(BF2_LINUX_CLIENT)) && !DEDICATED
     
     
    const bool absolute = isHostAbsolutePath(path);
#else
    const bool absolute = isPathAbsolute(path);
#endif
    goUpInPath_worker(path);
    if (absolute)
        path.insert(0, "/");
#endif
}

 
std::string extractFileName(const std::string& path)
{
    return extractFileName_internal(path);
}
 
 
std::string extractFileNameWithoutExt(const std::string& path)
{
    return extractFileNameWithoutExt_internal(path);
}

 
std::string extractEverythingExceptExt(const std::string& path) { return extractEverythingExceptExt_internal(path); }
 
 
std::wstring extractFileExt(const std::wstring& path) { return extractFileExt_internal(path); }
 
 
std::wstring extractFileName(const std::wstring& path) { return extractFileName_internal(path); }
 
 
std::wstring extractFilePath(const std::wstring& path, wchar_t c) { return extractFilePath_internal(path, c); }
 
 
std::wstring extractFileNameWithoutExt(const std::wstring& path) { return extractFileNameWithoutExt_internal(path); }
 
 
std::wstring extractEverythingExceptExt(const std::wstring& path) { return extractEverythingExceptExt_internal(path); }
 
 
std::wstring toWideString(const std::string& s)
/* RECON: unverified */ {
    const size_t count = mbstowcs(0, s.c_str(), 0) + 1;          
    wchar_t* buffer = new wchar_t[count];
    std::wstring result;
    if (mbstowcs(buffer, s.c_str(), count))
        result = buffer;
    else
        result = L"";
    delete[] buffer;
    return result;
}

}  
}  
static int stub_end(int*) /* RECON: stub 33:3942 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; a[4] = 0; a[5] = 0; stub_end(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_end(a); } return x+y+z; }
