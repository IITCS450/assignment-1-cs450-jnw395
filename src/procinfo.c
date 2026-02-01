#include "common.h"
#include <ctype.h>
#include <stdio.h>
#include <unistd.h>
static void usage(const char *a){fprintf(stderr,"Usage: %s <pid>\n",a); exit(1);}
static int isnum(const char*s){for(;*s;s++) if(!isdigit(*s)) return 0; return 1;}
int main(int c, char**v){
    if(c!=2||!isnum(v[1])) usage(v[0]);
    
    const char *pid = v[1];
    char path[256];

    // ---
    // Read /proc/<pid>/stat
    snprintf(path, sizeof(path), "/proc/%s/stat", pid);
    FILE *fstat = fopen(path, "r");
    if (!fstat) {
        fprintf(stderr, "Error opening %s: %s\n", path, strerror(errno));
        return 1;
    }

    // Find pid, commandline, state, ppid, user time, system time
    int ppid;
    char comm[256], state;
    unsigned long utime, stime;
    
    if (fscanf(fstat, "%*d %255s %c %d %*d %*d %*d %*d %*u %*u %*u %*u %*u %lu %lu",
                   comm, &state, &ppid, &utime, &stime) != 5) {
        // Fields: 1:pid , 2:comm , 3:state , 4:ppid , 14:utime , 15:stime        
        // %* means skip; if fail to parse for all 5, then return error
        fprintf(stderr, "Failed to parse %s\n", path);
        fclose(fstat);
        return 1;
    }
    fclose(fstat);

    //Convert ticks to seconds
    long ticks_per_sec = sysconf(_SC_CLK_TCK);
    double cpu_time = (utime + stime) / (double)ticks_per_sec;

    // ---
    // Read /proc/<pid>/status
    snprintf(path, sizeof(path), "/proc/%s/status", pid);
    FILE *fstatus = fopen(path, "r");
    if (!fstatus) {
        fprintf(stderr, "Error opening %s: %s\n", path, strerror(errno));
        return 1;
    }

    char line[256];
    unsigned long vmrss = 0; 
    while (fgets(line, sizeof(line), fstatus)) {
        if (sscanf(line, "VmRSS: %lu kB", &vmrss) == 1){
            break;
        }
    }
    fclose(fstatus);

    //---
    // Read /proc<pid>/cmdline
    snprintf(path, sizeof(path), "/proc/%s/cmdline", pid);
    FILE *fcmd = fopen(path, "r");
    if (!fcmd) {
        fprintf(stderr, "Error opening %s: %s\n", path, strerror(errno));
        return 1;
    }

    char cmdline[4096];
    size_t n = fread(cmdline, 1, sizeof(cmdline) - 1, fcmd);
    fclose(fcmd);
    // Reads and cleans up cmd line
    if (n > 0) {
        for (size_t i=0; i<n; i++)
            if(cmdline[i] == '\0'){
                cmdline[i]= ' ';
            }
        cmdline[n] = '\0';
    } else {
        strcpy(cmdline, "N/A");
    }

    //---
    // Print out info
    printf("PID: %s\n", pid);
    printf("State: %c\n", state);
    printf("Parent PID: %d\n", ppid);
    printf("Command line: %s\n", cmdline);
    printf("CPU time (s): %.2f\n", cpu_time);
    printf("VRMSS (kB): %lu\n", vmrss);

    return 0;
}
