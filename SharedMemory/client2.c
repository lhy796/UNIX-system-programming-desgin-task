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

pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER; // 뮤텍스 선언
void *wait_thread(void *args);
void *send_thread(void *args);
void *receive_thread(void *args);
int signal = 0;
int signal2 = 0;

int main() {
    key_t key = 60062;
    key_t key3 = 60063;
    // 공유 메모리 생성 또는 연결
    int shmid = shmget(key, SHM_SIZE, IPC_CREAT | 0666);
    int shm3id = shmget(key3, SHM_SIZE,IPC_CREAT| 0666);
    if (shmid == -1) {
        perror("shmget");
        exit(1);
    }

    // 공유 메모리에 연결
    char *shm3_ptr = shmat(shm3id,NULL,0);
    char *shm_ptr = shmat(shmid, NULL, 0);
    if (shm_ptr == (char *)(-1)) {
        perror("shmat");
        exit(1);
    }
    pthread_t send_t, receive_t, wait_t;
    if (pthread_create(&send_t, NULL, send_thread, (void *)shm3_ptr) != 0) {
        perror("Failed to create send thread");
        exit(EXIT_FAILURE);
    }
    sleep(1);
    if (pthread_create(&receive_t, NULL, receive_thread, (void *)shm_ptr) != 0) {
        perror("Failed to create receive thread");
        exit(EXIT_FAILURE);
    }
    if (pthread_create(&wait_t, NULL, wait_thread, (void*)shm_ptr) != 0) {
        perror("Failed to create wait thread");
        exit(EXIT_FAILURE);
    }
    pthread_join(send_t, NULL);
    pthread_join(receive_t, NULL);
    pthread_join(wait_t,NULL);   
    shmdt(shm_ptr);
    // 데이터 전송 함수 호출
   // receive(shm_ptr);

    // 공유 메모리 해제

    
    return 0;
}

void *send_thread(void *args) {
    char *shm_ptr = (char *)args;
    

    FILE *fp = fopen("./directory_client2/dataB.txt", "r");
    if (fp == NULL) {
        perror("파일 열기 실패\n");
        exit(1);
    }

    char str[BUF_SIZE];
    

    while (fgets(str, sizeof(str), fp) != NULL) {
        // 데이터를 공유 메모리에 복사
        pthread_mutex_lock(&mutex);
        strcpy(shm_ptr, str);
        pthread_mutex_unlock(&mutex);
        // 서버가 데이터를 처리할 동안 대기
        sleep(1);
    }
    
    
    fclose(fp);
    pthread_mutex_lock(&mutex);
    signal = 1;
    pthread_mutex_unlock(&mutex);
 
    pthread_exit(NULL);
}

void *receive_thread(void *args) {
    char *shm_ptr = (char *)args;
    
    while(1){
        if(strlen(shm_ptr)>0){break;}
    }

    FILE *outputFile = fopen("./directory_client2/receive_from_server.txt", "w");
    if (!outputFile) {
        perror("파일 열기 실패");
        exit(1);
    }

    fprintf(outputFile, "%s", shm_ptr);
    fclose(outputFile);

    
    
    
    pthread_mutex_lock(&mutex);
        signal2 = 1;
        pthread_mutex_unlock(&mutex);
    memset(shm_ptr,0,SHM_SIZE);
    pthread_exit(NULL);
}
void *wait_thread(void *args) {

     char* shm_ptr = (char*)args;
     while(1){
     if(signal == 1 && signal2 == 1) break;
     }    
	// 어떤 특별한 작업도 수행하지 않는 대기 스레드
    // 모든 스레드가 종료될 때까지 대기
    pthread_join(pthread_self(), NULL);

    pthread_exit(NULL);
}

