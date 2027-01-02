/* RECON: partial 33:4664 */ #line 1 "IO/File/FileChangeManager.cpp"
 

#include "FileChangeManager.h"

#include "../../Core/Ids.h"           
#include "../../Core/StringUtil.h"    
                                      
#include "../../Core/System.h"        
#include "FileManager.h"
#include <stdio.h> // [CHOSEN, not recovered] for sprintf in the assert stand-ins
namespace dice {
namespace hfe {
namespace io {

 
 
FileChangeManager::FileChangeManager()
    : m_refCount(1)
    , m_initialised(false)
    , m_dirty(false)
    , m_delayTime(0.1f)          
    , m_enable(false)
{
}

 
 
FileChangeManager::~FileChangeManager()
{
    removeAll();
}

 

 
 
std::string FileChangeManager::addListener(IFileChangeListener* listener,
                                           const std::string&   fileName,
                                           unsigned int         userData)
{
    while (false) { char text[288]; char part[32]; sprintf(text, "%s(%d): %s %s", __FILE__, __LINE__, part, "listener"); } // [CHOSEN, not recovered] stands for compiled-out assert, 320 stack bytes
    if (!m_initialised)
        init();

    if (fileName.empty())
        return "";


    std::string full;
    if ((full = fileManager->fileExistsEx(fileName, false)) == "")
        return "";

    fixPathDelimiters(full, '/');

    std::string dir = getFixPath(extractFilePath(full, '/'), '/');
    if (!dir.empty())
        dir = std::string(dir, 0, dir.size() - 1);       

    if (!addPath(dir))
        return "";

    while (false) { char text[288]; char part[32]; sprintf(text, "%s(%d): %s %s", __FILE__, __LINE__, part, "dir"); } // [CHOSEN, not recovered] stands for compiled-out assert, 320 stack bytes

    std::vector<File>& files = m_files[dir];
    files.resize(files.size() + 1);

    File& f    = files.back();
    f.name     = extractFileName(full);    
    f.userData = userData;
    f.time     = getFileTime(full);
    f.listener = listener;

    listener->addRef();
    m_dirty = true;

    return full;
}


bool FileChangeManager::removeListener(IFileChangeListener* listener, const std::string& fileName)
{
    while (false) { char text[288]; char part[32]; sprintf(text, "%s(%d): %s %s", __FILE__, __LINE__, part, "listener"); } // [CHOSEN, not recovered] removed diagnostic, text guessed
    if (fileName.empty())
    {
        for (Files::iterator d = m_files.begin(); d != m_files.end(); ++d)
        {
            std::vector<File>::iterator f = d->second.begin();
            while (f != d->second.end()) // [CHOSEN, not recovered] while form of loop inferred
            {
                if (listener == f->listener) // [CHOSEN, not recovered] positive test and operand order inferred
                {
                    IFileSystem* base = fileManager->getBaseSystem();
                    IDirectoryChangeNotifier* notifier = static_cast<IDirectoryChangeNotifier*>(
                        static_cast<IBase*>(base->queryInterface(IID_IDirectoryChangeNotifier))); // [CHOSEN, not recovered] cast through IBase gives branch layout
                    if (notifier)
                        notifier->removeListener(this);

                    f->listener->release();
                    d->second.erase(f);
                    f = d->second.begin(); // [CHOSEN, not recovered] restart form guessed, loop shape fits
                }
                else
                    ++f;
            }
        }
        return true;
    }

     
    std::string dir = extractFilePath(fileName, '/');
    if (!dir.empty())
        dir = std::string(dir, 0, dir.size() - 1);

    Files::iterator d = m_files.find(dir);
    if (d == m_files.end())
    {
        while (false) { char text[272]; char part[32]; sprintf(text, "%s(%d): %s %s", __FILE__, __LINE__, part, "d != m_files.end()"); } // [CHOSEN, not recovered] removed diagnostic, text and buffer sizes guessed
        return false;
    }

    bool removed = false;

    for (std::vector<File>::iterator f = d->second.begin(); f != d->second.end(); ++f)
    {
        if (listener != f->listener)
            continue;


        if (!fileName.empty() && !equalsIgnoreCase(extractFileName(fileName), f->name))
            continue;

        f->listener->release();
        d->second.erase(f);
        m_dirty = true;
        removed = true;
        break;                   
    }

    return removed;
}

 
 
bool FileChangeManager::removeListener(IFileChangeListener* listener)
{
    return removeListener(listener, std::string(""));
}

 
void FileChangeManager::removeAll()
{
    Files::iterator d;
    for (d = m_files.begin(); d != m_files.end(); ++d)
    {
        for (std::vector<File>::iterator f = d->second.begin(); f != d->second.end(); ++f)
            f->listener->release();
    }

    m_files.clear();
    m_dirty = true;
}

 

static int stub_6(int*) /* RECON: stub 33:38180 */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; stub_6(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_6(a); } return x+y+z; }  
void FileChangeManager::setDelayTime(float seconds)
{
    m_delayTime = seconds;
}


float FileChangeManager::getDelayTime()
{
    return m_delayTime;
}


void FileChangeManager::update()
{
    if (!m_enable)
        return;

    float now = static_cast<float>(g_system->getExactTime());

    for (std::vector<DirChange>::iterator it = m_dirChanges.begin(); it != m_dirChanges.end(); ++it)
    {
        if (now > it->time + m_delayTime)
        {
            processChange(it->dir);
            m_dirChanges.erase(it);
            return;
        }
    }
}


void FileChangeManager::onDirectoryChange(const std::string& dir, bool  , unsigned int  )
{
    if (m_dirChanges.size() > 10)                
        return;

    float now = static_cast<float>(g_system->getExactTime());

    for (std::vector<DirChange>::iterator it = m_dirChanges.begin(); it != m_dirChanges.end(); ++it)
    {
        if (equalsIgnoreCase(it->dir, dir))
        {
            it->time = now;                      
            return;
        }
    }

    DirChange change;
    change.dir  = dir;
    change.time = now;
    m_dirChanges.push_back(change);
}

 
void FileChangeManager::processChange(const std::string& dir)
{
    std::string path = getFixPath(dir, '/');
    if (!path.empty() && path[path.size() - 1] == '/')
        path = std::string(path, 0, path.size() - 1);

    m_dirty = false;

restart:
    Files::iterator d = m_files.find(path);
    if (d == m_files.end())
        return;

    std::vector<File>& files = d->second;

    for (std::vector<File>::iterator f = files.begin(); f != files.end(); ++f)
    {
             
             
        long long now = getFileTime(path + "/" + f->name);
        if (f->time == now)
            continue;

        f->time = now;

        std::string full = path + "/" + f->name;

        if (allowFileChange(full))
            f->listener->onFileChange(full, f->userData);

        if (m_dirty)
        {
            m_dirty = false;
            goto restart;
        }
    }
}

 
 
void FileChangeManager::init()
{
    m_initialised = true;
}

 
bool FileChangeManager::addPath(const std::string& path)
{
    for (std::vector<std::string>::iterator it = m_paths.begin(); it != m_paths.end(); ++it)
    {
        if (equalsIgnoreCase(*it, path))
            return true;
    }

    IFileSystem* base = fileManager->getBaseSystem();
    IDirectoryChangeNotifier* notifier = static_cast<IDirectoryChangeNotifier*>(
        base->queryInterface(IID_IDirectoryChangeNotifier));
    if (!notifier)
        return false;

     
    if (!notifier->addListener(this, path, false, 16))
        return false;

    m_paths.push_back(path);
    return true;
}

 

 
 
 
 
long long FileChangeManager::getFileTime(const std::string& name)
{
    FileInfo info;

    if (fileManager->getFileInfo(name, info))
        return *(long long*)&info.lastWriteTimeLow;

    return 0;
}

 
void FileChangeManager::setEnable(bool enable)
{
    m_enable = enable;
}

 
 
bool FileChangeManager::getEnable()
{
    return m_enable;
}

 
void FileChangeManager::addRef()
{
    ++m_refCount;
}

 
 
int FileChangeManager::getRef()
{
    return m_refCount;
}

 
int FileChangeManager::release()
{
    int count = m_refCount;
    --count;
    m_refCount = count;

    if (count == 0 && this)
        delete this;

    return count;
}

 
void* FileChangeManager::queryInterface(unsigned int iid) const
/* RECON: different 33:49353 */ {
    FileChangeManager* self = const_cast<FileChangeManager*>(this);

    if (iid == dice::hfe::IID_IBase || iid == IID_IFileChangeManager)
        return static_cast<IFileChangeManager*>(self);

    if (iid == IID_IDirectoryChangeListener)
        return static_cast<IDirectoryChangeListener*>(self);

    return 0;
}

 
 
bool FileChangeManager::allowFileChange(const std::string&  )
{
    return true;
}

 
 
IBase* FileChangeManager::create(unsigned int iid, IBase* outer)
{
    if (outer)                                   
        return 0;

    FileChangeManager* p = new FileChangeManager;     

    IBase* result = (IBase*)p->queryInterface(iid);
    if (!result)
        p->release();

    return result;
}

}  
}  
}  
static int stub_end(int*) /* RECON: stub */ { int a[40]; a[0] = 0; a[1] = 0; a[2] = 0; a[3] = 0; a[4] = 0; stub_end(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_end(a); } return x+y+z; }
