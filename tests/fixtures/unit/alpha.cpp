int alpha_before(int x) { return x + 101; }
static int private_first(int x) { return x + 1; }
#include "shared.h"
#include "template.h"
int alpha_gap_before = 101;
static volatile int data_begin = 13;
static volatile int bss_begin;
volatile int unit_sink = 1;
int unit_zero;
static volatile int bss_end;
static int file_value = 11;
static int private_same(int x) { return x + file_value; }
int unit_alpha(int x) { UnitBox<int> b; b.value=x; return private_same(private_first(x)) + unit_inline(b.get()); }
int unit_one(int x) { return x + 1; }
int unit_two(int x) { return x + 2; }
int (*unit_table[])(int) = { unit_one, unit_two };
int unit_table_call(int x) { return unit_table[x & 1](x); }
static int private_last(int x);
int (*alpha_anchors[])(int) = { private_first, private_last };
static volatile int data_end = 17;
int alpha_gap_after = 103;
int alpha_data() { return data_begin + data_end + bss_begin + bss_end; }

static int private_last(int x) { return x - 1; }
int alpha_after(int x) { return x + 103; }
