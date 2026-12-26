/* RECON: partial 33:4682 */ #line 1 "IO/File/ZipArchive.cpp"
 

#include "ZipArchive.h"

#include "../../Core/Debug.h"        
#include "../../Core/Ids.h"          
#include "../../Core/SmartItf.h"     
#include "../../Core/StringUtil.h"   
                                     
                                     
#include "../Stream/MemStream.h"     

#include <cstring>                   
#include <iostream>
#if defined(BF2_LINUX_CLIENT) && !DEDICATED
#include "../../Platform/Linux/ClientFilePaths.h"
#endif

namespace dice {
namespace hfe {
namespace io {

// SmartItf needs an IID object with external linkage as template argument.
extern const unsigned int IID_IMemStreamExtern = IID_IMemStream;

 
ZipArchive::ZipArchive(ZipArchiveHandler& handler)
    : m_refCount(1)              
    , m_handler(&handler)        
    , m_filename()               
    , m_path()                   
    , m_string14()               
    , m_entries()                
    , m_freeHandles()            
    , m_handles()                
    , m_contentCheck(true)       
{
    BF_ASSERT(m_handler);
    m_handler->addRef();
}

 
ZipArchive::~ZipArchive()
/* RECON: different 33:19882 33:24690 33:39723 */ {
    m_handler->release();
}

 

void ZipArchive::addRef() { ++m_refCount; }
int  ZipArchive::getRef() { return m_refCount; }

 
int ZipArchive::release()
{
    int remaining = m_refCount; --remaining; m_refCount = remaining;
    if (remaining == 0)
        delete this;
    return remaining;
}

 
void* ZipArchive::queryInterface(unsigned int iid) const
{
    if (iid == IID_IBase)
        return (void*)this;
    if (iid == IID_IFileSystem)
        return (void*)this;
    if (iid == IID_IArchive)
        return (void*)this;
    return 0;
}

 

 
ZipArchive::FileHandle::FileHandle()
    : fileHandle(0)
    , buffer(0)
{
}

 
ZipArchive::FileHandle::~FileHandle()
{
    if (fileHandle)
        unzClose(fileHandle);
    if (buffer)
        delete[] buffer;
}

 
 
bool ZipArchive::FileHandle::init(const std::string& archiveName)
/* RECON: different 33:63176 */ {
    char frame[0x160];
#if defined(BF2_LINUX_CLIENT) && !DEDICATED
     
     
    std::string physicalName = archiveName;
    linuxclient::resolveClientPath(physicalName);
    fileHandle = unzOpen(physicalName.c_str());
#else
    fileHandle = unzOpen(archiveName.c_str());
#endif
    if (!fileHandle)
        return false;

    buffer = new char[0x10000];
    return true;
}

 

 
 
 
 
ZipArchive::FileHandle* ZipArchive::openFileHandle()
{
    if (m_freeHandles.empty())
    {
        m_handles.push_front(FileHandle());
        FileHandle& fresh = m_handles.front();

        if (!fresh.init(m_filename))
        {
            m_handles.pop_front();
            return 0;
        }

        m_freeHandles.push_front(&fresh);
    }

    FileHandle* handle = m_freeHandles.front();
    m_freeHandles.pop_front();
    return handle;
}

 
 
void ZipArchive::closeFileHandle(FileHandle* handle)
{
    if (handle)
    {
        unzCloseCurrentFile(handle->fileHandle);
        m_freeHandles.push_front(handle);
    }
}

static int stub_11(int*) /* RECON: stub 33:17474 */ { int a[40]; a[0] = 0; stub_11(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_11(a); } return x+y+z; }  
bool ZipArchive::compareFileTime(const std::string&  , const std::string&  )
{
    Debug(DEBUGTYPE_6, "IO/File/ZipArchive.cpp", 271) << "ZIP findFiles not impl yet";
    return false;
}

static int stub_12(int*) /* RECON: stub 33:40607 */ { int a[40]; a[0] = 0; stub_12(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_12(a); } return x+y+z; }  
bool ZipArchive::getFullFileName(std::string&  )
{
    Debug(DEBUGTYPE_6, "IO/File/ZipArchive.cpp", 295) << "ZIP findFiles not impl yet";
    return false;
}

 
 
bool ZipArchive::open(const std::string& file, IFileSystem*  , bool  )
/* RECON: different 33:45989 */ {
    m_filename.assign(file);

    FileHandle* handle = openFileHandle();
    if (!handle)
        return false;

    BF_ASSERT(handle->fileHandle);
    const bool ok = readEntries(handle);
    if (!ok)
        Debug(DEBUGTYPE_6, "IO/File/ZipArchive.cpp", 395) << "couldn't read entries from " << file;

    closeFileHandle(handle);
    return ok;
}

 
 
bool ZipArchive::readEntries(FileHandle* handle)
/* RECON: different 33:65184 */ {
    unz_global_info globalInfo;
    if (unzGetGlobalInfo(handle->fileHandle, &globalInfo) != UNZ_OK)
        return false;

    char nameBuffer[0x1000];

    for (uLong i = 0; i < globalInfo.number_entry; ++i)
    {
        Entry entry;
        memset(&entry, 0, sizeof(entry));            

        if (unzGetCurrentFileInfo(handle->fileHandle, &entry.info,
                                  nameBuffer, 0x1000, 0, 0, 0, 0) != UNZ_OK)
            return false;

        const std::string lower = getLowerCase(std::string(nameBuffer));
        if (!lower.empty())
        {
            const char last = lower[lower.size() - 1];
            if (last != '\\' && last != '/')
            {
                unzGetFilePos(handle->fileHandle, &entry.pos);
                m_entries.insert(std::make_pair(lower, entry));
            }
        }

        unzGoToNextFile(handle->fileHandle);
    }

    unzGoToFirstFile(handle->fileHandle);
    return true;
}

 

 
 
bool ZipArchive::checkAndFixPathToFitZip(std::string& path)
{
    setLowerCase(path);
    fixPathDelimiters(path, '/');

    if (path.find(m_path) == std::string::npos)
        return false;

    path = path.substr(m_path.size());
    return true;
}

 
ZipArchive::Entry* ZipArchive::findEntry(const std::string& fixedPath)
{
    std::map<std::string, Entry>::iterator it = m_entries.find(fixedPath);
    if (it == m_entries.end())
        return 0;
    return &it->second;
}


bool ZipArchive::fileExists(const std::string& name)
{
    std::string fixed(name);
    if (!checkAndFixPathToFitZip(fixed))
        return false;

    return findEntry(fixed) != 0;
}

 

 
 
IStream* ZipArchive::open(const std::string& name, FileMode mode, FileAccess access,
                          unsigned int  )
/* RECON: different 33:42104 */ {
    if (static_cast<unsigned int>(mode) <= 1 || access == FILEACCESS_2 || access == FILEACCESS_1)
        return 0;

    std::string fixed(name);
    if (!checkAndFixPathToFitZip(fixed))
        return 0;

    Entry* entry = findEntry(fixed);
    if (!entry)
        return 0;

    const unsigned int uncompressed = entry->info.uncompressed_size;

    if (uncompressed <= 0xFFFF)
    {
         
         
        FileHandle* handle = openFileHandle();
        if (!handle || unzGoToFilePos(handle->fileHandle, &entry->pos) != UNZ_OK)
            return 0;

        unzOpenCurrentFile(handle->fileHandle);

        SmartItf<IMemStream, &IID_IMemStreamExtern> memStream;
        memStream.create(CID_MemStream);

        memStream->setSize(uncompressed);
        void* buffer = memStream->getPtr();

        const int got = unzReadCurrentFile(handle->fileHandle, buffer, uncompressed);
        closeFileHandle(handle);

        if (got != static_cast<int>(uncompressed))
        {
            memStream->release();
            return 0;
        }

         
         
        IMemStream* result = memStream;
        return result;
    }

     
    return new ZipReadStream(*this, *entry);
}

 

 
bool ZipArchive::readFile(const std::string& name, void* buffer, unsigned int size,
                          unsigned int& bytesRead)
{
    bytesRead = 0;

    std::string fixed(name);
    if (!checkAndFixPathToFitZip(fixed))
        return false;

    Entry* entry = findEntry(fixed);
    if (!entry)
        return false;

    if (entry->info.uncompressed_size > size)
        return false;

    FileHandle* handle = openFileHandle();               
    if (unzGoToFilePos(handle->fileHandle, &entry->pos) != UNZ_OK)
        return false;                                    

    unzOpenCurrentFile(handle->fileHandle);
    const int got = unzReadCurrentFile(handle->fileHandle, buffer, entry->info.uncompressed_size);
    closeFileHandle(handle);

    if (got != static_cast<int>(entry->info.uncompressed_size))
        return false;

    bytesRead = static_cast<unsigned int>(got);
    return true;
}

 
bool ZipArchive::writeFile(const std::string& name, const void*  , unsigned int size,
                           bool  )
{
    std::string fixed(name);
    if (!checkAndFixPathToFitZip(fixed))
        return false;

    Entry* entry = findEntry(fixed);
    if (!entry)
        return false;

    if (entry->info.uncompressed_size > size)
        return false;

    FileHandle* handle = openFileHandle();               
    closeFileHandle(handle);                             
    return true;
}

 

 
int ZipArchive::findFiles(const std::string& pattern, bool recursive, std::list<FileInfo>& out)
/* RECON: different 33:17474 */ {
    std::string lowered = getLowerCase(pattern);
    fixPath(lowered, '/');                               

    out.clear();

    for (std::map<std::string, Entry>::iterator it = m_entries.begin();
         it != m_entries.end(); ++it)
    {
        const std::string full = m_path + it->first;

        FileInfo info;                                   
        info.isDirectory = false;                        
        info.size = it->second.info.uncompressed_size;   

        if (!recursive)
        {
            const std::string dir = extractFilePath(full, '/');
            if (!equalsIgnoreCase(lowered, dir))
                continue;
            info.name = extractFileName(full);
        }
        else
        {
            if (!equalsIgnoreCase(lowered, full, static_cast<int>(lowered.size())))
                continue;
            info.name = full.substr(lowered.size());
        }

        out.push_back(info);
    }

    return static_cast<int>(out.size());
}

 
bool ZipArchive::getFileInfo(const std::string& name, FileInfo& out)
{
    std::string fixed(name);
    if (!checkAndFixPathToFitZip(fixed))
        return false;

    Entry* entry = findEntry(fixed);
    if (!entry)
        return false;

    out.name = name;
    out.size = entry->info.uncompressed_size;
    out.isDirectory = false;
    out.creationTimeLow    = 0;
    out.creationTimeHigh   = 0;
    out.lastWriteTimeLow   = 0;
    out.lastWriteTimeHigh  = 0;
    out.lastAccessTimeLow  = 0;
    out.lastAccessTimeHigh = 0;
    return true;
}

 

bool ZipArchive::deleteFile(const std::string&)                        { return false; }
bool ZipArchive::moveFile(const std::string&, const std::string&)      { return false; }
bool ZipArchive::copyFile(const std::string&, const std::string&, bool){ return false; }
void ZipArchive::update()                                              {}

const std::string& ZipArchive::getHomeSubstitution() const { return getEmptyString(); }
const std::string& ZipArchive::getRootSubstitution() const { return getEmptyString(); }

IArchiveHandler*   ZipArchive::getHandler()                  { return m_handler; }
const std::string& ZipArchive::getFilename() const           { return m_filename; }
void               ZipArchive::setPath(const std::string& p) { m_path.assign(p); }
void               ZipArchive::setContentCheck(bool check)   { m_contentCheck = check; }
bool               ZipArchive::getContentCheck()             { return m_contentCheck; }

 

 
 
ZipReadStream::ZipReadStream(ZipArchive& archive, ZipArchive::Entry& entry)
    : m_refCount(1)
    , m_archive(&archive)
    , m_entry(&entry)
    , m_handle(0)
    , m_position(0)
    , m_buffered(0)
    , m_bufferPos(0)
/* RECON: different 33:60064 33:60116 */ {
    m_archive->addRef();
    init();
}

 
ZipReadStream::ZipReadStream(const ZipReadStream& other)
    : m_refCount(1)
    , m_archive(other.m_archive)
    , m_entry(other.m_entry)
    , m_handle(0)
    , m_position(0)
    , m_buffered(0)
    , m_bufferPos(0)
/* RECON: different 33:42048 33:44461 */ {
    m_archive->addRef();
    init();
}

 
ZipReadStream::~ZipReadStream()
{
    m_archive->closeFileHandle(m_handle);
    m_archive->release();
}

 
 
int ZipReadStream::init()
{
    m_bufferPos = 0;
    m_buffered = 0;
    m_position = 0;

    m_handle = m_archive->openFileHandle();
    unzGoToFilePos(m_handle->fileHandle, &m_entry->pos);
    return unzOpenCurrentFile(m_handle->fileHandle);
}

 

void ZipReadStream::addRef() { ++m_refCount; }
int  ZipReadStream::getRef() { return m_refCount; }

 
 
int ZipReadStream::release()
{
    int remaining = m_refCount; --remaining; m_refCount = remaining;
    if (remaining == 0)
        delete this;
    return remaining;
}

void* ZipReadStream::queryInterface(unsigned int iid) const
/* RECON: different 33:34411 */ {
    if (iid == IID_IBase || iid == IID_IStream || iid == IID_INonlinearStream)
        return const_cast<ZipReadStream*>(this);
    return 0;
}

 

 
 
 
unsigned int ZipReadStream::read(void* dest, unsigned int n)
/* RECON: different 33:29943 */ {
    if (m_position >= static_cast<unsigned int>(getSize()))
        return 0;

    if (!n)
        return 0;

    char* out = static_cast<char*>(dest);
    unsigned int copied = 0;

    if (m_bufferPos < m_buffered)
    {
        const unsigned int staged = m_buffered - m_bufferPos;
        if (staged >= n)
        {
            memcpy(out, m_handle->buffer + m_bufferPos, n);
            m_position += n;
            m_bufferPos += n;
            return n;
        }

        memcpy(out, m_handle->buffer + m_bufferPos, staged);
        m_position += staged;
        out += staged;
        n -= staged;
        copied = staged;
    }

    if (n <= 0xFFFF)
    {
        const unsigned int remaining = static_cast<unsigned int>(getAvailableBytes());
        unsigned int chunk = 0x10000;
        if (remaining < 0x10000)
            chunk = remaining;

        const unsigned int got =
            unzReadCurrentFile(m_handle->fileHandle, m_handle->buffer, chunk);
        m_buffered = got;

        unsigned int take = got;
        if (n <= got)
            take = n;
        m_bufferPos = take;

        memcpy(out, m_handle->buffer, take);
        m_position += take;
        return take + copied;
    }

    m_buffered = 0;
    m_bufferPos = 0;
    const int got = unzReadCurrentFile(m_handle->fileHandle, out, n);
    m_position += got;
    return static_cast<unsigned int>(got) + copied;
}

static int stub_43(int*) /* RECON: stub 33:29943 */ { int a[40]; a[0] = 0; stub_43(a); int b = a[0], c = a[1], d = a[2], x = a[3], y = a[4], z = a[5]; if (a[6]) { a[7] = b; a[8] = c; a[9] = d; stub_43(a); } return x+y+z; }  
unsigned int ZipReadStream::write(const void*  , unsigned int  )
{
    Debug(DEBUGTYPE_6, "IO/File/ZipArchive.cpp", 599) << "write() not valid on ZipReadStream";
    return 0;
}

 
 
 
int ZipReadStream::skip(unsigned int n)
{
    char frame[0x148];
    if (!n)
        return 1;

    char* scratch = new char[n];
    if (read(scratch, n) == n)
    {
        delete[] scratch;
        return 1;
    }
    delete[] scratch;
    return 0;
}

int ZipReadStream::getAvailableBytes()
{
    return static_cast<int>(m_entry->info.uncompressed_size - m_position);
}

 
IStream* ZipReadStream::clone()
{
    return new ZipReadStream(*this);
}

bool ZipReadStream::canRead()  { return true; }
bool ZipReadStream::canWrite() { return false; }

 
int ZipReadStream::seek(SeekOrigin origin, int offset)
/* RECON: different 33:27269 */ {
    if (origin == SEEKORIGIN_BEGIN)
    {
        const unsigned int target = static_cast<unsigned int>(offset);
        if (target == m_position)
            return 1;

        if (target >= m_position)
            return skip(target - m_position);        

         
        m_bufferPos = 0;
        m_buffered = 0;
        m_position = 0;
        unzCloseCurrentFile(m_handle->fileHandle);
        unzGoToFilePos(m_handle->fileHandle, &m_entry->pos);
        unzOpenCurrentFile(m_handle->fileHandle);
        return skip(target);
    }

    if (origin == SEEKORIGIN_CURRENT && offset >= 0)
        return skip(static_cast<unsigned int>(offset));

    if (origin == SEEKORIGIN_END && offset == 0)
    {
        m_position = static_cast<unsigned int>(getSize());   
        return 1;
    }

    Debug(DEBUGTYPE_7, "IO/File/ZipArchive.cpp", 634)
        << "seek() not all modes supported in ZipReadStream, mode:" << static_cast<int>(origin)
        << " offset:" << offset;
    return 0;
}

int ZipReadStream::getPosition() { return static_cast<int>(m_position); }
int ZipReadStream::getSize()     { return static_cast<int>(m_entry->info.uncompressed_size); }

 
const std::string& ZipReadStream::getName()
/* RECON: different 33:29164 */ {
    static const std::string name("Name not stored per zipStream");
    return name;
}


}  
}  
}  
