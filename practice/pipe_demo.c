#include <stdio.h>
#include <unistd.h>
#include <sys/wait.h>

int main(void)
{
    int fd[2];                         /* fd[0] = read end, fd[1] = write end */
    if (pipe(fd) == -1) {
        perror("pipe");
        return 1;
    }

    pid_t pid = fork();
    if (pid < 0) {
        perror("fork");
        return 1;
    }

    if (pid == 0) {                    /* CHILD = producer (writes) */
        close(fd[0]);                  /* child does not read */
        int number = 42;
        write(fd[1], &number, sizeof number);
        close(fd[1]);
        return 0;
    }

    /* PARENT = consumer (reads) */
    close(fd[1]);                      /* parent does not write */
    int received = 0;
    read(fd[0], &received, sizeof received);   /* blocks until the child writes */
    close(fd[0]);
    wait(NULL);

    printf("Parent received %d from child %d\n", received, (int)pid);
    return 0;
}