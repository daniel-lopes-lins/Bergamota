#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdint.h>

#define PROC_ALL_PIDS 1
extern int proc_listpids(uint32_t type, uint32_t typeinfo, void *buffer, int buffersize);
extern int proc_name(int pid, void *buffer, uint32_t buffersize);

int main(int argc, char **argv) {
    int sig = SIGTERM;
    int argi = 1;
    if (argc >= 2 && strcmp(argv[1], "-9") == 0) { sig = SIGKILL; argi = 2; }
    const char *target = (argi < argc) ? argv[argi] : NULL;

    int numpids = proc_listpids(PROC_ALL_PIDS, 0, NULL, 0);
    if (numpids <= 0) { perror("proc_listpids size"); return 1; }

    pid_t *pids = malloc(numpids * sizeof(pid_t));
    if (!pids) return 1;
    
    numpids = proc_listpids(PROC_ALL_PIDS, 0, pids, numpids * sizeof(pid_t));
    if (numpids <= 0) { perror("proc_listpids data"); free(pids); return 1; }

    int found = 0;
    int count = numpids / sizeof(pid_t);
    for (int i = 0; i < count; i++) {
        if (pids[i] == 0) continue;
        char name[256];
        if (proc_name(pids[i], name, sizeof(name)) > 0) {
            if (!target) {
                printf("%5d %s\n", pids[i], name);
            } else if (strcmp(name, target) == 0) {
                printf("sweetkill: found %s at pid %d, sending signal %d\n", target, pids[i], sig);
                if (kill(pids[i], sig) != 0) perror("kill");
                else found = 1;
            }
        }
    }
    free(pids);
    return (target && !found) ? 1 : 0;
}
