int private_first(int x) { return x + 4; }
volatile int data_begin = 37;
extern int unit_alpha(int);
extern int unit_beta(int);
extern int unit_gamma(int);
extern volatile int unit_sink;
void match_entry() { unit_sink = unit_alpha(1) + unit_beta(2) + unit_gamma(3); }
int private_last(int x);
int (*omega_anchors[])(int) = { private_first, private_last };
volatile int data_end = 39;
int omega_data() { return data_begin + data_end; }

int private_last(int x) { return x - 4; }
