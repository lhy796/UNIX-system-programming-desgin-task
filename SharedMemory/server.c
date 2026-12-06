#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <unistd.h>
#include <pthread.h>
#include <time.h>

#define BUF_SIZE 1024
#define SHM_SIZE 1024

#define CLIENT1_FILE "./directory_server/receive_from_client1.txt"
#define CLIENT2_FILE "./directory_server/receive_from_client2.txt"
pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER; // 뮤텍스 선언

void *handle_client(void *args);
void *handle_client2(void *args);
int signal = 0;
int signal2 = 0;
void *pthread_dummy_function(void *arg) {
    int shmid = ((int *)arg)[0];
    int shm2id = ((int *)arg)[1];
    int shm3id = ((int*) arg)[2];
    int shm4id = ((int*) arg)[3];

    char *shm_ptr = shmat(shmid, NULL, 0);
    char *shm2_ptr = shmat (shm2id,NULL,0);
    char *shm3_ptr = shmat(shm3id, NULL, 0);
    char *shm4_ptr = shmat (shm4id,NULL,0);
    
	// 아무 작업도 수행하지 않음
    while(1){
        if(signal2 == 1&& signal == 1) break;
    }
     memset(shm_ptr, 0, SHM_SIZE);
    shmdt(shm_ptr);
    shmdt(shm2_ptr);


    memset(shm3_ptr, 0, SHM_SIZE);
    shmdt(shm3_ptr);
   
    shmdt(shm4_ptr);
 
    pthread_exit(NULL);
}

int main() {
    struct timespec start_time, end_time;
    double accum;
    printf("엔터를 눌러서 시작\n");
    getchar();
    // 시작 시간 기록
    if (clock_gettime(CLOCK_MONOTONIC, &start_time) == -1) {
        perror("clock_gettime");
        exit(EXIT_FAILURE);
    }
    
    key_t key = 60061;
    key_t key2 = 60062;
    key_t key3 = 60063;
    key_t key4 = 60064;
    int shmid = shmget(key, SHM_SIZE, IPC_CREAT | 0666);
    int shm2id = shmget(key2, SHM_SIZE, IPC_CREAT | 0666);
    int shm3id = shmget(key3, SHM_SIZE, IPC_CREAT | 0666);
    int shm4id = shmget(key4, SHM_SIZE, IPC_CREAT | 0666);

    int thread_args[4] = {shmid, shm2id,shm3id,shm4id};

    if (shmid == -1 || shm2id == -1) {
        perror("shmget");
        exit(1);
    }
    pthread_t wait_thread;
    if (pthread_create(&wait_thread, NULL, &pthread_dummy_function, (void*)thread_args) != 0) {
        perror("Failed to create wait thread");
        exit(EXIT_FAILURE);
    }

    // 첫 번째 클라이언트를 처리하는 스레드 생성
    pthread_t thread1;
    if (pthread_create(&thread1, NULL, handle_client, (void *)thread_args) != 0) {
        perror("Failed to create thread 1");
        exit(EXIT_FAILURE);
    }
    // 두 번째 클라이언트를 처리하는 스레드 생성
    pthread_t thread2;
    if (pthread_create(&thread2, NULL, handle_client2, (void *)thread_args) != 0) {
        perror("Failed to create thread 2");
        exit(EXIT_FAILURE);
    }

     pthread_join(thread1, NULL);
     pthread_join(thread2, NULL);
    pthread_join(wait_thread, NULL);
    // 대기 스레드 종료


    
    
    if (clock_gettime(CLOCK_MONOTONIC, &end_time) == -1) {
        perror("clock_gettime");
        exit(EXIT_FAILURE);
    }


    // 실행 시간 계산 및 출력 (단위: 초)
    double elapsed_time = (end_time.tv_sec - start_time.tv_sec) +
                          (end_time.tv_nsec - start_time.tv_nsec) / 1e9;
    printf("Elapsed Time: %.9f seconds\n", elapsed_time);
    
    return 0;
}

void *handle_client(void *args) {
    int shmid = ((int *)args)[0];
    int shm2id = ((int *)args)[1];
   // pthread_mutex_lock(&mutex);

    char *shm_ptr = shmat(shmid, NULL, 0);
     char *shm2_ptr = shmat(shm2id, NULL, 0);
    
    
    printf("서버: 클라이언트로부터 데이터를 기다리는 중...\n");
    while (1) {
        if(strlen(shm_ptr) > 0 ){
            break;

	}
    }
    
    printf("서버: 받은 데이터:\n%s\n", shm_ptr);
    
   
    FILE *outputFile = fopen(CLIENT1_FILE, "w");
    if (!outputFile) {
        perror("파일 열기 실패");
        exit(1);
    }
    
    fprintf(outputFile, "%s", shm_ptr);
    fclose(outputFile);
   
    
    pthread_mutex_lock(&mutex);
    memcpy(shm2_ptr, shm_ptr, BUF_SIZE);
    pthread_mutex_unlock(&mutex);
    
   
    pthread_mutex_lock(&mutex);
    signal = 1;
    pthread_mutex_unlock(&mutex);

    pthread_exit(NULL);
}

void *handle_client2(void *args) { 
    int shmid = ((int *)args)[3];
    int shm2id = ((int *)args)[2];
   // pthread_mutex_lock(&mutex);

    char *shm2_ptr = shmat(shm2id, NULL, 0);
    char *shm_ptr = shmat(shmid, NULL, 0);
    if (shm_ptr == (char *)(-1)) {
        perror("shmat");
        exit(1);
    }
    if (shm2_ptr == (char *)(-1)) {
        perror("shmat");
        exit(1);
    }
    
    printf("서버: 클라이언트2로부터 데이터를 기다리는 중...\n");
    while (1) {	   
         if(strlen(shm2_ptr)>0){
            break;
	}
    }
  // pthread_mutex_lock(&mutex);
    printf("서버: 받은 데이터2:\n%s\n", shm2_ptr);
 

    FILE *outputFile = fopen(CLIENT2_FILE, "w");
    if (!outputFile) {
        perror("파일 열기 실패");
        
        exit(1);
    }
    
    pthread_mutex_lock(&mutex);
    fprintf(outputFile, "%s", shm2_ptr);
    pthread_mutex_unlock(&mutex);

    fclose(outputFile);
    

    //
    
    pthread_mutex_lock(&mutex);
    memcpy(shm_ptr, shm2_ptr, BUF_SIZE);
    pthread_mutex_unlock(&mutex);

    pthread_mutex_lock(&mutex);
    signal2 = 1;
    pthread_mutex_unlock(&mutex);
    pthread_exit(NULL);
}
