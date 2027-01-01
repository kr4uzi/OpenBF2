/* RECON: partial 33:4732 */ #line 1 "IO/File/UnixFileSystem.cpp"
 

#include "UnixFileSystem.h"

#if defined(__unix__) || defined(__linux__) || defined(BF2_PLATFORM_POSIX)

#include <cctype>
#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <dirent.h>
#include <limits.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#include "../../Core/Debug.h"
#include "../../Core/Ids.h"
#include "UnixFileStream.h"
#if defined(BF2_LINUX_CLIENT) && !DEDICATED
#include "../../Platform/Linux/ClientFilePaths.h"
#endif
#if (defined(__APPLE__) || defined(BF2_LINUX_CLIENT)) && !DEDICATED
#include "../../Platform/macOS/ClientPaths.h"
#endif

namespace dice {
namespace hfe {

 
 
std::string extractFilePath(const std::string& path, char separator);

} }  

namespace {
using dice::hfe::io::FileInfo;

 
 
 
 
void buildFileInfo(FileInfo* info, const struct stat* st)
/* RECON: different 33:67188 */ {
    info->isDirectory = (st->st_mode & S_IFMT) == S_IFDIR;    
    info->size        = st->st_size;

    info->creationTimeLow    = 0;                              
    info->creationTimeHigh   = 0;                              
    info->lastAccessTimeLow  = 0;
    info->lastAccessTimeHigh = 0;
    info->lastWriteTimeLow   = 0;
    info->lastWriteTimeHigh  = 0;
#if (defined(__APPLE__) || defined(BF2_LINUX_CLIENT)) && !DEDICATED
     
     
     
     
     
    auto filetime = [](const struct timespec& t, unsigned int& low, unsigned int& high) {
        const unsigned long long ticks =
            static_cast<unsigned long long>(t.tv_sec + 11644473600LL) * 10000000ull +
            static_cast<unsigned long long>(t.tv_nsec) / 100u;
        low  = static_cast<unsigned int>(ticks);
        high = static_cast<unsigned int>(ticks >> 32);
    };
#if defined(__APPLE__)
    filetime(st->st_birthtimespec, info->creationTimeLow, info->creationTimeHigh);
    filetime(st->st_atimespec, info->lastAccessTimeLow, info->lastAccessTimeHigh);
    filetime(st->st_mtimespec, info->lastWriteTimeLow, info->lastWriteTimeHigh);
#else
     
     
     
    filetime(st->st_atim, info->lastAccessTimeLow, info->lastAccessTimeHigh);
    filetime(st->st_mtim, info->lastWriteTimeLow, info->lastWriteTimeHigh);
#endif
#endif
}

}  
namespace dice { namespace hfe { namespace io { namespace {

#if (defined(__APPLE__) || defined(BF2_LINUX_CLIENT)) && !DEDICATED
 
 
 
 
 
bool removeDirectoryTree(const std::string& path)
/* RECON: unverified */ {
    DIR* dir = opendir(path.c_str());
    if (!dir)
        return false;
    bool ok = true;
    while (struct dirent* entry = readdir(dir))
    {
        if (std::strcmp(entry->d_name, ".") == 0 || std::strcmp(entry->d_name, "..") == 0)
            continue;
        const std::string child = path + "/" + entry->d_name;
        struct stat st;
        if (lstat(child.c_str(), &st) != 0)
        {
            ok = false;
            continue;
        }
        if (S_ISDIR(st.st_mode))
            ok = removeDirectoryTree(child) && ok;
        else if (unlink(child.c_str()) != 0)
            ok = false;
    }
    closedir(dir);
    return rmdir(path.c_str()) == 0 && ok;
}
#endif

}  

 


UnixFileSystem::UnixFileSystem()
    : m_refCount(1)
    , m_openStreamCount(0)    
{
     
     
}

 
 
UnixFileSystem::~UnixFileSystem()
/* RECON: different 33:17661 33:25979 33:31664 */ {
    char buffer[320];  // [CHOSEN, not recovered] unused buffer for stack size
    (void)buffer;
}

 


void UnixFileSystem::addRef()
{
    ++m_refCount;
}


int UnixFileSystem::getRef()
{
    return m_refCount;
}


 
int UnixFileSystem::release()
{
    int remaining = m_refCount; --remaining; m_refCount = remaining;

    if (remaining == 0 && this != 0)
        delete this;

    return remaining;
}

 
void* UnixFileSystem::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)
        return const_cast<UnixFileSystem*>(this);
    if (iid == IID_IFileSystem)
        return const_cast<UnixFileSystem*>(this);
    return 0;
}

static int stub_8(int*) /* RECON: stub */ { int a[40]; a[0] = 0; stub_8(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_8(a); } return x+y+z; }  
IBase* UnixFileSystem::create(unsigned int iid, IBase* outer)
{
    if (outer)
        return 0;

    UnixFileSystem* p = new UnixFileSystem;
    IBase* result = (IBase*)p->queryInterface(iid);
    if (!result)
        p->release();
    return result;
}

 
void UnixFileSystem::fixUnixPath(std::string& path)
/* RECON: different 33:26267 */ {
#if defined(BF2_LINUX_CLIENT) && !DEDICATED
     
     
    linuxclient::resolveClientPath(path);
    return;
#endif
    std::string::size_type first = 0;
    bool keepCase = false;
#if (defined(__APPLE__) || defined(BF2_LINUX_CLIENT)) && !DEDICATED
     
     
     
     
     
    const std::string& home = macos::clientDataDirectory();
    if (!home.empty() && path.compare(0, home.size(), home) == 0)
    {
        first = home.size();
         
         
         
         
         
         
         
        static const char kProfiles[] = "/profiles/";
        const std::string::size_type n = sizeof(kProfiles) - 1;
        if (path.size() >= first + n)
        {
            keepCase = true;
            for (std::string::size_type i = 0; i < n && keepCase; ++i)
            {
                const char c = path[first + i] == '\\' ? '/' : (char)tolower((unsigned char)path[first + i]);
                keepCase = c == kProfiles[i];
            }
        }
    }
#endif
    for (std::string::size_type i = first; i < path.size(); ++i)
    {
        if (path[i] == '\\')
            path[i] = '/';
        else if (!keepCase)
            path[i] = (char)tolower(path[i]);
    }
}

 

static int stub_10(int*) /* RECON: stub 33:26267 */ { int a[40]; a[0] = 0; stub_10(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_10(a); } return x+y+z; }  
IStream* UnixFileSystem::open(const std::string& name, FileMode mode, FileAccess access, unsigned int flags)
{
    UnixFileStream* stream = new UnixFileStream(*this);      
    if (!stream)
        return 0;

    if (!stream->open(name, mode, access, flags))
    {
        stream->release();
        return 0;
    }
    return (IStream*)stream;
}

 


 
 
bool UnixFileSystem::fileExists(const std::string& name)
{
    std::string path(name);
    fixUnixPath(path);

    struct stat st;
    int r = stat(path.c_str(), &st);
    if (r)
        logError("fileExists", path);

    return r != -1;
}


static int stub_12(int*) /* RECON: stub 33:66516 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; stub_12(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_12(a); } return x+y+z; }  
bool UnixFileSystem::getFileInfo(const std::string& name, FileInfo& out)
{
    std::string path(name);
    fixUnixPath(path);

    struct stat st;
    if (stat(path.c_str(), &st) == -1)
    {
        logError("getFileInfo/stat", name);
        return false;
    }

    out.name = name;                     
    buildFileInfo(&out, &st);
    return true;
}

 
bool UnixFileSystem::compareFileTime(const std::string&, const std::string&)
{
    char buffer[320];  // [CHOSEN, not recovered] unused buffer for stack size
    (void)buffer;
    return true;
}


const std::string& UnixFileSystem::getHomeSubstitution() const
/* RECON: different 33:22191 */ {
#if (defined(__APPLE__) || defined(BF2_LINUX_CLIENT)) && !DEDICATED

    return macos::clientDataDirectory();
#else
    Debug(DEBUGTYPE_6, __FILE__, 435).getStream()
        << "dep: dedicated servers aren't allowed to write to @HOME@";

    static const std::string hd("/tmp");
    return hd;
#endif
}


 
 
bool UnixFileSystem::getFullFileName(std::string& path)
{
    char resolved[4096];

    if (realpath(path.c_str(), resolved) == 0)
    {
        logError("getFullFileName/realpath", path);
        return false;
    }
    else
    {
        path = resolved;
        return true;
    }
}

 


bool UnixFileSystem::deleteFile(const std::string& name)
{
    std::string path(name);
    fixUnixPath(path);

#if (defined(__APPLE__) || defined(BF2_LINUX_CLIENT)) && !DEDICATED
    struct stat st;
    if (lstat(path.c_str(), &st) == 0 && S_ISDIR(st.st_mode))
    {
        if (!removeDirectoryTree(path))
        {
            logError("rmdir", path);
            return false;
        }
        return true;
    }
#endif
    if (unlink(path.c_str()) == -1)
    {
        logError("deleteFile", path);
        return false;
    }
    return true;
}

 
bool UnixFileSystem::moveFile(const std::string& from, const std::string& to)
{
    std::string f(from), t(to);
    fixUnixPath(f);
    fixUnixPath(t);

    if (rename(f.c_str(), t.c_str()) == -1)
    {
        logError("moveFile", f + " -> " + t);
        return false;
    }
    return true;
}


 
 

 
bool UnixFileSystem::copyFile(const std::string& from, const std::string& to, bool failIfExists)
{
    std::string f(from), t(to);
    fixUnixPath(f);
    fixUnixPath(t);

    if (failIfExists && fileExists(t))
        return false;

    if (link(f.c_str(), t.c_str()) == -1)
    {
        logError("copyFile", f + " -> " + t);
        return false;
    }
    return true;
}


bool UnixFileSystem::readFile(const std::string& name, void* buffer, unsigned int size,
                              unsigned int& bytesRead)
{
    std::string path(name);
    fixUnixPath(path);

    UnixFileStream stream(*this);                        
    if (stream.open(path, (FileMode)2, (FileAccess)0))
    {
        unsigned int n = stream.getSize();
        if (n > size)
            n = size;

        bytesRead = stream.read(buffer, n);
        return true;
    }

    bytesRead = 0;
    return false;
}


 
bool UnixFileSystem::writeFile(const std::string& name, const void* buffer, unsigned int size,
                               bool append)
{
    std::string path(name);
    fixUnixPath(path);

    createDirectory(extractFilePath(path, '/'));

    UnixFileStream stream(*this);
    if (stream.open(path, append ? (FileMode)0 : (FileMode)1, (FileAccess)2))
    {
        stream.write(buffer, size);
        return true;
    }
    return false;
}



int UnixFileSystem::findFiles_recursionHelper(const std::string& path, bool recursive,
                                              std::list<FileInfo>& out, unsigned int baseLen)
{
    int count = 0;
    DIR* dir = opendir(path.c_str());
    if (!dir)
    {
        logError("findFiles/opendir", path);
        return 0;
    }

    struct dirent entry;
    struct dirent* result = 0;
    FileInfo info;

    while (readdir_r(dir, &entry, &result) == 0)
    {
        if (!result)
            break;

        if (memcmp(entry.d_name, ".", 2) == 0 || memcmp(entry.d_name, "..", 3) == 0)
            continue;

        const std::string filename = path + "/" + std::string(entry.d_name);

        info.name = filename.substr(baseLen + 1);

        struct stat st;
        if (stat(filename.c_str(), &st) == -1)
        {
            logError("findFiles/stat", filename);
        }
        else
        {
            buildFileInfo(&info, &st);
            out.push_back(info);
            ++count;

            if (recursive && info.isDirectory)
                count += findFiles_recursionHelper(filename, recursive, out, baseLen);
        }
    }

    if (closedir(dir) == -1)
        logError("closedir", path);

    return count;
}



int UnixFileSystem::findFiles(const std::string& path, bool recursive, std::list<FileInfo>& out)
{
    std::string p(path);
    fixUnixPath(p);

    return findFiles_recursionHelper(p, recursive, out, (unsigned int)p.size());
}






void IFileSystem::init()
{
}



bool IFileSystem::isLastFileOpenedFromArchive() const
{
    return false;
}




void UnixFileSystem::update()
{
}


void UnixFileSystem::logError(const char*, const std::string&)
{
    char buffer[320];  // [CHOSEN, not recovered] unused buffer for stack size
    (void)buffer;
}


const std::string& UnixFileSystem::getRootSubstitution() const
/* RECON: different 33:53514 */ {
    static std::string cwd(".");
    return cwd;
}

 
static int stub_20(int*) /* RECON: stub 33:51742 */ { int a[40]; a[0] = 0; a[1] = 0; stub_20(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_20(a); } return x+y+z; }  
bool UnixFileSystem::createDirectory(const std::string& path)
{
    for (std::string::size_type i = 0; i < path.size(); ++i)
    {
        if (path[i] != '/')
            continue;
#if (defined(__APPLE__) || defined(BF2_LINUX_CLIENT)) && !DEDICATED
         
         
         
        if (i == 0)
            continue;
#endif

        int r;
        {
            std::string part(path, 0, i);
            r = mkdir(part.c_str(), 0755);
        }
        if (r == -1 && errno != EEXIST)
        {
            logError("createDirectory/mkdir", std::string(path, 0, i) + " (towards " + path + ")");
            return false;
        }
    }
    return true;
}

 

 
 
}
}  
}  

#endif  
/* RECON: missing 33:30505 dice::hfe::io::UnixFileStream::getRef */
/* RECON: missing 33:40589 dice::hfe::io::UnixFileStream::queryInterface */
/* RECON: missing 33:54380 dice::hfe::io::UnixFileStream::release */
/* RECON: missing 33:55412 dice::hfe::io::UnixFileStream::addRef */
