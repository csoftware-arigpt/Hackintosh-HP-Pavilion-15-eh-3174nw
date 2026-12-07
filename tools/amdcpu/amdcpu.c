// amdcpu — talk to AMDRyzenCPUPowerManagement's user client.
//
// Requires root (the user client checks kIOClientPrivilegeAdministrator).
//
//   amdcpu freq        per-core frequencies + current P-state
//   amdcpu pstates     hardware P-state table
//   amdcpu pstate N    pin P-state N (P0 = 2000 MHz, P1/P2 = 1600 MHz)
//   amdcpu cpb 0|1     disable/enable Core Performance Boost
//
// Built from the trulyspinach/SMCAMDProcessor user client selectors:
//   10 = setPState, 11 = getCPB, 12 = setCPB, 4 = metrics (freq), 1 = PState clocks.

#include <IOKit/IOKitLib.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static io_connect_t conn;

static int openConn(void) {
    io_service_t s = IOServiceGetMatchingService(kIOMainPortDefault,
                       IOServiceMatching("AMDRyzenCPUPowerManagement"));
    if (!s) return -1;
    kern_return_t kr = IOServiceOpen(s, mach_task_self(), 0, &conn);
    IOObjectRelease(s);
    return kr == KERN_SUCCESS ? 0 : -2;
}

static void freq(void) {
    uint64_t cores = 0; uint32_t sc = 1;
    float f[67] = {0}; size_t sz = sizeof(f);
    kern_return_t kr = IOConnectCallMethod(conn, 4, NULL, 0, NULL, 0, &cores, &sc, f, &sz);
    int n = (int)(sz / sizeof(float));
    printf("freq kr=0x%x cores=%llu curP=%d:", kr, (unsigned long long)cores,
           (n > 2) ? (int)f[2] : -1);
    for (int i = 0; i < n && i < 16; i++) if (f[i] > 100) printf(" %.0f", f[i]);
    printf("\n");
}

int main(int argc, char **argv) {
    if (openConn()) { fprintf(stderr, "open failed (run as root)\n"); return 1; }
    const char *cmd = argc > 1 ? argv[1] : "";
    if (!strcmp(cmd, "freq")) {
        freq();
    } else if (!strcmp(cmd, "pstate")) {
        uint64_t in = (uint64_t)atoi(argv[2]); uint32_t o = 0;
        kern_return_t kr = IOConnectCallScalarMethod(conn, 10, &in, 1, NULL, &o);
        printf("setPState %s kr=0x%x\n", argv[2], kr);
    } else if (!strcmp(cmd, "cpb")) {
        uint64_t in = (uint64_t)atoi(argv[2]); uint32_t o = 0;
        kern_return_t kr = IOConnectCallScalarMethod(conn, 12, &in, 1, NULL, &o);
        printf("setCPB %s kr=0x%x\n", argv[2], kr);
    } else if (!strcmp(cmd, "pstates")) {
        float clocks[16] = {0}; size_t sz = sizeof(clocks);
        kern_return_t kr = IOConnectCallStructMethod(conn, 1, NULL, 0, clocks, &sz);
        printf("pstates kr=0x%x:", kr);
        for (size_t i = 0; i < sz / sizeof(float) && i < 8; i++)
            printf(" P%zu=%.0f", i, clocks[i]);
        printf("\n");
    } else {
        printf("usage: %s freq | pstates | pstate N | cpb 0|1\n", argv[0]);
    }
    IOServiceClose(conn);
    return 0;
}
