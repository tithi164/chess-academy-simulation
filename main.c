#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <mqueue.h>
#include <sys/mman.h>
#include <fcntl.h>
#include <semaphore.h>
#include <signal.h>
#include <string.h>

#define MQ_NAME "/mq"
#define SHM_NAME "/shm"
#define SEM_NAME "/sem"
#define MAX_PLAYERS 5
#define MATCHES 3

int *lb; // leaderboard

void show(int sig) {
    printf("\n[Signal] Leaderboard:\n");
    for(int i=0;i<MAX_PLAYERS;i++) {
        printf("Player %d: %d wins\n", i+1, lb[i]);
    }
}

int main() {

    signal(SIGUSR1, show);

    // Shared memory
    int shm_fd = shm_open(SHM_NAME, O_CREAT | O_RDWR, 0666);
    ftruncate(shm_fd, sizeof(int)*MAX_PLAYERS);
    lb = mmap(0, sizeof(int)*MAX_PLAYERS,
              PROT_READ|PROT_WRITE, MAP_SHARED, shm_fd, 0);

    for(int i=0;i<MAX_PLAYERS;i++) lb[i]=0;

    // Semaphore
    sem_t *sem = sem_open(SEM_NAME, O_CREAT, 0666, 1);

    // Message queue
    struct mq_attr attr = {0,10,100,0};
    mqd_t mq = mq_open(MQ_NAME, O_CREAT|O_RDWR, 0666, &attr);

    // Pipe
    int pipefd[2];
    pipe(pipefd);

    // Logger
    if(fork()==0) {
        char *args[] = {"./logger", NULL};
        execv("./logger", args);
    }

    // Matches
    for(int i=0;i<MATCHES;i++) {

        if(fork()==0) {

            close(pipefd[0]);

            char fd_str[10];
            sprintf(fd_str, "%d", pipefd[1]);

            char *args[] = {"./match", fd_str, NULL};
            execv("./match", args);
        }
    }

    close(pipefd[1]);

    char buf[100];

    while(read(pipefd[0], buf, sizeof(buf)) > 0) {

        int player = buf[0] - '0';

        sem_wait(sem);
        lb[player]++;
        sem_post(sem);

        printf("Controller: Player %d won\n", player+1);

        // send to logger
        mq_send(mq, buf, strlen(buf)+1, 0);
    }

    printf("\nSaving stats to file...\n");

    FILE *fp = fopen("players.txt","w");

    for(int i=0;i<MAX_PLAYERS;i++) {
        fprintf(fp,"Player %d Wins:%d\n", i+1, lb[i]);
    }

    fclose(fp);

    mq_send(mq,"exit",5,0);

    for(int i=0;i<MATCHES+1;i++) wait(NULL);

    return 0;
}
