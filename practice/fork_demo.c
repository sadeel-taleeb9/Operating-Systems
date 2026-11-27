#include <stdio.h>
#include <unistd.h>
#include <sys/wait.h>

int main(void)
{
    for (int i = 0; i < 3; i++) {
        pid_t pid = fork();

        if (pid < 0) {                 /* error: no child was created */
            perror("fork");
            return 1;
        }
        if (pid == 0) {                /* CHILD */
            printf("Child %d: my pid = %d, my parent = %d\n", i, getpid(), getppid());
            return 0;                  /* child stops here, it must NOT continue the loop */
        }
        /* PARENT: pid > 0 is the child's pid, continue the loop to create the next child */
    }

    for (int i = 0; i < 3; i++)        /* wait for all 3 children (no zombies) */
        wait(NULL);

    printf("Parent %d: all children finished\n", getpid());
    return 0;
}