/* RECON: partial */ #line 1 "Core/Hash.h"
 
 
 
 
 
 

#ifndef CORE_HASH_H      
#define CORE_HASH_H

#include <string>
#include <string.h>      

namespace dice {
namespace hfe {

 
 
unsigned int calcStringHashValueNoCase(const std::string&);

 
inline int hashKeyStrCaseCmp(const char* a, const char* b)
/* RECON: unverified */ {
#ifdef _MSC_VER
    return _stricmp(a, b);
#else
    return strcasecmp(a, b);
#endif
}

 
 
struct StringHashNoCaseHashFunc
{
    unsigned int operator()(const std::string& s) const /* RECON: unverified */ { return calcStringHashValueNoCase(s); }

    static bool equals(const std::string& stored, const std::string& key)
    /* RECON: unverified */ {
        return hashKeyStrCaseCmp(stored.c_str(), key.c_str()) == 0;
    }
};

 
 
struct StringHashFunc
{
    unsigned int operator()(const std::string& s) const /* RECON: unverified */ { return calcStringHashValueNoCase(s); }

     
    static bool equals(const std::string& stored, const std::string& key) /* RECON: unverified */ { return stored == key; }
};

 
 
struct UIntHashFunc
{
    unsigned int operator()(unsigned int key) const /* RECON: unverified */ { return key; }

    static bool equals(unsigned int stored, unsigned int key) /* RECON: unverified */ { return stored == key; }
};

template <typename K, typename V, typename HashFunc>
class Hash
{
public:
    struct Node
    {
        Node*        next;      
        K            key;       
        V            value;     
    };

     
     
     
     
 
 
 
 
    explicit Hash(unsigned int maxSize = 3011)
    /* RECON: unverified */ {
        m_maxSize = maxSize;

         
        m_hashFunc = 0;

        m_buckets = new Node*[m_maxSize];
        for (unsigned int i = 0; i < m_maxSize; ++i)
            m_buckets[i] = 0;
    }

    Hash(unsigned int maxSize, const HashFunc& hashFunc)  // [CHOSEN, not recovered] separate overload, original may use defaults
    /* RECON: unverified */ {
        m_maxSize = maxSize;
        m_hashFunc = &hashFunc;

        m_buckets = new Node*[m_maxSize];
        for (unsigned int i = 0; i < m_maxSize; ++i)
            m_buckets[i] = 0;
    }

    ~Hash()
    /* RECON: unverified */ {
        clear();
        delete[] m_buckets;
    }

     
     
 
 
 
 
    bool exists(const K& key, unsigned int bucket) const
    /* RECON: unverified */ {
        for (Node* n = m_buckets[bucket]; n != 0; n = n->next)
        {
            if (HashFunc::equals(n->key, key))
                return true;
        }
        return false;
    }

     
     
    void insert(const K& key, const V& value, unsigned int bucket)
    /* RECON: unverified */ {
        Node* n  = new Node;
        n->next  = m_buckets[bucket];
        n->key   = key;
        n->value = value;
        m_buckets[bucket] = n;
    }

     
     
 
 
 
 
    bool get(const K& key, V& value) const
    /* RECON: different 33:51368 */ {
        for (Node* n = m_buckets[bucketOf(key)]; n != 0; n = n->next)
        {
            if (HashFunc::equals(n->key, key))
            {
                value = n->value;
                return true;
            }
        }
        return false;
    }

     
     
 
 
 
 
 
    void clear()
    {
        for (unsigned int i = 0; i < m_maxSize; ++i)
        {
            Node* n = m_buckets[i];
            while (n != 0)
            {
                Node* dead = n;
                n = n->next;
                delete dead;           
            }
            m_buckets[i] = 0;
        }
    }

     
     
    bool remove(const K& key)
    /* RECON: unverified */ {
        const unsigned int bucket = bucketOf(key);

        Node* n = m_buckets[bucket];
        Node* prev = 0;
        for (; n != 0; n = n->next)
        {
            if (HashFunc::equals(n->key, key))
            {
                if (prev != 0)
                    prev->next = n->next;
                else
                    m_buckets[bucket] = n->next;

                delete n;
                return true;
            }
            prev = n;
        }
        return false;
    }

    unsigned int bucketOf(const K& key) const /* RECON: unverified */ { return HashFunc()(key) % m_maxSize; }

     
     
     
     
     
     
     
     
 
 
    bool insertUnique(const K& key, const V& value)
    /* RECON: unverified */ {
        const unsigned int bucket = bucketOf(key);
        if (exists(key, bucket))
            return false;
        insert(key, value, bucket);
        return true;
    }
     
    bool exists(const K& key) const          /* RECON: unverified */ { return exists(key, bucketOf(key)); }
    void insert(const K& key, const V& value) /* RECON: unverified */ { insert(key, value, bucketOf(key)); }

private:
     
    Hash(const Hash&);
    Hash& operator=(const Hash&);

public:
     
     
     
    Node**       m_buckets;     
    unsigned int m_maxSize;     
    const void*  m_hashFunc;    
                                
};

}  
}  

#endif  
