#line 1 "Core/MD5String.h"
 
#ifndef CORE_MD5STRING_H
#define CORE_MD5STRING_H

namespace dice { namespace hfe {

 
struct MD5_CTX
{
    unsigned int state[4];  
    unsigned int count[2];  
    unsigned char buffer[64];  
};

 
void MD5Update(MD5_CTX* context, const unsigned char* input, unsigned int length);
 
void MD5Final(unsigned char* digest, MD5_CTX* context);
 
void MD5Transform(unsigned int* state, const unsigned char* block);
 
void MD5Encode(unsigned char* output, unsigned int* input, unsigned int length);
void MD5Decode(unsigned int* output, const unsigned char* input, unsigned int length);

class MD5String
{
public:
     
    explicit MD5String(const char* text);
     
    MD5String();
    ~MD5String();
    MD5String& operator=(const MD5String& other);
    bool operator==(const MD5String& other);
     
     
    bool operator<(const MD5String& other);
    bool operator>(const MD5String& other);
    bool operator<=(const MD5String& other);
    bool operator>=(const MD5String& other);

private:
    unsigned char m_digest[16];  
};



} }
#endif
