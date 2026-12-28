/* RECON: partial 33:4574 */ #line 1 "IO/Localization/ExcelLexicon.cpp"
 
#include <iostream>
#include "ExcelLexicon.h"
#include "../../Core/Ids.h"                 
#include "../../Core/StringUtil.h"          
#include "../../Core/Debug.h"
#include "../File/File.h"
#if !defined(_WIN32)
#include "../../Platform/Utf16.h"
#endif

namespace dice {
namespace hfe {

namespace io {

 

 
ExcelLexicon::ExcelLexicon()
    : m_refCount(1)
    , m_default()                
    , m_strings(4711)            
/* RECON: different 33:18477 33:34581 */ {
}

 
 
ExcelLexicon::~ExcelLexicon()
{
}

 

 
void ExcelLexicon::addRef()
{
    ++m_refCount;
}


int ExcelLexicon::getRef()
{
    return m_refCount;
}

 
 
int ExcelLexicon::release()
{
    int count = m_refCount;
    count--;
    m_refCount = count;
    if (count == 0)
        delete this;
    return count;
}

 
void* ExcelLexicon::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)
        return const_cast<ExcelLexicon*>(this);
    if (iid == IID_ILexicon)
        return const_cast<ExcelLexicon*>(this);
    return 0;
}

 
 
 
bool ExcelLexicon::load(const std::string& filename)
/* RECON: different 33:15747 */ {
    File file;
    if (!file.open(filename, FILEMODE_READ, static_cast<FileAccess>(0), 0))
        return false;
    unsigned char fingerprint[2];
    if (!file.read(fingerprint, 2))
    {
        Debug(DebugTypeError, "IO/Localization/ExcelLexicon.cpp", 48, "")
            << "while reading lexicon file '" << filename << "': couldn't read fingerprint";
        return false;
    }
    if (fingerprint[0] != 0xff || fingerprint[1] != 0xfe)
    {
        Debug(DebugTypeError, "IO/Localization/ExcelLexicon.cpp", 53, "")
            << "while reading lexicon file '" << filename << "': bad unicode fingerprint";
        return false;
    }
    while (file.getAvailableBytes())
    {
        std::wstring wideKey, value;
#if defined(_WIN32)
        if (!file.read(wideKey, wchar_t(27)) || wideKey.empty()
            || !file.seek(static_cast<SeekOrigin>(1), sizeof(wchar_t))
            || !file.read(value, wchar_t(27))
            || !file.seek(static_cast<SeekOrigin>(1), sizeof(wchar_t)))
#else
         
        if (!file.read(wideKey, wchar_t(27)) || wideKey.empty()
            || !file.seek(static_cast<SeekOrigin>(1), sizeof(unsigned short))
            || !file.read(value, wchar_t(27))
            || !file.seek(static_cast<SeekOrigin>(1), sizeof(unsigned short)))
#endif
            return false;
        std::string key = makeNarrow(wideKey);
        const std::string::size_type space = key.find(' ');
        if (space != std::string::npos)
            key.erase(space);
        if (key == "no_conversion_exists")
            return false;
        if (!value.empty())
        {
            const std::string upper = getUpperCase(key);
            const unsigned int bucket = m_strings.bucketOf(upper);
            if (!m_strings.exists(upper, bucket))
                m_strings.insert(upper, value, bucket);
        }
#if defined(_WIN32)
        wchar_t character;
        while (file.read(&character, sizeof(wchar_t))
               && (character == L'\n' || character == L'\r' || character == L' ' || character == L'\t'))
        {}
        if (file.getAvailableBytes())
            file.seek(static_cast<SeekOrigin>(1), -static_cast<int>(sizeof(wchar_t)));
#else
        unsigned short character;
        while (platform::readUtf16LE(file, character)
               && (character == '\n' || character == '\r' || character == ' ' || character == '\t'))
        {}
        if (file.getAvailableBytes())
            file.seek(static_cast<SeekOrigin>(1), -static_cast<int>(sizeof(unsigned short)));
#endif
    }
    return true;
}

 
std::wstring ExcelLexicon::getString(const std::string& key) const
/* RECON: different 33:57904 */ {
    const std::string upper = getUpperCase(key);

    std::wstring found;
    if (m_strings.get(upper, found))                         
        return found;

    return makeWide(key);                                    
}

static int stub_8(int*) /* RECON: stub */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; stub_8(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_8(a); } return x+y+z; }  
IBase* ExcelLexicon::create(unsigned int iid, IBase* outer)
{
    if (outer != 0)
        return 0;
    ExcelLexicon* self = new ExcelLexicon();
    IBase* result = static_cast<IBase*>(self->queryInterface(iid));
    if (result == 0)
        self->release();
    return result;
}

}  
}  
}  
