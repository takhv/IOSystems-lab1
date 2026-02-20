#include "common.h"
#include "kernel.h"

extern char __bss[], __bss_end[], __stack_top[];

struct sbiret sbi_call(long arg0, long arg1, long arg2, long arg3, long arg4, long arg5, long fid, long eid) {
    register long a0 __asm__("a0") = arg0;
    register long a1 __asm__("a1") = arg1;
    register long a2 __asm__("a2") = arg2;
    register long a3 __asm__("a3") = arg3;
    register long a4 __asm__("a4") = arg4;
    register long a5 __asm__("a5") = arg5;
    register long a6 __asm__("a6") = fid;
    register long a7 __asm__("a7") = eid;
    __asm__ __volatile__ ("ecall"
                            : "=r"(a0), "=r"(a1)
                            : "r"(a0), "r"(a1), "r"(a2), "r"(a3), "r"(a4), "r"(a5), "r"(a6), "r"(a7)
                            : "memory");
    return (struct sbiret) { .error = a0, .value = a1 };
}

void putchar(char ch) {
    sbi_call(ch, 0, 0, 0, 0, 0, 0, PUTCHAR_EID);
}

char getchar(void) {
    struct sbiret ret;
    do {
        ret = sbi_call(0, 0, 0, 0, 0, 0, 0, GETCHAR_EID);
    } while (ret.error < 0);
    return (char)ret.error;
}

unsigned long read_number(void) {
    unsigned long num = 0;
    char ch;
    
    while (1) {
        ch = getchar();
        putchar(ch);
        
        if (ch == '\n' || ch == '\r') {
            putchar('\n');
            break;
        }
        
        if (ch >= '0' && ch <= '9') {
            num = num * 10 + (ch - '0');
        }
    }
    
    return num;
}

struct sbiret sbi_get_spec_version(void) {
    struct sbiret ret;
    ret = sbi_call(0, 0, 0, 0, 0, 0, 0, SPEC_VERSION_EID);
    return ret;
}

void spec_version() {
    struct sbiret ret = sbi_get_spec_version();
    printf("major: %d, minor: %d\n", (ret.value >> 24) & 0x7F, ret.value & 0xFFFFFF);
}

struct sbiret sbi_pmu_num_counters() {
    struct sbiret ret;
    ret = sbi_call(0, 0, 0, 0, 0, 0, 0, NUMBER_OF_COUNTERS_EID);
    return ret;
}

struct sbiret sbi_pmu_counter_get_info(unsigned long counter_idx){
    struct sbiret ret;
    ret = sbi_call(counter_idx, 0, 0, 0, 0, 0, DETAILS_OF_A_COUNTER_FID, DETAILS_OF_A_COUNTER_EID);
    return ret;
}

void sbi_shutdown(void){
    sbi_call(0, 0, 0, 0, 0, 0, 0, SHUTDOWN_EID);
}

void menu(){
    while(1) {
        printf("\n1. Get SBI specification version\n");
        printf("2. Get number of counters\n");
        printf("3. Get details of a counter (должно быть возможно задавать номер счетчика)\n");
        printf("4. System Shutdown\n");
        printf("Press any key to continue...\n");
        char ch = getchar();

        switch (ch) {
        case '1':
            printf("\nSBI specification version: ");
            spec_version();
            break;
        case '2':
            printf("\nNumber of PMU counters: %d\n", sbi_pmu_num_counters().value);
            break;
        case '3': {
            printf("\nEnter counter index: ");
            unsigned long counter_idx = read_number();
            struct sbiret counter_info = sbi_pmu_counter_get_info(counter_idx);

            if (counter_info.error != 0) {
                printf("error");
            } else {
                unsigned long info = counter_info.value;
                unsigned long csr = info & 0xFFF;
                unsigned long width = ((info >> 12) & 0x3F) + 1;
                unsigned long type = (info >> 31) & 0x1;
                
                if (type == 0) {
                    printf("\nCSR: %d\n", csr);
                    printf("Width: %d\n", width);
                    printf("Type: %d\n", type);
                } else {
                    printf("Type: %d\n", type);
                }
                
            }
            break;
        }
        case '4':
            printf("\nShutting down...\n");
            sbi_shutdown();
            break;
        
        default:
            printf("Press any key to continue...\n");
            break;
        }

    }
}

void kernel_main(void) {
    for(char *p = __bss; p < __bss_end; p++){
        *p = 0;
    }
    
    menu();

    for (;;) {
        __asm__ __volatile__("wfi");
    }
}

__attribute__((section(".text.boot")))
__attribute__((naked))
void boot(void) {
    __asm__ __volatile__ (
        "mv sp, %[stack_top]\n"
        "j kernel_main\n"
        :
        : [stack_top] "r"(__stack_top)
    );
}