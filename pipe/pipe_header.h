#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <fcntl.h>
#include <errno.h>
#include <stdbool.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <sys/mman.h>
#include <pthread.h>
#include <time.h>

#define BUFSIZE 2048
#define NUM_THREADS 3   //쓰레드 수
#define BILLION 1000000000L

#define READ 0
#define WRITE 1
#define SERVER_START 2
#define CLIENT1_START 3
#define CLIENT2_START 4

void server_run(int p1[2][2], int p2[2][2]);             // Server 실행 함수
void client1_run(int p1[2], int p2[2]);                  // Client1 실행 함수
void client2_run(int p1[2], int p2[2]);                  // Client2 실행 함수


void sendFile(int p[2]);                             // BUFSIZE 단위로 pipe와 연결된 상대방에게 send
void recvFile(int p[2]);                             // BUFSIZE 단위로 pipe와 연결된 상대방으로부터 recv
void readFile();                                     // 읽기전용 파일 포인터 set

void* sendOnlyThread(void*);                             // send Thread 함수: 파일을 pipe를 통해 
void* recvOnlyThread(void*);                             // recv Thread 함수: 파일을 pipe를 통해 
void* waitThread(void*);                             // wait Thread 함수: 파일의 교환을 위한 
void createThread(void*, void*);                     // Thread 생성 함수
