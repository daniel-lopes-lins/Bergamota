/*
 * sweethaptic.dylib: HID event hook para haptic runtime (Caminho A).
 * Injetado em backboardd via addlc.py. Herda as entitlements HID do processo.
 */
#include <CoreFoundation/CoreFoundation.h>
#include <sys/sysctl.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

/* Declaracoes privadas do IOKit (headers nao estao no SDK publico) */
typedef struct __IOHIDEvent *IOHIDEventRef;
typedef struct __IOHIDEventSystemClient *IOHIDEventSystemClientRef;

extern IOHIDEventSystemClientRef IOHIDEventSystemClientCreate(CFAllocatorRef);
extern void IOHIDEventSystemClientRegisterEventCallback(
    IOHIDEventSystemClientRef, 
    void (*cb)(void*, void*, void*, IOHIDEventRef, void*), 
    void*, void*);
extern void IOHIDEventSystemClientScheduleWithRunLoop(
    IOHIDEventSystemClientRef, CFRunLoopRef, CFStringRef);
extern uint32_t IOHIDEventGetType(IOHIDEventRef);

#define kIOHIDEventTypeDigitizer 11
#define kIOHIDEventTypeKeyboard  3

#define TAP_MS 15
#define KEY_MS 20
#define COOLDOWN_MS 50

static uint64_t last_fire = 0;

static uint64_t now_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000 + (ts.tv_nsec / 1000000);
}

static void haptic(int ms) {
    uint64_t now = now_ms();
    if (now - last_fire < COOLDOWN_MS) return;
    last_fire = now;
    int m = ms;
    sysctlbyname("kern.sweet_vibrate", NULL, NULL, &m, sizeof(m));
}

static void cb(void *target, void *refcon, void *sender, IOHIDEventRef ev, void *ctx) {
    uint32_t type = IOHIDEventGetType(ev);
    if (type == kIOHIDEventTypeDigitizer) {
        haptic(TAP_MS);
    } else if (type == kIOHIDEventTypeKeyboard) {
        haptic(KEY_MS);
    }
}

__attribute__((constructor)) static void init(void) {
    if (access("/private/var/tmp/sweet-haptic.off", F_OK) == 0) return;
    IOHIDEventSystemClientRef c = IOHIDEventSystemClientCreate(kCFAllocatorDefault);
    if (!c) return;
    IOHIDEventSystemClientRegisterEventCallback(c, cb, NULL, NULL);
    IOHIDEventSystemClientScheduleWithRunLoop(c, CFRunLoopGetMain(), kCFRunLoopDefaultMode);
    /* Warm-up para acordar o canal SPMI antes do primeiro toque real */
    int m = 1;
    sysctlbyname("kern.sweet_vibrate", NULL, NULL, &m, sizeof(m));
}
