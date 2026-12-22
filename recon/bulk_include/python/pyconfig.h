/* The interpreter's own configuration with the data model of the 32-bit target. */
#include "pyconfig-host.h"
#undef SIZEOF_LONG
#undef SIZEOF_VOID_P
#undef SIZEOF_PTHREAD_T
#undef SIZEOF_TIME_T
#undef SIZEOF_FPOS_T
#define SIZEOF_LONG 4
#define SIZEOF_VOID_P 4
#define SIZEOF_PTHREAD_T 4
#define SIZEOF_TIME_T 4
#define SIZEOF_FPOS_T 12
