#ifndef MATCH_TEMPLATE_H
#define MATCH_TEMPLATE_H
template<class T> class UnitBox {
public:
    T value;
    T get() const { return value + 7; }
};
template<class T> int unit_only(T x) { return x + 59; }
template<class T> class UnitOnlyVirtual {
public:
    virtual int call(T x) { return x + 61; }
};
#endif
