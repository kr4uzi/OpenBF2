#ifndef MATCH_TEMPLATE_H
#define MATCH_TEMPLATE_H
template<class T> class UnitBox {
public:
    T value;
    T get() const { return value + 7; }
};
#endif
