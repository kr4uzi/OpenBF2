static int private_first(int x) { return x + 3; }
static volatile int data_begin = 29;
#include "shared.h"
#include "template.h"
template int unit_only<int>(int);
template class UnitOnlyVirtual<int>;
class UnitStatic {
public:
    UnitStatic() { unit_sink = 41; }
    ~UnitStatic() { unit_sink = 43; }
};
static UnitStatic unit_static;
int unit_gamma(int x) { UnitBox<int> b; b.value=x; return private_first(x) + unit_inline(b.get()); }
static int private_last(int x);
int (*gamma_anchors[])(int) = { private_first, private_last };
static volatile int data_end = 31;
int gamma_data() { return data_begin + data_end; }

static int private_last(int x) { return x - 3; }
