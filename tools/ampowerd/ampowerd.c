// ampowerd — cap the CPU on battery, restore boost on AC.
//
// Battery: CPB off + pin P1 (1600 MHz) and re-assert the pin every 5s, so a
// governor reset cannot bounce the clocks back. AC: CPB on + P0.
// Hardware P-state table of the Ryzen 7730U: P0=2000, P1=P2=1600 MHz.

#include <IOKit/IOKitLib.h>
#include <IOKit/ps/IOPowerSources.h>
#include <IOKit/ps/IOPSKeys.h>
#include <CoreFoundation/CoreFoundation.h>
#include <stdio.h>
#include <unistd.h>
#include <stdarg.h>

static io_connect_t conn;

static void log_(const char *fmt, ...) {
    va_list ap; va_start(ap, fmt);
    FILE *f = fopen("/var/log/ampowerd.log", "a");
    if (f) { vfprintf(f, fmt, ap); fputc('\n', f); fclose(f); }
    va_end(ap);
}

static int open_conn(void) {
    io_service_t s = IOServiceGetMatchingService(kIOMainPortDefault,
                       IOServiceMatching("AMDRyzenCPUPowerManagement"));
    if (!s) return -1;
    kern_return_t kr = IOServiceOpen(s, mach_task_self(), 0, &conn);
    IOObjectRelease(s);
    return kr == KERN_SUCCESS ? 0 : -2;
}

static int on_ac(void) {
    CFStringRef t = IOPSGetProvidingPowerSourceType(NULL);
    if (!t) return 1;
    int ac = CFStringCompare(t, CFSTR(kIOPSACPowerValue), 0) == kCFCompareEqualTo;
    CFRelease(t);
    return ac;
}

static kern_return_t set_pstate(uint64_t n) {
    uint64_t in = n;
    return IOConnectCallScalarMethod(conn, 10, &in, 1, NULL, NULL);
}

static kern_return_t set_cpb(uint64_t on) {
    uint64_t in = on;
    return IOConnectCallScalarMethod(conn, 12, &in, 1, NULL, NULL);
}

// 1 = lid closed (clamshell), 0 = open, -1 = unknown
static int lid_closed(void) {
    io_service_t pm = IOServiceGetMatchingService(kIOMainPortDefault, IOServiceMatching("IOPMrootDomain"));
    if (!pm) return -1;
    CFTypeRef v = IORegistryEntryCreateCFProperty(pm, CFSTR("AppleClamshellState"),
                                                  kCFAllocatorDefault, 0);
    IOObjectRelease(pm);
    if (!v) return -1;
    int closed = (CFGetTypeID(v) == CFBooleanGetTypeID()) && CFBooleanGetValue((CFBooleanRef)v);
    CFRelease(v);
    return closed;
}

// AC policy: AC_CPB=1 (default) = boost up to 4.4 GHz; AC_CPB=0 = steady 2 GHz
static int ac_cpb(void) {
    FILE *f = fopen("/usr/local/etc/ampower.conf", "r");
    int v = 1;
    if (f) {
        char line[128];
        while (fgets(line, sizeof line, f))
            if (!strncmp(line, "AC_CPB=", 7)) v = atoi(line + 7);
        fclose(f);
    }
    return v;
}

static float max_freq(void) {
    uint64_t cores = 0; uint32_t sc = 1;
    float f[67] = {0}; size_t sz = sizeof(f);
    kern_return_t kr = IOConnectCallMethod(conn, 4, NULL, 0, NULL, 0, &cores, &sc, f, &sz);
    if (kr != KERN_SUCCESS) return -1;
    float m = 0;
    for (int i = 0; i < 16; i++) if (f[i] > m) m = f[i];
    return m;
}

static void apply(int ac, int verbose) {
    if (ac) {
        int cpb = ac_cpb();
        kern_return_t a = set_cpb(cpb ? 1 : 0);
        kern_return_t b = set_pstate(0);
        if (verbose) log_("AC: CPB %s kr=0x%x, P0 kr=0x%x", cpb ? "on" : "off", a, b);
    } else {
        kern_return_t a = set_cpb(0);
        kern_return_t b = set_pstate(1);
        if (verbose) log_("battery: CPB off kr=0x%x, P1 1600MHz kr=0x%x", a, b);
    }
}

int main(void) {
    if (open_conn()) { log_("cannot open AMDRyzenCPUPowerManagement"); return 1; }
    int last = -1;
    int lastLid = -1;
    int ticks = 0;
    for (;;) {
        int lid = lid_closed();
        int ac = on_ac();
        if (lid == 1) {
            set_cpb(0);
            set_pstate(1);
            if (lastLid != 1) log_("lid closed: CPB off, P1 1600MHz");
            lastLid = 1;
        } else if (ac != last || (lid == 0 && lastLid == 1)) {
            apply(ac, 1);
            last = ac;
            ticks = 0;
            lastLid = 0;
        } else if (ac) {
            // re-read the policy file live; cheap and idempotent
            apply(ac, 0);
        } else {
            // keep the cap pinned even if the CPU's own governor retries boost
            set_pstate(1);
            set_cpb(0);
            if (++ticks % 15 == 0) {
                float m = max_freq();
                if (m > 0) log_("battery probe: max %.0f MHz (cap 1600)", m);
            }
        }
        sleep(2);
    }
}
