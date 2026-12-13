static int private_first(int x) { return x + 2; }
int beta_gap_before = 107;
static volatile int data_begin = 23;
#include "shared.h"
#include "template.h"
static int file_value = 22;
static int private_same(int x) { return x + file_value; }
int unit_beta(int x) { UnitBox<int> b; b.value=x; return private_same(private_first(x)) + unit_inline(b.get()); }
const char *unit_string() { return "unit string"; }
int unit_data_one __attribute__((aligned(16))) = 31;
int unit_data_two __attribute__((aligned(16))) = 47;
int UnitVirtual::first(int x) { return x + 4; }
int UnitVirtual::second(int x) { return x + 5; }
UnitVirtual unit_virtual;
static int private_last(int x);
int (*beta_anchors[])(int) = { private_first, private_last };
static volatile int data_end = 25;
int beta_gap_after = 109;
int beta_data() { return data_begin + data_end; }

static int private_last(int x) { return x - 2; }
