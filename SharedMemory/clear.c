#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <unistd.h>
#include <pthread.h>

#define BUF_SIZE 1024
#define SHM_SIZE 1024

int main() {
    key_t key = 60061;
    key_t key2 = 60062;


key_t key3 = 60063;
    key_t key4 = 60064;
int shm3id = shmget(key3, SHM_SIZE, IPC_CREAT | 0666);
    int shm4id = shmget(key4, SHM_SIZE, IPC_CREAT | 0666);
    int shmid = shmget(key, SHM_SIZE, IPC_CREAT | 0666);
    int shm2id = shmget(key2, SHM_SIZE, IPC_CREAT | 0666);
    int thread_args[2] = {shmid, shm2id};

    if (shmid == -1 || shm2id == -1) {
        perror("shmget");
        exit(1);
    }
    char *shm_ptr = shmat(shmid, NULL, 0);
    char *shm2_ptr = shmat (shm2id,NULL,0);
    char *shm3_ptr = shmat(shm3id, NULL, 0);
    char *shm4_ptr = shmat (shm4id,NULL,0);

    memset(shm_ptr, 0, SHM_SIZE);
    shmdt(shm_ptr);
    memset(shm2_ptr, 0, SHM_SIZE);
    shmdt(shm2_ptr);


memset(shm3_ptr, 0, SHM_SIZE);
    shmdt(shm3_ptr);
    memset(shm4_ptr, 0, SHM_SIZE);
    shmdt(shm4_ptr);

}


