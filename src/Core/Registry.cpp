/* RECON: partial 33:3917 */ #line 1 "Core/Registry.cpp"
 
#include "Registry.h"

#if !DEDICATED
 
#include "RegistryFile.h"
#include <cstdio>
#include <map>
#include <sstream>
#endif
#ifdef _WIN32
#include <windows.h>
#if !DEDICATED
#include <wincrypt.h>
#include <shlobj.h>
#pragma comment(lib, "crypt32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "ole32.lib")
#endif
#elif !DEDICATED
#include "PosixRegistry.h"
#include <fstream>
#if (defined(__APPLE__) || defined(BF2_LINUX_CLIENT))
#include "../Platform/macOS/ClientPaths.h"
#else
#include "../IO/File/FileManager.h"
#endif
#endif

namespace {
dice::hfe::Registry rinstance;
}

namespace dice { namespace hfe {

 
Registry::Registry() {}
Registry::~Registry() {}

#if DEDICATED && !defined(_WIN32)
 
bool Registry::getStringErrorCheck(RegKeyCategory, const std::string&, std::string*) const
{
    return false;
}
#endif

namespace {

#ifdef _WIN32
 
 
 
bool readRegistryString(RegKeyCategory category, const std::string& name,
                        const std::string& defaultValue, std::string& output,
                        const std::string& modName)
/* RECON: unverified */ {
    const HKEY root = category == RegKeyLocalMachine ? HKEY_LOCAL_MACHINE : HKEY_CURRENT_USER;
    HKEY key = 0;
    std::string path = "SOFTWARE\\Electronic Arts\\EA Games\\Battlefield 2";
    if (!modName.empty())
        path = std::string("SOFTWARE\\Electronic Arts\\EA Games\\") + modName;

    bool found = false;
#if defined(_M_IX86)
    if (RegOpenKeyA(root, path.c_str(), &key) == ERROR_SUCCESS)
#else
     
     
     
     
     
    if (RegOpenKeyExA(root, path.c_str(), 0, KEY_READ | KEY_WOW64_32KEY, &key) == ERROR_SUCCESS)
#endif
    {
        BYTE data[1024];
        DWORD type;
        DWORD bytes = sizeof(data);
        LSTATUS status = RegQueryValueExA(key, name.c_str(), 0, &type, data, &bytes);
        if (status != ERROR_SUCCESS)
        {
            HKEY subkey = 0;
            if (RegOpenKeyA(key, name.c_str(), &subkey) == ERROR_SUCCESS)
            {
                 
                status = RegQueryValueExA(subkey, 0, 0, &type, data, &bytes);
                RegCloseKey(subkey);
            }
            else
            {
                char message[256];
                FormatMessageA(FORMAT_MESSAGE_FROM_SYSTEM, 0, GetLastError(), 0,
                               message, sizeof(message), 0);
            }
        }
        if (status == ERROR_SUCCESS && type == REG_SZ)
        {
            output = std::string(reinterpret_cast<const char*>(data), bytes - 1);
            found = true;
        }
    }
    if (key)
        RegCloseKey(key);
    if (found)
        return true;
    if (!defaultValue.empty())
    {
        output = defaultValue;
        return true;
    }
    return false;
}
#endif
}

Registry* registry = &rinstance;

#if !DEDICATED
 
namespace registryFile {
namespace {
std::string trim(const std::string& text)
/* RECON: unverified */ {
    const __typeof__(text.find_first_not_of(" \t\r")) first = text.find_first_not_of(" \t\r");
    return first == std::string::npos ? std::string() :
        text.substr(first, text.find_last_not_of(" \t\r") - first + 1);
}

std::string fold(std::string text)
/* RECON: unverified */ {
    for (__typeof__((text).begin()) ir0_2853=(text).begin(), er0_2853=(text).end(); ir0_2853!=er0_2853; ++ir0_2853) if (bool fr0_2853=false) {} else for (char& c=*ir0_2853; !fr0_2853; fr0_2853=true)
        if (c >= 'A' && c <= 'Z')
            c += 'a' - 'A';
    return text;
}

std::string keyPath(RegKeyCategory category, const std::string& path)
/* RECON: unverified */ {
    return fold(std::string(category == RegKeyLocalMachine ?
        "HKEY_LOCAL_MACHINE\\" : "HKEY_CURRENT_USER\\") + path);
}
}  

Values parse(const std::string& text, const char* sourceName)
/* RECON: unverified */ {
    Values values;
     
    std::istringstream input(text.compare(0, 3, "\xEF\xBB\xBF") == 0 ? text.substr(3) : text);
    std::string line;
    unsigned int number = 0;
    while (std::getline(input, line)) {
        ++number;
        line = trim(line);
        if (line.empty() || line[0] == '#' || line[0] == ';')
            continue;
        const __typeof__(line.find('=')) separator = line.find('=');
        const std::string key = fold(trim(line.substr(0, separator)));
        const __typeof__(key.find_last_of('\\')) last = key.find_last_of('\\');
        if (separator == std::string::npos || line.find('\0') != std::string::npos ||
            (key.compare(0, 19, "hkey_local_machine\\") != 0 &&
             key.compare(0, 18, "hkey_current_user\\") != 0) ||
            last == std::string::npos || last + 1 == key.size() ||
            key.find("\\\\") != std::string::npos) {
             
            std::fprintf(stderr, "%s: ignoring malformed line %u\n", sourceName, number);
            std::fflush(stderr);
            continue;
        }
        values[key] = trim(line.substr(separator + 1));
    }
    return values;
}

bool readValue(const Values& values, RegKeyCategory category, const std::string& path,
               const std::string& name, std::string& output)
/* RECON: unverified */ {
    const __typeof__(values.find(keyPath(category, path) + "\\" +
                                   (name.empty() ? "@" : fold(name)))) found = values.find(keyPath(category, path) + "\\" +
                                   (name.empty() ? "@" : fold(name)));
    if (found == values.end())
        return false;
    output = found->second;
    return true;
}

bool keyExists(const Values& values, RegKeyCategory category, const std::string& path)
/* RECON: unverified */ {
    const std::string prefix = keyPath(category, path) + "\\";
    const __typeof__(values.lower_bound(prefix)) found = values.lower_bound(prefix);
    return found != values.end() && found->first.compare(0, prefix.size(), prefix) == 0;
}

bool readGameValue(const Values& values, RegKeyCategory category, const std::string& name,
                   const std::string& modName, std::string& output)
/* RECON: unverified */ {
    const std::string path = std::string("SOFTWARE\\Electronic Arts\\EA Games\\") +
        (modName.empty() ? "Battlefield 2" : modName);
    return readValue(values, category, path, name, output) ||
           readValue(values, category, path + "\\" + name, "", output);
}

#ifdef _WIN32
bool unprotect(const std::string& blob, std::string& text)
/* RECON: unverified */ {
    DATA_BLOB input;
    input.pbData = reinterpret_cast<BYTE*>(const_cast<char*>(blob.data()));
    input.cbData = static_cast<DWORD>(blob.size());
    DATA_BLOB output = { 0, 0 };
     
     
    if (blob.empty() || !CryptUnprotectData(&input, 0, 0, 0, 0, CRYPTPROTECT_UI_FORBIDDEN, &output))
        return false;
    std::string plain(reinterpret_cast<const char*>(output.pbData), output.cbData);
    SecureZeroMemory(output.pbData, output.cbData);
    LocalFree(output.pbData);
     
    while (!plain.empty() && plain[plain.size() - 1] == '\0')
        plain.erase(plain.size() - 1);
    text.swap(plain);
    return true;
}

bool readProtectedFile(const std::wstring& path, Values& values)
/* RECON: unverified */ {
    if (path.empty())
        return false;
    HANDLE file = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING,
                              FILE_ATTRIBUTE_NORMAL, 0);
    if (file == INVALID_HANDLE_VALUE)
        return false;
    std::string blob;
    LARGE_INTEGER size;
    bool read = GetFileSizeEx(file, &size) && size.QuadPart > 0 && size.QuadPart <= 64 * 1024;
    if (read) {
        blob.resize(static_cast<size_t>(size.QuadPart));
        DWORD bytes = 0;
        read = ReadFile(file, &blob[0], static_cast<DWORD>(blob.size()), &bytes, 0) &&
               bytes == blob.size();
    }
    CloseHandle(file);
    std::string text;
    if (!read || !unprotect(blob, text)) {
        std::fprintf(stderr, "Registry.dat: unreadable, using the registry\n");
        std::fflush(stderr);
        return false;
    }
    values = parse(text, "Registry.dat");
    SecureZeroMemory(&text[0], text.size());
    return true;
}

std::wstring protectedFilePath()
/* RECON: unverified */ {
    PWSTR folder = 0;
    std::wstring path;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, 0, &folder)) && folder && *folder)
        path = std::wstring(folder) + L"\\OpenBF2\\Registry.dat";
    CoTaskMemFree(folder);
    return path;
}
#endif
}  
#endif

#if !defined(_WIN32) && !DEDICATED
namespace posixRegistry {
 
registryFile::Values readFile()
/* RECON: unverified */ {
#if (defined(__APPLE__) || defined(BF2_LINUX_CLIENT))
    const std::string home = macos::clientDataDirectory();
#else
     
    if (!io::fileManager)
        return registryFile::Values();
    const std::string home = io::fileManager->getHomeSubstitution();
#endif
    if (home.empty())
        return registryFile::Values();
    std::ifstream input(home + "/Registry.con", std::ios::binary);
    std::ostringstream text;
    text << input.rdbuf();
    if (input.bad())
        return registryFile::Values();
    return registryFile::parse(text.str(), "Registry.con");
}

bool readValue(RegKeyCategory category, const std::string& path,
               const std::string& name, std::string& output)
/* RECON: unverified */ {
    return registryFile::readValue(readFile(), category, path, name, output);
}

bool keyExists(RegKeyCategory category, const std::string& path)
/* RECON: unverified */ {
    return registryFile::keyExists(readFile(), category, path);
}
}  
#endif

 
 
std::string Registry::getString(RegKeyCategory category, const std::string& name,
                                const std::string& defaultValue, const std::string& modName) const
{
#ifdef _WIN32
    std::string result = defaultValue;
#if !DEDICATED
     
     
    registryFile::Values values;
    if (registryFile::readProtectedFile(registryFile::protectedFilePath(), values) &&
        registryFile::readGameValue(values, category, name, modName, result))
        return result;
#endif
    readRegistryString(category, name, defaultValue, result, modName);
    return result;
#elif !DEDICATED
     
     
    std::string result;
    if (registryFile::readGameValue(posixRegistry::readFile(), category, name, modName, result))
        return result;
    return defaultValue;
#else
    return std::string("");
#endif
}

} }
