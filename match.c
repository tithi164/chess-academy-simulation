#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>

int delay;

void* run(void* arg) {

    delay = rand()%5 + 1;
    printf("Match running %d sec\n", delay);
    sleep(delay);

    return NULL;
}

int main(int argc, char *argv[]) {

    srand(getpid());

    int fd = atoi(argv[1]);

    pthread_t t;

    pthread_create(&t,NULL,run,NULL);
    pthread_join(t,NULL);

    int player = rand()%5;

    char msg[2];
    msg[0] = player + '0';
    msg[1] = '\0';

    write(fd, msg, 2);

    printf("Winner Player %d\n", player+1);

    return 0;
}
