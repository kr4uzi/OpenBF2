#ifndef CORE_IBASE_H
#define CORE_IBASE_H

namespace dice {
namespace hfe {

class IBase
{
public:
    virtual void  addRef() = 0;
    virtual int   getRef() = 0;
    virtual int   release() = 0;
    virtual void* queryInterface(unsigned int iid) const = 0;
};

} // namespace hfe
} // namespace dice

#endif
