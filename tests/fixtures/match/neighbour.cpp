// C++98 fixture: compile and link only; the resulting program is never executed.
class Interface { public: virtual int value(int) = 0; };
inline int increment(int x) { return x + 3; }
static volatile int private_table[2] = { 7, 11 };
static volatile int private_neighbour[2] = { 7, 11 };
extern "C" {
int match_private(int x) { return private_neighbour[x & 1]; }
int match_neighbour_touch() { return private_neighbour[1] + private_table[1]; }
int match_callee_a(int x) { return x + 1; }
int match_callee_b(int x) { return x - 1; }
int match_call(int x) { return match_callee_a(x); }
int match_constant(int x) { return x + 17; }
int match_virtual(Interface *p, int x) { return p->value(x); }
const char *match_text() { return "matching fixture"; }
float match_float(float x) { return x * 1.75f; }
int match_switch(int x) {
    switch (x) {
    case 0: return match_callee_a(x + 10);
    case 1: return match_callee_b(x + 20);
    case 2: return match_callee_a(x + 30);
    case 3: return match_callee_b(x + 40);
    case 4: return match_callee_a(x + 50);
    case 5: return match_callee_b(x + 60);
    case 6: return match_callee_a(x + 70);
    case 7: return match_callee_b(x + 80);
    default: return -1;
    }
}
int match_static(int x) { static int value = 5; value += x; return value; }
int match_inline_a(int x) { return increment(x); }
int match_inline_b(int x) { return increment(x) + 1; }
void match_order(volatile int *p) { p[0] = 1; p[1] = 2; }
int match_entry() { return match_inline_a(1); }
}
