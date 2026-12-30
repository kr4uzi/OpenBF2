/* RECON: partial 33:4486 */ #line 1 "IO/ChecksumContext.cpp"
 
#include "ChecksumContext.h"
#include "File/FileManager.h"
#include "File/IFileSystem.h"                     
#include "Stream/IStream.h"                       
#include "../Core/System.h"
#include "../Core/StringUtil.h"                   
#include "../External/GameSpy/md5.h"
#include <algorithm>                              
#include <cstring>
#include <vector>

namespace dice { namespace hfe { namespace io {

ChecksumContext::ChecksumContext() : m_challengeOrdinal(0) {}

const unsigned char* ChecksumContext::getMiscHash() const { return m_miscHash; }

 
 
void ChecksumContext::runMiscChecksum()
{
    g_system->getWallClockTime();
    {
        char message[320];
    }
    const char* files[5];
    MD5_CTX md5;
    files[0] = "ClientArchives.con";
    files[1] = "ServerArchives.con";
    files[2] = "Init.con";
    files[3] = "GameLogicInit.con";
    files[4] = 0;
    memset(&md5, 0, sizeof(md5));
    MD5Init(&md5);
    unsigned char buffer[0x4000];
    for (const char* const* path = files; *path; ++path)
    {
        IStream* stream = fileManager->open(std::string(*path),
            static_cast<IFileSystem::FileMode>(2), static_cast<IFileSystem::FileAccess>(0), 0);
        if (stream)
        {
            while (static_cast<unsigned int>(stream->getAvailableBytes()) > 0)
            {
                const unsigned int count = stream->read(buffer, sizeof(buffer));
                if (count)
                    MD5Update(&md5, buffer, count);
            }
            stream->release();
        }
        else
        {
            char message[240];
        }
    }
    MD5Final(m_miscHash, &md5);
    g_system->getWallClockTime();
}

 
 
void ChecksumContext::setChallengeOrdinal(int ordinal)
/* RECON: different 33:53171 */ {
    m_challengeOrdinal = ordinal;
}

const unsigned char* ChecksumContext::getArchiveHash() const { return m_archiveHash; }
const unsigned char* ChecksumContext::getLevelHash() const   { return m_levelHash; }

 
 
void ChecksumContext::runArchiveChecksum()
{
    g_system->getWallClockTime();

    std::vector<std::string> names;
    std::vector<IArchive*> archives;
    fileManager->getAllArchives(archives);
    for (std::vector<IArchive*>::const_iterator it = archives.begin(); it != archives.end(); ++it)
    {
        names.push_back(getLowerCase((*it)->getFilename()));
        char message[288];
    }
    std::sort(names.begin(), names.end());

    for (int pass = 1; pass <= 2; ++pass)
    {
        MD5_CTX md5;
        memset(&md5, 0, sizeof(md5));
        MD5Init(&md5);
        unsigned char buffer[0x4000];
        for (std::vector<std::string>::const_iterator it = names.begin(); it != names.end(); ++it)
        {
            const std::string& name = *it;
            const bool isLevel = name.find("/levels/") != std::string::npos;
            if (isLevel ? (pass == 1) : (pass == 2))
                continue;

             
            INonlinearStream* stream = static_cast<INonlinearStream*>(
                fileManager->open(name, static_cast<IFileSystem::FileMode>(2),
                                  static_cast<IFileSystem::FileAccess>(0), 2));
            if (!stream)
            {
                char message[240];
                continue;
            }

            const unsigned int fileSize = static_cast<unsigned int>(stream->getSize());    
            const unsigned int blocks   = (fileSize >> 14) + 1;
            for (unsigned int n = static_cast<unsigned int>(m_challengeOrdinal); n < blocks; n += 10)
            {
                memset(buffer, 0, sizeof(buffer));
                stream->seek(static_cast<SeekOrigin>(0), static_cast<int>(n << 14));    
                const unsigned int count = stream->read(buffer, sizeof(buffer));        
                if (count)
                    MD5Update(&md5, buffer, count);
            }
            std::string sizeText = formatString("%d", fileSize);                        
            MD5Update(&md5, reinterpret_cast<unsigned char*>(const_cast<char*>(sizeText.c_str())),
                      sizeText.size());
            stream->release();                                                          
        }
        if (pass == 1)
            MD5Final(m_archiveHash, &md5);
        else
            MD5Final(m_levelHash, &md5);
    }

    g_system->getWallClockTime();
}

std::string hash_to_string(const void* hash)
/* RECON: different 33:37360 */ {
    static const char hextab[] = "0123456789abcdef";  
    const unsigned char* bytes = static_cast<const unsigned char*>(hash);
    char text[33];
    text[32] = 0;
    for (int i = 0; i < 16; ++i)
    {
        const unsigned char value = *bytes++;
        text[2 * i] = hextab[value >> 4];
        text[2 * i + 1] = hextab[value & 15];
    }
    return std::string(text);
}

} } }
