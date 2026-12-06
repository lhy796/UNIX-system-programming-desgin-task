// UNIX시스템프로그래밍 6팀 - pipe

#include "pipe_header.h"

pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;   // Synchronization tool: mutex
pthread_mutex_t start_mutex = PTHREAD_MUTEX_INITIALIZER; 

static int* flag;

typedef struct info {
    FILE* fp;                // 파일을 가리키는 포인터
    char* filename;          // 접근하고자 하는 파일의 이름
    int* p;                  // 사용하고자 하는 파이프
} INFO;

INFO info;                   // 클라이언트 및 서버가 사용해야 할 정보를 담은 구조체
char buf[BUFSIZE];           // 파일의 일부를 일시적으로 저장하는 버퍼

int main() {    // Pipe를 통한 데이터 교환 실행

    // Pipe 구성
    //Client 1 -> p1[0] -> Server -> p1[1] -> Client2
    //Client 1 <- p2[0] -> Server <- p2[1] <- Client2

    int p1[2][2];            // 클라이언트1 ↔ 서버: p1[0], p2[0]을 이용하여 통신 수행           
    int p2[2][2];            // 서버 ↔ 클라이언트2: p1[1], p2[1]을 이용하여 통신 수행
    int pid[2];              // 프로세스 ID


    // 시간 측정 
    /*
    struct timespec 구조
    struct timespec {
        time_t tv_sec; // 초 (seconds)
        long tv_nsec;  // 나노초 (nanoseconds)
    }
    */
    struct timespec start, end;    // 시작 시간과 종료 시간 구조체 변수
    double accum;

    // 시간 측정 시작
    if (clock_gettime(CLOCK_MONOTONIC, &start)==-1) { // -1 반환시 error
        fprintf(stderr, "clock gettime()함수 에러 (start)");    //stderr : 기본출력장치 -> 에러
        perror("clock gettime() : ");       //errno의 값을 기반으로 상세한 오류 메시지를 출력
        return EXIT_FAILURE;
    }

    
    // Pipe Exception 원인 출력
    if (pipe(p1[0])==-1 ) { 
        // Client1 -> Server로 진행하기 위한 파이프 생성 실패
        fprintf(stderr, "Pipe() 생성 실패(p1[0])");
        perror("pipe (p1[0]) : ");       
        return 1;
    }
    if (pipe(p1[1])==-1) { 
        // Server -> Client2로 진행하기 위한 파이프 생성 실패
        fprintf(stderr, "Pipe() 생성 실패(p1[1])");
        perror("pipe (p1[1]) : ");       
        return 1;
    }
    if (pipe(p2[0])==-1) {
        // Client1 <- Server로 진행하기 위한 파이프 생성 실패
        fprintf(stderr, "Pipe() 생성 실패(p2[0])");
        perror("pipe (p2[0]) : "); 
        return 1;
    }
    if (pipe(p2[1])==-1) {
        // Server <- Client2로 진행하기 위한 파이프 생성 실패
        fprintf(stderr, "Pipe() 생성 실패(p2[1])");
        perror("pipe (p2[1]) : "); 
        return 1;
    }

    // Client와 Server 간 공유 메모리를 생성하여 전역 변수를 공유한다.
    flag = mmap(NULL,   // 메모리 시작주소를 지정하지 않고 시스템이 적절한 주소를 선택
                sizeof * flag,  //flag변수 크기만큼 메모리를 할당
                PROT_READ | PROT_WRITE,  // 할당된 메모리에 접근 권한을 허용 (read와 wrtie)
                MAP_ANONYMOUS | MAP_SHARED, //파일과 연결되지 않은 익명의 메모리 사용, 메모리를 공유
                -1, //위에 익명의 메모리를 사용하기에 FD값을 -1로 설정 
                0   //파일 offset를 나타내는 값
                ); 
    *flag = 0;  // flag의 초기값 0으로 설정

    // pid의 자식 프로세스를 생성하고 Client1을 호출 
    pid[0] = fork();
    switch (pid[0]) {
    case 0:
        //printf("Client1 의 p1[0](쓰기용), p2[0](읽기용)생성 (pid[0])\n");
        client1_run(p1[0], p2[0]);     // Client1 의 p1[0](쓰기용), p2[0](읽기용) 연결
        return 0;
    case -1:
        fprintf(stderr, "Client1 pipe를 위한 fork() 오류");
        perror("pid[0] : ");
        return 1;   
    }

    // pid의 자식 프로세스를 생성하고 Client2을 호출
    pid[1] = fork();
    switch (pid[1]) {
    case 0:
        //printf("Client2 의 p1[1](읽기용), p2[1](쓰기용) 생성 (pid[1])\n");
        client2_run(p1[1], p2[1]);     // Client2 의 p1[1](읽기용), p2[1](쓰기용) 연결
        return 0;
    case -1:
        fprintf(stderr, "Client2 pipe를 위한 fork() 오류");
        perror("pid[1] : ");
        return 1;
    }

    // Server 실행
    server_run(p1, p2);

    // Client가 종료될 때 까지 대기
    wait(&pid[0]);
    wait(&pid[1]);

    // 작업이 끝난 공유메모리는 해제
    munmap(NULL, sizeof * flag);

    // 시간 측정 종료
    if (clock_gettime(CLOCK_MONOTONIC, &end) == -1) {
        fprintf(stderr, "clock gettime()함수 오류 (end)");
        perror("clock gettime() : ");
        return EXIT_FAILURE;
    }

    // 측정한 시간 출력
    accum = (end.tv_sec - start.tv_sec) + (double)(end.tv_nsec - start.tv_nsec) / (double)BILLION;
    printf("runTime: %.9fs\n", accum);
    return 0;
}

// synchronization 플래그 값 설정 (mutex)
void setFlag(int n) {
    pthread_mutex_lock(&start_mutex);
    (*flag) += n;
    //printf("flag = %d\n",(*flag));
    pthread_mutex_unlock(&start_mutex);
}

// 쓰레드 생성 함수
void createThread(void* func, void* arg) {
    pthread_t thread;
    int thr;
    if ((thr = pthread_create(&thread, //생성된 스레드의 ID가 저장될 포인터
                                NULL, //기본속성
                                func, //스레드에서 실행할 함수의 포인터
                                (void*)arg) //func에 전달될 인자
                                ) < 0) {
        fprintf(stderr, "pthread_create() 오류");
        perror("pthread_create() : ");
	exit(1);
    }
    pthread_join(thread, NULL); //부모 스레드가 자식 스레드의 종료를 기다림, 두 번째 인자 NULL로 반환 값은 없음
}

// Client1 실행 함수
void client1_run(int p1[2], int p2[2]) {
    // Client의 작업 수행 제어
    int check = CLIENT1_START; //Pipe_header.h의 define된 값 (3)

    printf("Client1 : 파일 송신 시작\n");

    // 텍스트 파일 data1.txt를 Server에 등록
    info.filename = "./client1/data1.txt";
    createThread(sendOnlyThread, (void*)p1);
    printf("Client1 : 파일 송신 완료\n");

    // 수신한 파일을 Server에 완전히 저장할 때 까지 wait
    createThread(waitThread, (void*)&check);

    printf("Client1 : 파일 수신 시작\n");
    // Server에서 Client2 수신한 data2.txt 파일을 송신
    info.filename = "./client1/fromServerdata2.txt";
    createThread(recvOnlyThread, (void*)p2);
    printf("Client1 : 파일 수신 완료\n");

    return;
}

// Client2 실행 함수 client1_run와 수행방식 동일
void client2_run(int p1[2], int p2[2]) {
    int check = CLIENT2_START;

    printf("Client2 : 파일 송신 시작\n");
    // 텍스트 파일 data2.txt를 Server에 등록
    info.filename = "./client2/data2.txt";
    createThread(sendOnlyThread, (void*)p2);
    printf("Client2 : 파일 송신 완료\n");

    // 수신한 파일을 Server에 완전히 저장할 때 까지 wait
    createThread(waitThread, (void*)&check);

    printf("Client2 : 파일 수신 시작\n");
    // Server에서 Client2에서 수신한 data2.txt 파일을 송신
    info.filename = "./client2/fromServerdata1.txt";
    createThread(recvOnlyThread, (void*)p1);
    printf("Client2 : 파일 수신 완료\n");

    return;
}

// server 실행 함수
void server_run(int p1[2][2], int p2[2][2]) {
    // Server 작업 수행 제어
    int check = SERVER_START;
    
    // Client가 데이터를 보낼때까지 wait
    printf("Server: Server 수신 대기 중...\n");
    createThread(waitThread, (void*)&check);

    // Client 1 -> Server(Thread 1)
    info.filename = "./server/fromClient1.txt";
    createThread(recvOnlyThread, (void*)p1[0]);
    printf("Server : data1.txt 수신 완료\n");

    // Client 2 -> Server(Thread 2)
    info.filename = "./server/fromClient2.txt";
    createThread(recvOnlyThread, (void*)p2[1]);
    printf("Server : data2.txt 수신 완료\n");
    
    // Server -> Client 1(Thread 3)
    info.filename = "./server/fromClient2.txt";
    createThread(sendOnlyThread, (void*)p2[0]);
    printf("Server : fromClient2.txt 송신 완료\n");

    // Server -> Client 2(Thread 4)
    info.filename = "./server/fromClient1.txt";
    createThread(sendOnlyThread, (void*)p1[1]);
    printf("Server : fromClient1.txt 송신 완료\n");

    return;
}

// 수신 전용 쓰레드 함수 
void* sendOnlyThread(void* arg) {
    int* pip = (int*)arg;

    //synchronization 로 mutex 사용
    pthread_mutex_lock(&mutex);

    // READ은 완료되었으므로 해제 READ = 0
    close(pip[READ]);
    // 전송할 파일
    readFile();

    // 파일 전송
    sendFile(pip);

    // 전송 완료 후 pipe 해제, 대상파일 close
    close(pip[WRITE]);
    fclose(info.fp);

    // synchronization mutex 해제
    pthread_mutex_unlock(&mutex);
    
    // 현재 실행중인 pthread 종료
    pthread_exit((void*)NULL);
}

// 송신 전용 쓰레드 함수
void* recvOnlyThread(void* arg) {
    int* pip = (int*)arg;

    //synchronization 로 mutex 사용
    pthread_mutex_lock(&mutex);

    // WRITE은 완료되었으므로 해제 WRITE = 1
    close(pip[WRITE]);

    // 보낼 파일 오픈, 읽고 쓰기 위해 비어 있는 2진 파일을 작성
    info.fp = fopen(info.filename, "wb+");

    // Server로 부터 받은 파일 데이터 작성
    recvFile(pip);

    // 다 쓴 pipe 및 filePointer close
    close(pip[READ]);
    fclose(info.fp);

    // synchronization mutex 해제
    pthread_mutex_unlock(&mutex);

    // 현재 실행중인 pthread 종료
    pthread_exit((void*)NULL);
}

// 대기 전용 쓰레드 함수
void* waitThread(void* arg) {
    int check = *((int*)arg);
    
    //synchronization 로 mutex 사용
    pthread_mutex_lock(&mutex);
    
    // flag와 check가 동일할 때까지 대기
    while ((*flag) != check) {
        // 조건이 만족할 때 까지 무한 loop
    }
    
    // synchronization mutex 해제
    pthread_mutex_unlock(&mutex);

    // 현재 실행중인 pthread 종료
    pthread_exit((void*)NULL);
}

// 파일을 버퍼 단위로 상대방에게 송신
void sendFile(int p[2]) {
    int cnt = 0;
    int total = 0;
    int tmp = 0;

    // 사용할 버퍼 초기화
    memset(buf, 0, sizeof(buf));

    // 파일을 버퍼 사이즈씩 읽어서 파이프를 통해 상대방에게 send
    while (feof(info.fp) == 0) {
        cnt = fread(buf, 1, BUFSIZE, info.fp);
        write(p[WRITE], buf, cnt);
        total += cnt;
        if (tmp == 0) {
                tmp = 1;
            setFlag(1);
	    switch(*flag){
	    	case 2:
			printf("flag = %d, Server send Start\n",*flag);
			break;
		case 3:
			printf("flag = %d, Client1 recv Start\n",*flag);
			break;
		case 4:
			printf("flag = %d, Client2 recv Start\n",*flag);
			break;
                defaul:
			printf("flag = %d, Server로 파일 전송 완료\n", *flag);
			break;
	    }
        }
    }

    printf("전체용량 : %d byte\t", total);
    return;
}

// file을 BUFSIZE로 상대방으로부터 수신
void recvFile(int p[2]) {
    int cnt = 0;
    int total = 0;

    // pipe의 O_NONBLOCK 플래그 설정
    if (fcntl(p[READ], F_SETFL, O_NONBLOCK) == -1) {
        fprintf(stderr, "fcntl call 에러 : ");
        return;
    }

    // 버퍼 초기화
    memset(buf, 0, sizeof(buf));

    while (true) {
        // pipe로 부터 받은 데이터 저장
        if (cnt < 0) {
            break;
        }

        // p[READ]에서 데이터를 BUFSIZE만큼 받아 buf에 저장
        cnt = read(p[READ], buf, BUFSIZE);
        if (cnt == -1) {
            // pipe에 아무것도 없는지 검사
            //read 함수 호출 후 에러가 EAGAIN인 경우를 처리하는 부분
            //EAGAIN은 리소스가 잠겨있어서 현재 바로 읽을 수 없는(non-blocking) 상태
            if (errno == EAGAIN) {
                continue;
            }
            // pipe로부터 데이터를 읽는 과정에서 오류가 발생
            else {
                fprintf(stderr, "pipe read call 오류");
                exit(1);
            }
        }
        // 읽은 데이터의 양이 0이면 데이터 전송 완료
        else if (cnt == 0) {
            break;
        }

        // 버퍼의 내용을 파일로 저장
        fwrite(buf, cnt, 1, info.fp);
        total += cnt;
    }

    printf("전체용량 : %d byte\t", total);
    return;
}

// 파일을 읽기 위해 파일 포인터 set
void readFile() {
    if (!(info.fp = fopen(info.filename, "rb"))) {
        perror("존재하지 않는 파일입니다.");
        exit(EXIT_FAILURE);
    }
}


