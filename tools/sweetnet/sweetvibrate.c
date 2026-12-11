/*
 * sweetvibrate: trigger the Poco F1 PMI8998 LRA motor via kern.sweet_vibrate.
 *   sweetvibrate <ms>         1..100 ms
 * Requires kernel patch 0252 (beryllium-haptics) + boot-arg sweethaptic=1.
 */
#include <sys/types.h>
#include <sys/sysctl.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv)
{
        if (argc != 2) {
                fprintf(stderr, "usage: sweetvibrate <ms>  (1..100)\n");
                return 64;
        }
        int ms = atoi(argv[1]);
        if (ms < 1 || ms > 100) {
                fprintf(stderr, "ms must be 1..100\n");
                return 64;
        }
        if (sysctlbyname("kern.sweet_vibrate", NULL, NULL, &ms, sizeof(ms)) != 0) {
                perror("sysctlbyname kern.sweet_vibrate");
                fprintf(stderr, "(kernel sem patch 0252, ou boot-arg sweethaptic=1 ausente)\n");
                return 1;
        }
        printf("vibrate %d ms sent\n", ms);
        return 0;
}

/* Set VMAX once (default 16 = 1.86 V, max 24 = 2.78 V). */
int set_vmax(int v)
{
        if (v < 8 || v > 24) return 64;
        if (sysctlbyname("kern.sweet_haptic_vmax", NULL, NULL, &v, sizeof(v)) != 0) return 1;
        return 0;
}
