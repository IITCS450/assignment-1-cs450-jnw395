#include "common.h"
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
static void usage(const char *a){fprintf(stderr,"Usage: %s <cmd> [args]\n",a); exit(1);}
static double d(struct timespec a, struct timespec b){
 return (b.tv_sec-a.tv_sec)+(b.tv_nsec-a.tv_nsec)/1e9;}
int main(int c,char**v){
/* TODO : ADD CODE HERE
*/
    if(c < 2) usage(v[0]);

    // Keep track of time
    struct timespec start, end;
    if(clock_gettime(CLOCK_MONOTONIC, &start) != 0){
        perror("clock_gettime");
        return 1;
    }

    pid_t pid = fork();
    if(pid < 0){
        perror("fork");
        return 1;
    }

    if(pid == 0){
        // Child executes cmd
        execvp(v[1], &v[1]);
        fprintf(stderr, "execvp failed: %s\n", strerror(errno));
        exit(127);
    } else {
        // Parent waits for child
        int status;
        if(waitpid(pid, &status, 0) < 0){
            perror("waitpid");
            return 1;
        }

        if(clock_gettime(CLOCK_MONOTONIC, &end) != 0){
            perror("clock_gettime");
            return 1;
        }

        // Take total time elapsed
        double elapsed = d(start, end);

        // Print pid, elapsed, exit/term
        printf("PID = %d\n", pid);
        printf("Elapsed time: %.6f \n", elapsed);
        if(WIFEXITED(status)){
            printf("Exit code: %d\n", WEXITSTATUS(status));
        } else if(WIFSIGNALED(status)){
            printf("Terminated by signal: %d\n", WTERMSIG(status));
        }
    }


    return 0;
}
