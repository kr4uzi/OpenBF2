#line 1 "IO/ChecksumContext.h"
 
#ifndef IO_CHECKSUMCONTEXT_H
#define IO_CHECKSUMCONTEXT_H

#include <string>

namespace dice { namespace hfe { namespace io {

 
std::string hash_to_string(const void* hash);

 
 
class ChecksumContext
{
public:
    ChecksumContext();
    void setChallengeOrdinal(int ordinal);       
    void runMiscChecksum();
    void runArchiveChecksum();                   
    const unsigned char* getMiscHash() const;
    const unsigned char* getArchiveHash() const;    
    const unsigned char* getLevelHash() const;      
private:
    int m_challengeOrdinal;
    unsigned char m_miscHash[16];
    unsigned char m_archiveHash[16];
    unsigned char m_levelHash[16];
};
} } }

#endif
