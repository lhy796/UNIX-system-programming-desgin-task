# UNIX-system-programming-desgin-task
UNIX 시스템 프로그래밍 설계과제

# 수행 방법
2인 1팀 별 수행

# 목표
1. Client간 통신을 할 때 Server를 통하여 대용량의 파일을 전송
2. Client와 Server 프로세스가 Advanced IPC 기법을 이용하여 통신을 수행
3. Client와 Server 프로세스가 pipe를 이용하여 통신을 수행
4. 한 프로세스당 여러 개의 스레드를 활용하 미디어파일 전송을 효율적으로 처리


# 프로젝트명: txt파일 전송 시스템
팀명: 6조

팀원: 2018152034 임회영, 2019152013 김정철

제출일: 2023년 12월 12일

[프로젝트 설명]
여러 클라이언트가 서버와 통신하여 텍스트 파일을 송수신한다.
송수신은 IPC 기법 중 Shared Memory와 Pipe기법을 사용하여 두 기법의 성능 차이를 비교하였다.
송수신 과정에서 synchronization tool중 Mutex를 사용하여 경쟁상태 발생을 방지하였다.

[요구사항 분석]
1. 각 프로세스는 3개 이상의 스레드를 생성
2. 각 클라이언트는 서버를 거쳐 다른 클라이언트에게 txt파일을 보내며 서버는 해당 파일을 서버디렉토리에 저장
3. 각 클라이언트는 상대에게 받은 txt파일을 자신의 디렉토리에 저장

[소스 파일]
Shared Memony : Makefile, client1.c client2.c server.c clear.c
Pipe : Makefile, pipe.c pipe_hearder.c

[실행 파일]
Shared Memory : server.out, client1.out, client2.out
Pipe : ./pipe

[컴파일]
make 명령을 통해 컴파일

[실행 방법]
1. Shared Memory
	- 3개의 창을 준비하고 우선 server.out을 한다.
	- 이후 남은 두 창에는 각각 client1.out, client2.out을 한다
	- server.out 창에서 엔터를 눌러서 실행.
2. pipe
	- ./pipe를 한다.
	- make delete 를 치면 make로 생성한 파일을 삭제합니다.


[데모 시나리오]
1. shared memory
서버는 미리 켜져 있다.
클라이언트 1과 클라이언트 2는 미리 켜져있는 서버에 접속하여 파일을 각자의 공유 메모리 공간에 넣는다
서버는 그 파일들을 서버의 디렉토리에 저장하고 다른 클라이언트와 연결된 공유 메모리 공간에 보낸다
각 클라이언트는 공유 메모리 공간에서 데이터를 읽어와서 자신의 디렉토리에 저장한다.

2. pipe
서버와 두 개의 클라이언트, 총 세 개의 프로세스가 생성됩니다.
서버는 Client1과 Client2로 부터 파일을 수신받을 준비를 합니다.

Client1 동작
Client1은 data1.txt를 Server에 송신하고 Server로 부터 수신받을 준비를 합니다.
Client2 동작
Client2는 data2.txt를 Server에 송신하고 Server로 부터 수신받을 준비를 합니다.

Server는 Client1으로부터 수신한 데이터를 fromClient1.txt로 저장하고 Client2로부터 수신한 데이터를 fromClient2.txt로 저장합니다.

Server는 Client1과 Client2로부터 저장한 파일을 송신합니다.

Client1과 Client2는 Sever로부터 파일을 수신받습니다.

동기화 및 종료
각 클라이언트는 파일 송수신 후에 대기를 수행하며, 모든 작업이 완료될 때까지 기다립니다.
Server는 모든 파일 송수신이 완료되면 종료됩니다.
각 클라이언트는 각자의 작업이 모두 완료되면 종료됩니다.


