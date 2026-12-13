#ifndef MATCH_SHARED_H
#define MATCH_SHARED_H
extern volatile int unit_sink;
inline int unit_inline(int x) { return x + 3; }
class UnitVirtual {
public:
    virtual int first(int);
    virtual int second(int);
};
#endif
