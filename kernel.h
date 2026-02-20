#pragma once

#define PUTCHAR_EID 0x01
#define GETCHAR_EID 0x02
#define SPEC_VERSION_EID 0x10
#define NUMBER_OF_COUNTERS_EID 0x504D55
#define DETAILS_OF_A_COUNTER_FID 0x01
#define DETAILS_OF_A_COUNTER_EID 0x504D55
#define SHUTDOWN_EID 0x08

struct sbiret {
    long error;
    long value;
};
