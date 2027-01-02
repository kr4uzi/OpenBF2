/* RECON: partial 33:4666 */ #line 1 "IO/File/FileManager.cpp"
 
 
 

#include "FileManager.h"

#include "ZipArchive.h"              

#include "../../Core/Debug.h"
#include "../../Core/StringUtil.h"
#include "../../Core/Hash.h"
#include "../../Core/LoadStat.h"

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <unistd.h>
#include <sys/stat.h>
#endif

#include <string>

namespace dice {
namespace hfe {
extern const unsigned int IID_IBase;
namespace io {
extern const unsigned int IID_IFileSystem;
extern const unsigned int IID_IFileManager;
}
}
}

namespace {
void expandPath(std::string path, const std::string& base, std::string* out,
                dice::hfe::io::IFileSystem* fileSys);
}

namespace dice {
namespace hfe {

 

namespace io {

typedef std::vector<IArchive*>::const_iterator ArcIter;

#if !defined(_WIN32)
 
 
const wchar_t* FileManager::createMiniDumpDirectory()
/* RECON: unverified 33:51881 */ {
    return L"";
}
#endif

 
std::ostream& operator<<(std::ostream& out, FileResolveMode mode)
/* RECON: different 33:43374 */ {
    const char* name;
    if (mode == FRM_Any)
        name = "FRM_Any";
    else if (mode == FRM_ArchivesOnly)
        name = "FRM_ArchivesOnly";
    else
        return out;
    out << name;
    return out;
}

static int stub_2(int*) /* RECON: stub */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; a[4] = 0; a[5] = 0; a[6] = 0; a[7] = 0; a[8] = 0; stub_2(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_2(a); } return x+y+z; }  
bool FileManager::findMergeDir(const std::string& path, std::string& remainder,
                                MergeDirectory*& directory)
{
    Debug(DebugTypeError, "IO/File/FileManager.cpp", 1124, "")
        << "DO NOT USE findMergeDir, use findArchive() instead!";
    std::string fixed(path);
    fixPathDelimiters(fixed, '/');
    std::list<MergeDirectory>::iterator it(0);
    for (it = m_mergeDirectories.begin();
         it != m_mergeDirectories.end(); it++)
    {
        MergeDirectory& dir = *it;
        if (dir.path.empty())
        {
            remainder = fixed;
            directory = &dir;
            return true;
        }
        if (equalsIgnoreCase(dir.path, fixed, static_cast<int>(dir.path.size())))
        {
            remainder = fixed.substr(dir.path.size());
            directory = &dir;
            return true;
        }
    }
    return false;
}

 
 
 
static const char* const kRootOverloadReplacement = "";

}
}
}

 
 
namespace {

 
 

 
 
using namespace dice::hfe;
using namespace dice::hfe::io;

void expandPath(std::string path, const std::string& base, std::string* out,
                IFileSystem* fileSys)
/* RECON: different 33:33818 */ {
#if (defined(__APPLE__) || defined(BF2_LINUX_CLIENT)) && !DEDICATED
    if (isHostAbsolutePath(path))
#else
    if (isPathAbsolute(path))
#endif
    {
        out->assign(path);
        return;
    }

    static const std::string homePrefix = "@HOME@";      
    static const std::string rootPrefix = "@ROOT@";      
    static const std::string modPrefix  = "@MOD@";       

    std::string prefix;
    bool modSeen = false;

     
    const std::string::size_type m = path.find(modPrefix);
    if (m != std::string::npos)
    {
        prefix = path.substr(0, m);                  
        path.erase(0, prefix.size() + 1);            
        path.erase(0, modPrefix.size());
        *out = prefix + base + path;                 
        modSeen = true;
        path.assign(*out);
    }

     
    if (path.find(homePrefix) == 0)
    {
        prefix = fileSys->getHomeSubstitution() + "/";
        path.erase(0, homePrefix.size() + 1);
    }

     
    if (path.find(rootPrefix) == 0)
    {
        prefix = fileSys->getRootSubstitution() + "/";
        path.erase(0, rootPrefix.size() + 1);
    }

     
    if (modSeen) *out = prefix + path;
    else         *out = prefix + base + path;
}

 
#if (defined(__APPLE__) || defined(BF2_LINUX_CLIENT)) && !DEDICATED
 
 
 
 
 
 
void goUpInExpandedPath(std::string& full)
/* RECON: unverified */ {
    const bool absolute = !full.empty() && full[0] == '/';
    goUpInPath(full);
    if (absolute && (full.empty() || full[0] != '/'))
        full.insert(full.begin(), '/');
}
#else
inline void goUpInExpandedPath(std::string& full) /* RECON: unverified */ { goUpInPath(full); }
#endif

}  

 
namespace dice {
namespace hfe {
namespace io {

void FileManager::getWritePath(const std::string& name, std::string& out)  // [CHOSEN, not recovered] parameter names retained, placement for scratch registers
{
    std::string path = name;  // [CHOSEN, not recovered] copy syntax follows readFile
    fixPathDelimiters(path, '/');

    const std::string& writePath = m_pathList.front();  // [CHOSEN, not recovered] front accessor for first list node
    const std::string rootPrefix("@ROOT@");  // [CHOSEN, not recovered] const local form retained
    const std::string homePrefix("@HOME@");  // [CHOSEN, not recovered] const local form retained

    if ((!writePath.empty() && compareIgnoreCase(writePath, path,  // [CHOSEN, not recovered] retain combined short circuit test
                                                 static_cast<int>(writePath.size())) == 0)  // [CHOSEN, not recovered] explicit conversion follows findMergeDir
        || isPathAbsolute(path))  // [CHOSEN, not recovered] share return for both tests
    {
        out.assign(path);  // [CHOSEN, not recovered] explicit assign follows expandPath
        return;  // [CHOSEN, not recovered] early return for separate cleanup
    }

    if (path.find(rootPrefix) == 0)  // [CHOSEN, not recovered] prefix test follows expandPath
    {
        BF_ASSERT(m_fileSystem != 0);  // [CHOSEN, not recovered] removed diagnostic, text guessed
        out = m_fileSystem->getRootSubstitution() + path.substr(rootPrefix.size());  // [CHOSEN, not recovered] retain assignment and implicit substring length
        goUpInPath(out);  // [CHOSEN, not recovered] normalize in each substitution branch
    }
#if (defined(__APPLE__) || defined(BF2_LINUX_CLIENT)) && !DEDICATED  // [CHOSEN, not recovered] keep existing client path handling
    else if (path.find(homePrefix) == 0)  // [CHOSEN, not recovered] client branch absent from listing
    {
        std::string tail = path.substr(homePrefix.size());  // [CHOSEN, not recovered] retain client substring handling
        goUpInPath(tail);  // [CHOSEN, not recovered] retain client tail normalization
        out = m_fileSystem->getHomeSubstitution() + "/" + tail;  // [CHOSEN, not recovered] retain client separator and concatenation
        return;  // [CHOSEN, not recovered] retain client early return
    }
#else
    else if (path.find(homePrefix) == 0)  // [CHOSEN, not recovered] prefix test follows expandPath
    {
        BF_ASSERT(m_fileSystem != 0);  // [CHOSEN, not recovered] removed diagnostic, text guessed
        out = m_fileSystem->getHomeSubstitution() + path.substr(homePrefix.size());  // [CHOSEN, not recovered] retain assignment and implicit substring length
        goUpInPath(out);  // [CHOSEN, not recovered] normalize in each substitution branch
    }
#endif
    else  // [CHOSEN, not recovered] retain fallback as final else
    {
        out = writePath + path;  // [CHOSEN, not recovered] operator assignment for concatenated result
        goUpInPath(out);  // [CHOSEN, not recovered] separate normalization after fallback assignment
    }
}

std::string FileManager::stripModPath(const std::string& path)
/* RECON: different 33:66144 */ {
    std::string::size_type s = 0;
    std::string out = path;

    s = getLowerCase(path).find("mods/", s);
    if (s == std::string::npos)
        return out;

    s = getLowerCase(path).find("shaders");
    if (s == 0 || s == std::string::npos)            
        return out;

    out.erase(0, s);
    return out;
}

std::vector<IArchive*>* FileManager::findArchives(const std::string& dir)
{

    if (m_archives.empty() || dir.empty())
        return 0;

    std::string name = dir;
    name = stripModPath(dir);

    typedef std::map<std::string, std::vector<IArchive*>, NoCaseStringCompare> ArchiveMap;

    ArchiveMap::iterator it(0);
    std::vector<IArchive*>* found = 0;
    for (it = m_archives.begin(); it != m_archives.end(); ++it)
    {

        if (compareIgnoreCase(name, it->first, it->first.size()) != 0)
            continue;

        found = &it->second;
        break;
    }

    if (found && found->empty())
        return 0;

    return found;
}

void removeBf2ContentPart(std::string& path)  // [CHOSEN, not recovered] placement chosen for scratch registers
/* RECON: different 33:10633 */ {
    std::string::size_type p = 0;
    p = getLowerCase(path).find("bf2/content/", p);
    if (p == std::string::npos)
        return;

    Debug(DEBUGTYPE_6, "IO/File/FileManager.cpp", 70)
        << "should not use paths including bf2/content anymore, please fix file:" << path;

    path.erase(p, 12);                                      
}


static int stub_10(int*) /* RECON: stub 33:10633 */ { int a[40]; stub_10(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_10(a); } return x+y+z; }  
FileManager::FileManager()
    : m_refCount(1)
    , m_fileSystem(0)
     
    , m_fileResolveMode(0)
    , m_isLastFileOpenedFromArchive(false)
    , m_permitMountArchives(false)
{
     
     
    addPath(kRootOverloadReplacement);
}

 
FileManager::~FileManager()
/* RECON: different 33:22613 33:23335 33:57704 */ {
    unmountAllArchives();
    for (std::vector<IArchiveHandler*>::iterator it = m_archiveHandlers.begin();
         it != m_archiveHandlers.end(); ++it)
        (*it)->release();
     
     
    if (m_fileSystem)
        m_fileSystem->release();
}

 
void FileManager::removeArchiveHandler(IArchiveHandler* handler)
{
    for (std::vector<IArchiveHandler*>::iterator it = m_archiveHandlers.begin();
         it != m_archiveHandlers.end(); ++it)
    {
        if (*it == handler)
        {
            if (0)  // [CHOSEN, not recovered] dead block, compiled-out statement guessed
                Debug(DEBUGTYPE_6, "IO/File/FileManager.cpp", 214)
                    << "removing archive handler " << (*it)->getExtensions();
            (*it)->release();
            m_archiveHandlers.erase(it);
            break;
        }
    }
    updateArchiveExts();
}

 
bool FileManager::removeMergeDirectory(const std::string& path)
{
    std::list<MergeDirectory>::iterator it(0);
    for (it = m_mergeDirectories.begin();
         it != m_mergeDirectories.end(); it++)
    {
        if (equalsIgnoreCase(it->path, path))
        {
            m_mergeDirectories.erase(it);
            return true;
        }
    }
    return false;
}

 

static int stub_19(int*) /* RECON: stub 33:60550 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; a[4] = 0; a[5] = 0; a[6] = 0; a[7] = 0; stub_19(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_19(a); } return x+y+z; }  
bool FileManager::addPathOverload(const std::string& from, const std::string& to)
{
    std::string f = getFixPath(from, '/');

     
     
    if (f == "/")
        f = kRootOverloadReplacement;

    m_pathOverloads.insert(std::pair<const std::string, std::string>(f, getFixPath(to, '/')));
    return true;
}

bool FileManager::addMergeDirectory(const std::string&, const std::string&)
{
    Debug(DEBUGTYPE_6, "IO/File/FileManager.cpp", 873) << "Not used";
    return true;
}


IStream* FileManager::openwin32(const std::string& name, IFileSystem::FileMode mode,  // [CHOSEN, not recovered] names follow open, placement for scratch registers
                              IFileSystem::FileAccess access, unsigned int a6)  // [CHOSEN, not recovered] parameter names and qualification follow open
/* RECON: different 33:59721 */ {
    BF_ASSERT(m_fileSystem != 0);  // [CHOSEN, not recovered] removed diagnostic, text guessed
    if (mode != IFileSystem::FILEMODE_READ || access == 2 || access == 1)  // [CHOSEN, not recovered] combined condition and spelling follow open
    {
        std::string wp;  // [CHOSEN, not recovered] local name follows open
        getWritePath(name, wp);  // [CHOSEN, not recovered] implicit receiver follows open
        loadStat->incLoadCounter(1);
        IFileSystem* fs = m_fileSystem;  // [CHOSEN, not recovered] local pointer form follows open
        return fs->open(wp, mode, access, a6);  // [CHOSEN, not recovered] direct return follows open
    }

    std::string p = name;  // [CHOSEN, not recovered] copy syntax and name follow open
    std::list<std::string>::const_iterator it(0);  // [CHOSEN, not recovered] iterator declaration follows open
    for (it = m_pathList.begin(); it != m_pathList.end(); ++it)  // [CHOSEN, not recovered] loop form and prefix increment follow open
    {
        const std::string& base = *it;  // [CHOSEN, not recovered] named reference follows open
        std::string full;  // [CHOSEN, not recovered] local name follows open
        IFileSystem* baseSystem = m_fileSystem;  // [CHOSEN, not recovered] local pointer form follows open
        expandPath(p, base, &full, baseSystem);  // [CHOSEN, not recovered] named arguments follow open

        m_isLastFileOpenedFromArchive = false;
        IFileSystem* fs = m_fileSystem;  // [CHOSEN, not recovered] local pointer form follows open
        IStream* f = fs->open(full, mode, access, a6);  // [CHOSEN, not recovered] result declaration follows open
        if (f)  // [CHOSEN, not recovered] pointer test spelling follows open
        {
            loadStat->setCurrentFile(full);  // [CHOSEN, not recovered] local name follows open
            loadStat->incLoadCounter(1);
            return f;  // [CHOSEN, not recovered] early return follows open
        }
    }
    return 0;  // [CHOSEN, not recovered] null spelling follows open
}


IArchive* FileManager::mountArchive(const std::string& archiveName,
                                    const std::string& mountPath,
                                    bool contentCheck)
/* RECON: different 33:29764 */ {
    typedef std::map<std::string, std::vector<IArchive*>, NoCaseStringCompare> ArchiveMap;

     
    if (!m_permitMountArchives)
    {
        Debug(DEBUGTYPE_1, "IO/File/FileManager.cpp", 818, __FUNCTION__)
            << "not supported in runtime";
        return 0;
    }

     
    const std::string resolved = fileExistsEx(archiveName, true);
    if (resolved.empty())
        return 0;

     
    for (ArchiveMap::iterator it = m_archives.begin(); it != m_archives.end(); ++it)
    {
        for (ArcIter a = it->second.begin(); a != it->second.end(); ++a)
        {
            if (compareIgnoreCase(static_cast<ZipArchive*>(*a)->getFilename().c_str(),
                                  resolved.c_str()) == 0)
                return 0;
        }
    }

     
    const std::string lower = getLowerCase(archiveName);
    IArchive* arc = 0;
    for (std::list<std::string>::const_iterator it = m_pathList.begin();
         it != m_pathList.end(); ++it)
    {
        arc = openArchive(*it + lower, 0, true);
        if (arc)
            break;
    }
    if (!arc)
        return 0;

     
    static_cast<ZipArchive*>(arc)->setContentCheck(contentCheck);

    const std::string key = getFixPath(getLowerCase(mountPath), '/');
    static_cast<ZipArchive*>(arc)->setPath(key);

    ArchiveMap::iterator slot = m_archives.find(key);
    if (slot == m_archives.end())
        m_archives[key] = std::vector<IArchive*>(1, arc);
    else
        slot->second.push_back(arc);

    return arc;
}

 
IStream* FileManager::open(const std::string& name, IFileSystem::FileMode mode,
                         IFileSystem::FileAccess access, unsigned int a6)
{
    BF_ASSERT(m_fileSystem != 0);  // [CHOSEN, not recovered] compiled-out statement, only its frame space proven
    if (mode != IFileSystem::FILEMODE_READ || access == 2 || access == 1)
    {
        std::string wp;
        getWritePath(name, wp);
        loadStat->incLoadCounter(1);
        IFileSystem* fs = m_fileSystem;
        return fs->open(wp, mode, access, a6);
    }


    m_isLastFileOpenedFromArchive = false;

    {
        std::string path = stripModPath(name);
        IFileSystem* fs = m_fileSystem;
        expandPath(path, kRootOverloadReplacement, &path, fs);
        goUpInPath(path);
        removeBf2ContentPart(path);

        const std::string dir = getFixPath(extractFilePath(path, '/'), '/');

        std::vector<IArchive*>* arcs = findArchives(dir);
        if (arcs)
        {
            ArcIter a(0);
            for (a = arcs->begin(); a != arcs->end(); ++a)
            {
                IStream* f = (*a)->open(path, mode, access, a6);
                if (f)
                {
                    loadStat->setCurrentFile(path);
                    loadStat->incLoadCounter(1);
                    m_isLastFileOpenedFromArchive = true;
                    return f;
                }
            }
        }
    }



    if (m_fileResolveMode == 1)
    {
        if (name.find("@HOME@") == std::string::npos &&
            name.find("@ROOT@") == std::string::npos &&
            name.find("png")    == std::string::npos)
            return 0;
    }

     
    std::string p = name;
    std::list<std::string>::const_iterator it(0);
    for (it = m_pathList.begin(); it != m_pathList.end(); ++it)
    {
        const std::string& base = *it;
        std::string full;
        IFileSystem* baseSystem = m_fileSystem;
        expandPath(p, base, &full, baseSystem);

        m_isLastFileOpenedFromArchive = false;
        IFileSystem* fs = m_fileSystem;
        IStream* f = fs->open(full, mode, access, a6);
        if (f)
        {
            loadStat->setCurrentFile(full);
            loadStat->incLoadCounter(1);
            return f;
        }
    }

    return 0;
}


std::string FileManager::fileExistsEx(const std::string& name, bool skipArchives)
{
    BF_ASSERT(m_fileSystem != 0);  // [CHOSEN, not recovered] removed diagnostic, text guessed
    std::string path = name;
    removeBf2ContentPart(path);

    if (path.empty())
        return getEmptyString();

    loadStat->incExistsCounter();

    {
        std::string stripped = stripModPath(path);
        goUpInPath(stripped);
        const std::string dir = getFixPath(extractFilePath(stripped, '/'), '/');

        if (!skipArchives)
        {
            std::vector<IArchive*>* arcs = findArchives(dir);
            if (arcs)
            {
                for (ArcIter a = arcs->begin(); a != arcs->end(); ++a)
                {
                    if ((*a)->fileExists(stripped))
                        return stripped;
                }
            }
        }
    }

    std::list<std::string>::const_iterator it(0);  // [CHOSEN, not recovered] declaration form of iterator chosen
    for (it = m_pathList.begin(); it != m_pathList.end(); ++it)
    {
        std::string full;
        IFileSystem* baseSystem = m_fileSystem;  // [CHOSEN, not recovered] local name as in open
        expandPath(path, *it, &full, baseSystem);
        goUpInExpandedPath(full);

        IFileSystem* fs = m_fileSystem;  // [CHOSEN, not recovered] local name as in open
        if (fs->fileExists(full))
            return full;
    }

    return getEmptyString();
}


 
 
IBase* FileManager::create(unsigned int iid, IBase* outer)  // [CHOSEN, not recovered] placement chosen for scratch registers
{
    if (outer)                                   
        return 0;

    FileManager* p = new FileManager;            

    IBase* result = (IBase*)p->queryInterface(iid);
    if (!result)
        p->release();

    return result;
}


std::string FileManager::fileExistsEx2(const std::string& name)  // [CHOSEN, not recovered] placement chosen for scratch registers
{
    BF_ASSERT(m_fileSystem != 0);  // [CHOSEN, not recovered] removed diagnostic, text guessed
    std::string path = name;  // [CHOSEN, not recovered] copy syntax follows fileExistsEx
    removeBf2ContentPart(path);
    if (path.empty())  // [CHOSEN, not recovered] empty test spelling follows fileExistsEx
        return getEmptyString();

#if defined(_WIN32)  // [CHOSEN, not recovered] retain existing Windows platform split
    char currentDirectory[260];  // [CHOSEN, not recovered] Windows buffer size absent from listing
    GetCurrentDirectoryA(260, currentDirectory);  // [CHOSEN, not recovered] existing Windows call and length retained
#else
    char currentDirectory[4097];  // [CHOSEN, not recovered] buffer sized to getcwd argument
    getcwd(currentDirectory, 4097);
#endif
    loadStat->incExistsCounter();

    std::string stripped = path;  // [CHOSEN, not recovered] copy syntax follows path initialization
    goUpInPath(stripped);
    const std::string directory = getFixPath(extractFilePath(stripped, '/'), '/');  // [CHOSEN, not recovered] const local follows fileExistsEx
    std::vector<IArchive*>* archives = findArchives(directory);
    if (archives)  // [CHOSEN, not recovered] pointer test spelling follows fileExistsEx
    {
        for (ArcIter it = archives->begin(); it != archives->end(); ++it)  // [CHOSEN, not recovered] iterator form follows fileExistsEx
            if ((*it)->fileExists(stripped))
                return stripped;
    }

    std::list<std::string>::const_iterator it(0);  // [CHOSEN, not recovered] iterator declaration follows fileExistsEx
    for (it = m_pathList.begin(); it != m_pathList.end(); ++it)  // [CHOSEN, not recovered] prefix increment follows fileExistsEx
    {
        std::string full;
        IFileSystem* baseSystem = m_fileSystem;  // [CHOSEN, not recovered] local name follows fileExistsEx
        expandPath(path, *it, &full, baseSystem);
        goUpInExpandedPath(full);  // [CHOSEN, not recovered] retain wrapper for client paths

        IFileSystem* fs = m_fileSystem;  // [CHOSEN, not recovered] local name follows fileExistsEx
        if (fs->fileExists(full))
            return full;
    }
    return getEmptyString();
}


bool FileManager::fileExists(const std::string& name)
{
    std::string path = fileExistsEx(name, false);
    if (path.empty())
        return false;
    return true;
}


IArchive* FileManager::openArchive(const std::string& file, int, bool flag)  // [CHOSEN, not recovered] placement chosen for scratch registers
/* RECON: unverified */ {
    const std::string fileExt = getUpperCase(extractFileExt(file));

    for (std::vector<IArchiveHandler*>::const_iterator it = m_archiveHandlers.begin();
         it != m_archiveHandlers.end(); ++it)
    {
        const std::string handlerExts = getUpperCase((*it)->getExtensions());

        if (handlerExts.find_first_of(fileExt) != std::string::npos)
        {
            IArchive* archive = (*it)->open(file, m_fileSystem, flag);
            if (archive)
                return archive;
        }
    }
    return 0;
}


bool FileManager::removePathOverload(const std::string& from, const std::string& to)  // [CHOSEN, not recovered] placement chosen for scratch registers
{
    typedef std::multimap<std::string, std::string, NoCaseStringCompare> PathOverloads;
    std::string fixedFrom = getFixPath(from, '/');
    if (fixedFrom.compare("/") == 0)
        fixedFrom.assign(kRootOverloadReplacement);
    const std::string fixedTo = getFixPath(to, '/');
    PathOverloads::iterator i(0);
    for (i = m_pathOverloads.begin(); i != m_pathOverloads.end(); i++)
    {
        if (equalsIgnoreCase(i->first, fixedFrom) && equalsIgnoreCase(i->second, fixedTo))
        {
            m_pathOverloads.erase(i);
            return true;
        }
    }
    return false;
}

 
static int stub_25(int*) /* RECON: stub 33:37881 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; a[4] = 0; a[5] = 0; a[6] = 0; a[7] = 0; a[8] = 0; a[9] = 0; stub_25(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_25(a); } return x+y+z; }  
bool FileManager::readFile(const std::string& name, void* buffer, unsigned int size,
                           unsigned int& bytesRead)
{
    std::string path = name;
    fixPathDelimiters(path, '/');

    IFileSystem* fs = m_fileSystem;
    expandPath(path, kRootOverloadReplacement, &path, fs);
    goUpInPath(path);

    const std::string dir = getFixPath(extractFilePath(path, '/'), '/');

     
    std::vector<IArchive*>* arcs = findArchives(dir);
    if (arcs)
    {
        ArcIter a(0);
        for (a = arcs->begin(); a != arcs->end(); ++a)
        {
            if ((*a)->readFile(path, buffer, size, bytesRead))
            {
                loadStat->incLoadCounter(1);
                return true;
            }
        }
    }

     
    std::list<std::string>::const_iterator it(0);
    for (it = m_pathList.begin(); it != m_pathList.end(); ++it)
    {
        std::string full;
        full = *it + path;
        IFileSystem* fs = m_fileSystem;
        if (fs->readFile(full, buffer, size, bytesRead))
        {
            loadStat->incLoadCounter(1);
            return true;
        }
    }
    return false;
}

 
void FileManager::addPath(const std::string& path)
{
    const std::string fixed = getFixPath(path, '/');
    m_pathList.push_front(fixed);
}


void FileManager::setBaseSystem(IFileSystem* fs)
{
    if (m_fileSystem)
    {
        m_fileSystem->release();
        m_fileSystem = 0;
    }

    m_fileSystem = fs;
    if (fs)
    {
        fs->init();
        m_fileSystem->addRef();
    }
}

 
void FileManager::findAllMatchingArchives(const std::string& pattern,
                                          std::vector<std::vector<IArchive*>*>& out) const
/* RECON: unverified */ {
    if (pattern.empty())
        return;

     
    std::string up = pattern;
    goUpInPath(up);

    typedef std::map<std::string, std::vector<IArchive*>, NoCaseStringCompare> ArchiveMap;

     
    ArchiveMap& archives = const_cast<ArchiveMap&>(m_archives);

     
    for (ArchiveMap::iterator it = archives.begin(); it != archives.end(); ++it)
    {
        if (compareIgnoreCase(it->first, pattern, static_cast<int>(it->first.size())) == 0)
            out.push_back(&it->second);
    }

     
    for (ArchiveMap::iterator it = archives.begin(); it != archives.end(); ++it)
    {
        if (pattern.size() == it->first.size())
            continue;                                    

        if (compareIgnoreCase(it->first, pattern, static_cast<int>(pattern.size())) == 0)
            out.push_back(&it->second);
    }
}

 
void FileManager::addArchiveHandler(IArchiveHandler* h)
/* RECON: different 33:58100 */ {
    m_archiveHandlers.push_back(h);       

    h->addRef();
    updateArchiveExts();
}


void FileManager::updateArchiveExts()
{
    std::vector<IArchiveHandler*>::const_iterator h;
    m_archiveExtensions.erase();

    for (h = m_archiveHandlers.begin(); h != m_archiveHandlers.end(); ++h)
        m_archiveExtensions.append((*h)->getExtensions() + " ");

    setUpperCase(m_archiveExtensions);
}

 
void FileManager::removePath(const std::string& path)
/* RECON: different 33:22435 */ {
    const std::string fixed = getFixPath(path, '/');
    std::list<std::string>::iterator it;

    for (it = m_pathList.begin(); it != m_pathList.end(); ++it)
    {
        if (*it == fixed)                        
        {
            m_pathList.erase(it);
            break;
        }
    }
}


void FileManager::destroyArchive(IArchive* archive)
/* RECON: unverified */ {
    delete archive;
}

bool FileManager::unmountArchive(const std::string& name)
/* RECON: different 33:14764 */ {
    typedef std::map<std::string, std::vector<IArchive*>, NoCaseStringCompare> ArchiveMap;

     
    if (name[0] == '*')
    {
        const std::string needle = getLowerCase(name.substr(1));

        for (ArchiveMap::iterator it = m_archives.begin(); it != m_archives.end(); ++it)
        {
            for (std::vector<IArchive*>::iterator a = it->second.begin(); a != it->second.end(); )
            {
                const std::string n = getLowerCase(static_cast<ZipArchive*>(*a)->getFilename());
                if (n.find(needle) != std::string::npos)
                {
                    (*a)->release();                     
                    a = it->second.erase(a);
                }
                else
                {
                    ++a;
                }
            }
        }
        return true;                                      
    }

     
    for (std::list<std::string>::const_iterator p = m_pathList.begin();
         p != m_pathList.end(); ++p)
    {
        for (ArchiveMap::iterator it = m_archives.begin(); it != m_archives.end(); ++it)
        {
            for (std::vector<IArchive*>::iterator a = it->second.begin();
                 a != it->second.end(); ++a)
            {
                if (compareIgnoreCase(static_cast<ZipArchive*>(*a)->getFilename().c_str(),
                                      (*p + name).c_str()) == 0)
                {
                    destroyArchive(*a);                   
                    it->second.erase(a);
                    return true;
                }
            }
        }
    }
    return false;
}

 
void FileManager::unmountAllArchives()
/* RECON: different 33:17390 */ {
    typedef std::map<std::string, std::vector<IArchive*>, NoCaseStringCompare> ArchiveMap;

    for (ArchiveMap::iterator it = m_archives.begin(); it != m_archives.end(); ++it)
    {
        for (std::vector<IArchive*>::iterator a = it->second.begin(); a != it->second.end(); ++a)
        {
            if (*a)
                destroyArchive(*a);                       
        }
        it->second.clear();
    }

    if (!m_archives.empty())
        m_archives.clear();         
}

 
void FileManager::getAllArchives(std::vector<IArchive*>& out)
/* RECON: unverified */ {
    typedef std::map<std::string, std::vector<IArchive*>, NoCaseStringCompare> ArchiveMap;

    for (ArchiveMap::const_iterator it = m_archives.begin(); it != m_archives.end(); ++it)
        for (ArcIter a = it->second.begin(); a != it->second.end(); ++a)
            out.push_back(*a);
}

 
bool FileManager::compareFileTime(const std::string& a, const std::string& b)
/* RECON: different 33:37627 */ {
    FileInfo ia, ib;

    if (!getFileInfo(a, ia) || !getFileInfo(b, ib))
        return false;

    const unsigned long long ta = *(const unsigned long long*)&ia.lastWriteTimeLow;
    const unsigned long long tb = *(const unsigned long long*)&ib.lastWriteTimeLow;
    return ta >= tb;
}


bool FileManager::getFullFileName(std::string&  )
{
    Debug(DEBUGTYPE_7, "IO/File/FileManager.cpp", 723)
        << "getFullFileName not impl";
    return false;
}

 
bool FileManager::deleteFile(const std::string& name)
{
    std::string wp;
    getWritePath(name, wp);
    IFileSystem* fs = m_fileSystem;
    return fs->deleteFile(wp);
}

bool FileManager::moveFile(const std::string& from, const std::string& to)
{
    std::string wpFrom, wpTo;
    getWritePath(from, wpFrom);
    getWritePath(to,   wpTo);
    IFileSystem* fs = m_fileSystem;
    return fs->moveFile(wpFrom, wpTo);
}

bool FileManager::copyFile(const std::string& from, const std::string& to, bool overwrite)
{
    std::string wpFrom, wpTo;
    getWritePath(from, wpFrom);
    getWritePath(to,   wpTo);
    IFileSystem* fs = m_fileSystem;
    return fs->copyFile(wpFrom, wpTo, overwrite);
}

bool FileManager::writeFile(const std::string& name, const void* buffer, unsigned int size,
                            bool append)
{
    std::string wp;
    getWritePath(name, wp);
    loadStat->incLoadCounter(1);
    IFileSystem* fs = m_fileSystem;
    return fs->writeFile(wp, buffer, size, append);
}


bool FileManager::getFileInfo(const std::string& name, FileInfo& out)
{
    {
        const std::string stripped = stripModPath(name);

        std::string dir = getFixPath(extractFilePath(stripped, '/'), '/');
        goUpInPath(dir);
        removeBf2ContentPart(dir);

        loadStat->setCurrentFile(stripped);

        std::vector<IArchive*>* arcs = findArchives(dir);
        if (arcs)
        {
            ArcIter a(0);
            for (a = arcs->begin(); a != arcs->end(); ++a)
            {
                if ((*a)->getFileInfo(stripped, out))
                {
                    out.name = stripped;
                    return true;
                }
            }
        }
    }

    std::list<std::string>::const_iterator it(0);
    for (it = m_pathList.begin(); it != m_pathList.end(); ++it)
    {
        std::string full;
        IFileSystem* baseSystem = m_fileSystem;
        expandPath(name, *it, &full, baseSystem);

        IFileSystem* fs = m_fileSystem;
        if (fs->getFileInfo(full, out))
            return true;
    }
    return false;
}

 
int FileManager::findFiles(const std::string& pattern, bool recursive,
                           std::list<FileInfo>& out)
/* RECON: different 33:67811 */ {
    if (pattern.empty())
        return 0;

    out.clear();

    std::string path = pattern;
    fixPath(path, '/');
    loadStat->incExistsCounter();

     
     
     
     
    std::vector<std::vector<IArchive*>*> matching;
    findAllMatchingArchives(pattern, matching);

     
    Hash<std::string, bool, StringHashNoCaseHashFunc> seen(3011);

    const std::string stripped = stripModPath(path);
    std::list<FileInfo> scratch;

     
    for (std::vector<std::vector<IArchive*>*>::const_iterator m = matching.begin();
         m != matching.end(); ++m)
    for (std::vector<IArchive*>::const_iterator a = (*m)->begin(); a != (*m)->end(); ++a)
    {
        (*a)->findFiles(stripped, recursive, scratch);

        for (std::list<FileInfo>::const_iterator f = scratch.begin(); f != scratch.end(); ++f)
        {
            if (!seen.exists(f->name))
            {
                seen.insert(f->name, true);
                out.push_back(*f);
            }
        }
        scratch.clear();
    }

     
    if (out.empty() && matching.empty())
    {
        for (std::list<std::string>::const_iterator it = m_pathList.begin();
             it != m_pathList.end(); ++it)
        {
            std::string full;
            std::string p = path;
            expandPath(p, *it, &full, m_fileSystem);
            goUpInExpandedPath(full);

            m_fileSystem->findFiles(full, recursive, scratch);

            for (std::list<FileInfo>::const_iterator f = scratch.begin(); f != scratch.end(); ++f)
            {
                if (!seen.exists(f->name))
                {
                    seen.insert(f->name, true);
                    out.push_back(*f);
                }
            }
            scratch.clear();
        }
    }

    return static_cast<int>(out.size());        
}


 
 
void FileManager::addRef()
{
    ++m_refCount;
}


int FileManager::getRef()
{
    return m_refCount;
}

 
int FileManager::release()
{
    int remaining = m_refCount; --remaining; m_refCount = remaining;

    if (remaining == 0 && this != 0)
    {
        delete this;
         
         
    }

    return remaining;
}

 
 
 
 
void* FileManager::queryInterface(unsigned int iid) const
/* RECON: different 33:66330 */ {
     
     
    FileManager* self = const_cast<FileManager*>(this);
    if (iid == IID_IBase || iid == IID_IFileSystem)
        return self;
    return iid == IID_IFileManager ? self : 0;
}


IFileSystem* FileManager::getBaseSystem()
{
    return m_fileSystem;             
}


int FileManager::getFileResolveMode() const
{
    return m_fileResolveMode;        
}

 
void FileManager::setFileResolveMode(int mode)
/* RECON: unverified */ {
    m_fileResolveMode = mode;
}


bool FileManager::isLastFileOpenedFromArchive() const
{
    return m_isLastFileOpenedFromArchive;    
}

 
 
void FileManager::permitMountArchives(bool permit)
{
    m_permitMountArchives = permit;          
}

 
 
 
bool FileManager::hasMountedArchives() const
{
    return m_archives.size() != 0;
}

 
void FileManager::update()
{
    IFileSystem* fs = m_fileSystem;
    if (fs != 0)
    {
        fs->update();
         
    }
}

 
void* FileManager::getPathList() const
{
     
    return const_cast<std::list<std::string>*>(&m_pathList);
}

 
 
 
void FileManager::removeAllPaths()
{
     
     
     
    m_pathList.clear();
}

 
const std::string& FileManager::getHomeSubstitution() const
/* RECON: different 33:41622 */ {
    if (m_fileSystem == 0)
        return getEmptyString();
    return m_fileSystem->getHomeSubstitution();

    return getEmptyString();
}

const std::string& FileManager::getRootSubstitution() const
/* RECON: different 33:36536 */ {
    if (m_fileSystem == 0)
        return getEmptyString();
    return m_fileSystem->getRootSubstitution();

    return getEmptyString();
}

 
void FileManager::setModPaths(std::vector<std::string> paths)
{
    (void)paths;
}
}  
}  
}  
/* RECON: missing 33:39738 dice::hfe::Hash::exists */
/* RECON: missing 33:64592 dice::hfe::io::IFileSystem::init */
