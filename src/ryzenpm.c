// ryzenpm: small command-line front end for AMDRyzenCPUPowerManagement.kext
// (https://github.com/trulyspinach/SMCAMDProcessor). It talks to the kext's
// user client, so it needs no root and no extra kext.
//
// Selector numbers follow AMDRyzenCPUPMUserClient.cpp in that project.
#include <IOKit/IOKitLib.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

enum {
    SEL_METRICS = 4,   // [power W, package temp C, pstate, core clocks MHz...]
    SEL_GET_PSTATE = 9,
    SEL_GET_CPB = 11,  // [supported, enabled]
    SEL_SET_CPB = 12,
    SEL_GET_PPM = 13,
    SEL_SET_PPM = 14,
    SEL_GET_LPM = 18,
    SEL_SET_LPM = 19,
};

static io_connect_t conn;

static int open_kext(void) {
    io_service_t s = IOServiceGetMatchingService(kIOMainPortDefault,
                                                 IOServiceMatching("AMDRyzenCPUPowerManagement"));
    if (!s) {
        fprintf(stderr, "AMDRyzenCPUPowerManagement.kext is not loaded\n");
        return -1;
    }
    kern_return_t r = IOServiceOpen(s, mach_task_self(), 0, &conn);
    IOObjectRelease(s);
    if (r != KERN_SUCCESS) {
        fprintf(stderr, "cannot open the kext's user client (0x%x)\n", r);
        return -1;
    }
    return 0;
}

static int get_u64(uint32_t sel, int idx, uint64_t *out) {
    uint64_t d[8] = {0};
    size_t sz = sizeof d;
    if (IOConnectCallMethod(conn, sel, NULL, 0, NULL, 0, NULL, NULL, d, &sz) != KERN_SUCCESS)
        return -1;
    *out = d[idx];
    return 0;
}

static int set_u64(uint32_t sel, uint64_t v) {
    kern_return_t r = IOConnectCallMethod(conn, sel, &v, 1, NULL, 0, NULL, NULL, NULL, NULL);
    if (r != KERN_SUCCESS) {
        fprintf(stderr, "setting failed (0x%x)\n", r);
        return -1;
    }
    return 0;
}

static int metrics(void) {
    uint64_t cores = 0;
    uint32_t n = 1;
    float d[256];
    size_t sz = sizeof d;
    if (IOConnectCallMethod(conn, SEL_METRICS, NULL, 0, NULL, 0, &cores, &n, d, &sz) != KERN_SUCCESS) {
        fprintf(stderr, "cannot read metrics\n");
        return -1;
    }
    if (cores > 253) cores = 253;
    printf("power %.1f W  temp %.1f C  pstate %.0f  clocks MHz:", d[0], d[1], d[2]);
    for (uint64_t i = 0; i < cores; i++) printf(" %.0f", d[3 + i]);
    printf("\n");
    return 0;
}

static int status(void) {
    uint64_t ps = 0, cpbs = 0, cpb = 0, ppm = 0, lpm = 0;
    get_u64(SEL_GET_PSTATE, 0, &ps);
    get_u64(SEL_GET_CPB, 0, &cpbs);
    get_u64(SEL_GET_CPB, 1, &cpb);
    get_u64(SEL_GET_PPM, 0, &ppm);
    get_u64(SEL_GET_LPM, 0, &lpm);
    printf("boost (CPB)     %s\n", cpbs ? (cpb ? "on" : "off") : "not supported");
    printf("PPM             %s\n", ppm ? "on" : "off");
    printf("low power (LPM) %s\n", lpm ? "on" : "off");
    printf("pstate limit    %llu\n", (unsigned long long)ps);
    return metrics();
}

static int onoff(const char *s) {
    if (s && !strcmp(s, "on")) return 1;
    if (s && !strcmp(s, "off")) return 0;
    return -1;
}

static void usage(void) {
    puts("usage: ryzenpm [status]\n"
         "       ryzenpm watch [seconds]\n"
         "       ryzenpm boost on|off\n"
         "       ryzenpm lpm on|off\n"
         "       ryzenpm ppm on|off\n"
         "       ryzenpm quiet       (boost off + lpm on)\n"
         "       ryzenpm default     (boost on + lpm off)");
}

int main(int argc, char **argv) {
    const char *cmd = argc > 1 ? argv[1] : "status";
    if (!strcmp(cmd, "-h") || !strcmp(cmd, "--help") || !strcmp(cmd, "help")) { usage(); return 0; }
    if (open_kext()) return 1;

    if (!strcmp(cmd, "status")) return status() ? 1 : 0;
    if (!strcmp(cmd, "watch")) {
        int sec = argc > 2 ? atoi(argv[2]) : 2;
        if (sec < 1) sec = 1;
        for (;;) { if (metrics()) return 1; fflush(stdout); sleep((unsigned)sec); }
    }
    if (!strcmp(cmd, "quiet"))
        return set_u64(SEL_SET_CPB, 0) || set_u64(SEL_SET_LPM, 1) || status() ? 1 : 0;
    if (!strcmp(cmd, "default"))
        return set_u64(SEL_SET_LPM, 0) || set_u64(SEL_SET_CPB, 1) || status() ? 1 : 0;

    int v = onoff(argc > 2 ? argv[2] : NULL);
    uint32_t sel = !strcmp(cmd, "boost") ? SEL_SET_CPB : !strcmp(cmd, "lpm") ? SEL_SET_LPM
                 : !strcmp(cmd, "ppm") ? SEL_SET_PPM : 0;
    if (!sel || v < 0) { usage(); return 2; }
    return set_u64(sel, (uint64_t)v) || status() ? 1 : 0;
}
