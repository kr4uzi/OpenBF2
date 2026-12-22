#line 1 "Core/StringUtil.h"
 

#ifndef CORE_STRINGUTIL_H      
#define CORE_STRINGUTIL_H

#include <string>

namespace dice {
namespace hfe {

 
std::string formatString(const char* fmt, ...);
std::wstring formatWstring(const wchar_t* fmt, ...);
#if !DEDICATED
 
 
std::wstring formatString(const wchar_t* fmt, ...);
#endif

 
std::wstring toWideString(const std::string& s);

 
float stringToFloat(const std::string& s);
 
std::string floatToString(float value);

 
 
 
int  compareIgnoreCase(const char* a, const char* b);
int  compareIgnoreCase(const char* a, const char* b, int n);
int  compareIgnoreCase(const std::string& a, const std::string& b);
int  compareIgnoreCase(const std::string& a, const std::string& b, int n);

bool equalsIgnoreCase(const std::string& a, const std::string& b);
bool equalsIgnoreCase(const std::string& a, const std::string& b, int n);
std::string::size_type lowerCaseFind(const std::string& text, const std::string& pattern);
 
void eraseSubString(std::string& text, const std::string& pattern);
 
 
std::string* replaceAll(std::string* text, const std::string& pattern, const std::string& replacement);

 
 
 
void        setUpperCase(std::string&);
void        setLowerCase(std::string&);
std::string getUpperCase(const std::string&);
std::string getLowerCase(const std::string&);
std::wstring makeWide(const std::string&);
std::string  makeNarrow(const std::wstring&);

 
unsigned int calcStringHashValueNoCase(const std::string&);

 
 
 
 
 
void        fixPathDelimiters(std::string&, char);
void        fixPath(std::string&, char);
std::string getFixPathDelimiters(const std::string&, char);
std::string getFixPath(const std::string&, char);
void         fixPathDelimiters(std::wstring&, wchar_t);
void         fixPath(std::wstring&, wchar_t);
std::wstring getFixPathDelimiters(const std::wstring&, wchar_t);
std::wstring getFixPath(const std::wstring&, wchar_t);

bool        isPathAbsolute(const std::string&);
#if (defined(__APPLE__) || defined(BF2_LINUX_CLIENT)) && !DEDICATED
 
 
bool        isHostAbsolutePath(const std::string&);
#endif
 
void        removeDoubleSlashes(std::string&);
 
 
void        goUpInPath(std::string&);

std::string extractFilePath(const std::string&, char);
std::string extractFileName(const std::string&);
std::string extractFileNameWithoutExt(const std::string&);
std::string extractFileExt(const std::string&);
std::string extractEverythingExceptExt(const std::string&);                   
std::wstring extractFilePath(const std::wstring&, wchar_t);
std::wstring extractFileName(const std::wstring&);
std::wstring extractFileNameWithoutExt(const std::wstring&);
std::wstring extractFileExt(const std::wstring&);
std::wstring extractEverythingExceptExt(const std::wstring&);

 
 
 
const std::string& getEmptyString();

}  
}  

#endif  
