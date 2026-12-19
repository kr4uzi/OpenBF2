/* RECON: partial 33:4557 */ #include <iostream>
#include "ObjectWrapper.h"
namespace dice {
namespace hfe {
namespace console {
int ObjectWrapper::getMaxNumArgs() const /* recon:slot_33_43619 */ { return m_binding->getMaxNoArgs(); } /* end:slot_33_43619 */
}
}
}
namespace dice {
namespace hfe {
namespace console {
int ObjectWrapper::getMinNumArgs() const /* recon:slot_33_22105 */ { return m_binding->getMinNoArgs(); } /* end:slot_33_22105 */
}
}
}
namespace dice {
namespace hfe {
namespace console {
unsigned int ObjectWrapper::getFlags() const
/* RECON: different 33:34114 */ /* recon:slot_33_34114 */ {
    unsigned int flags = m_binding->hasReturnValue() ? 0x40 : 0x60;
    const int type = m_binding->getType();
    if (type == 1) flags |= 0x1a;
    else if (type == 2) flags |= 0x0a;
    else if (type == 3) flags |= 0x12;
    return flags;
} /* end:slot_33_34114 */
}
}
}
namespace dice {
namespace hfe {
namespace console {
const char* ObjectWrapper::getArgTypeName(int index) const
/* recon:slot_33_62579 */ {
    return index == 0 ? m_binding->getReturnType() : m_binding->getArgType(index - 1);
} /* end:slot_33_62579 */
}
}
}
