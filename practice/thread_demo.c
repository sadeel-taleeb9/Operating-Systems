#include <pthread.h>
#include <stdio.h>

#define NUM_THREADS 4

void *runner(void *param)
{
    int id = *(int *)param;            /* read the number this thread was given */
    printf("Hello from thread %d\n", id);
    return NULL;
}

int main(void)
{
    pthread_t tids[NUM_THREADS];
    int ids[NUM_THREADS];              /* one separate variable per thread */

    for (int i = 0; i < NUM_THREADS; i++) {
        ids[i] = i;
        pthread_create(&tids[i], NULL, runner, &ids[i]);
    }

    for (int i = 0; i < NUM_THREADS; i++)   /* like slide 4.27 */
        pthread_join(tids[i], NULL);

    printf("Main thread: all threads finished\n");
    return 0;
}