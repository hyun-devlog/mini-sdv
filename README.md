# mini-linux-kernel

C++로 만든 작은 운영체제 커널 시뮬레이터
- 리눅스 커널의 핵심 구조인 메모리 관리, 프로세스 스케줄링, 파일시스템, 시스템 콜을 단순화해서 직접 구현

> 실제 하드웨어 위에서 부팅되는 커널이 아닌, 일반 프로그램으로 실행되면서 커널의 구조와 동작 원리를 구현

## 주요 기능 

| 모듈 | 파일 | 기능 |
| 메모리 관리자 | header/memory.hpp | 4KB 페이지 64개 (256KB)를 비트맵으로 관리, First-Fit 할당 |
| 파일시스템 | header/vfs.hpp | 메모리 위의 단순한 파일시스템(ramfs): 쓰기, 읽기, 삭제, 목록 |
| 스케줄러 | header/scheduler.hpp | 프로세스(Task) 생성과 종료, 라운드 로빈 스케줄링, 종료 시 메모리 회수 | 
| 커널 | header/kernel.hpp | 모듈 조립, 부팅, 시스템 콜 처리 |
| 셸 | main.cpp | 명령을 읽고 시스템 콜로 커널에 요청하는 사용자 영역 프로그램 |

---

## 구조 

```
사용자 영역     | main.cpp (shell)
------------------------------------------ <- syscall()로만 커널에 진입 
커널 영역       | Kernel (kernel.hpp)
                |- MemoryManager    (memory.hpp)
                |- Scheduler        (scheduler.hpp) - MemoryManager 참조 
                |_ VFS              (vfs.hpp)
```

---

## 폴더 구성 

```
mini-linux-kernel/
|- header/
|   |- memory.hpp       # 메모리 관리자
|   |- vfs.hpp          # 파일 시스템
|   |- scheduler.hpp    # 프로세스와 스케줄러 
|   |_ kernel.hpp       # 커널 본체와 시스템 콜
|- test/
|   |- test_memory.hpp  
|   |- test_vfs.hpp     
|   |- test_scheduler.hpp   
|   |_ test_kernel.hpp  
|_ main.cpp             # 셸 
```

---

## 빌드와 실행 

C++17을 지원하는 컴파일러(g++또는 clang++)가 필요. 빌드 결과물은 build/ 폴더에 생성 

```
mkdir -p build

# 커널 + 셸
g++ -std=c++17 -Wall -Iheader main.cpp -o build/minikernel
./build/minikernel

# 모듈별 테스트
g++ -std=c++17 -Wall -Iheader test/test_memory.cpp    -o build/test_memory
g++ -std=c++17 -Wall -Iheader test/test_vfs.cpp       -o build/test_vfs
g++ -std=c++17 -Wall -Iheader test/test_scheduler.cpp -o build/test_scheduler
g++ -std=c++17 -Wall -Iheader test/test_kernel.cpp    -o build/test_kernel
```

---

## 셸 명령어

| 명령 | 설명 |
|---|---|
| `run <이름> <작업량> <페이지수>` | 프로세스 생성 |
| `kill <pid>` | 프로세스 강제 종료 |
| `tick [n]` | 타이머를 n번 진행 (생략하면 1번) |
| `ps` | 프로세스 목록 |
| `mem` | 메모리 사용량 |
| `ls` | 파일 목록 |
| `write <파일> <내용>` | 파일 쓰기 (있으면 덮어씀) |
| `cat <파일>` | 파일 읽기 |
| `rm <파일>` | 파일 삭제 |
| `help` | 도움말 |
| `exit` | 종료 |

### 실행 예시 

```
MiniKernel 부팅 중...
  [ok] 메모리 관리자 (64 페이지)
  [ok] 스케줄러 (라운드 로빈, time slice=2)
  [ok] ramfs 마운트
부팅 완료. 'help'를 입력하세요.
 
minik$ run shell 5 3
pid 2 생성
minik$ ps
PID  NAME        WORK  PAGES
1    init        3     1
2    shell       5     3
minik$ tick 3
[sched] pid 1 (init) 2틱 실행, 남은 작업 1
[sched] pid 2 (shell) 2틱 실행, 남은 작업 3
[sched] pid 1 (init) 1틱 실행, 남은 작업 0
[sched] pid 1 종료
minik$ mem
메모리: 3/64 페이지 사용 (244 KB 남음)
minik$ write note hello world
minik$ ls
motd         22 bytes
note         11 bytes
minik$ cat note
hello world
minik$ kill 2
종료됨
minik$ mem
메모리: 0/64 페이지 사용 (256 KB 남음)
minik$ exit
시스템 종료.
```

---

## 모듈 설계 

### 메모리 관리자 
- 전체 메모리를 4KB **페이지** 64개로 나누고, `std::bitset<64>`로 각 페이지의 사용 여부를 기록합니다.
- `alloc_page()`는 0번부터 차례로 검사해 첫 번째 빈 페이지를 할당합니다(**First-Fit**). 빈 페이지가 없으면 `-1`을 반환합니다.
- `free_page()`는 범위 검사 후 페이지를 반환합니다.

### 파일 시스템 
- `std::map<std::string, std::string>`으로 **파일 이름 → 내용**을 저장합니다.
- 디렉터리 없이 모든 파일이 한곳에 있는 단순한 구조입니다.
- `read()`는 결과를 출력 매개변수로 돌려주고, 성공 여부를 `bool`로 반환합니다.

### 스케줄러 
- 프로세스 정보는 `Task` 구조체(pid, 이름, 상태, 남은 작업량, 페이지 목록)에 담습니다.
- 대기열은 `std::deque`로 관리하며, **라운드 로빈** 방식으로 맨 앞 프로세스를 타임 슬라이스(2틱)만큼 실행한 뒤 맨 뒤로 보냅니다.
- 프로세스가 끝나거나 `kill`되면 가지고 있던 페이지를 모두 메모리 관리자에 반환합니다.
- 메모리 관리자는 커널이 가진 객체를 **참조**로 공유합니다.

### 커널과 시스템 콜
- 부팅 시 각 모듈을 초기화하고, `motd` 파일과 첫 프로세스 `init`(pid 1)을 만듭니다.
- 사용자 영역은 `syscall(번호, 인자)`를 통해 커널에 요청합니다.

| 시스템 콜 | 기능 | 반환값 |
|---|---|---|
| `SYS_SPAWN` | 프로세스 생성 | 새 pid |
| `SYS_KILL` | 프로세스 종료 | 성공 0, 실패 -1 |
| `SYS_WRITE` | 파일 쓰기 | 0 |
| `SYS_READ` | 파일 읽기 | 성공 0, 실패 -1 |
| `SYS_UNLINK` | 파일 삭제 | 성공 0, 실패 -1 |

- 반환값 규칙(0 이상 성공, 음수 실패)은 리눅스 시스템 콜의 관례를 따릅니다.

---

## 실제 리눅스 커널과의 비교 

| 항목 | Mini Linux Kernel | 리눅스 커널 |
|---|---|---|
| 실행 환경 | macOS/Linux 위의 일반 프로그램 | 하드웨어 위에서 직접 실행 |
| 메모리 할당 | First-Fit 비트맵 | 버디 할당자 + SLUB, 가상 메모리와 페이지 테이블 |
| 프로세스 | `work` 값을 줄이는 시뮬레이션 | 실제 코드 실행, 문맥 교환, 독립된 주소 공간 |
| 스케줄링 | 라운드 로빈, `tick` 명령으로 진행 | EEVDF/CFS, 하드웨어 타이머 인터럽트 |
| 파일시스템 | `std::map` 하나 | VFS 계층, inode, 디렉터리 트리, 페이지 캐시 |
| 시스템 콜 | 일반 함수 호출 + `switch` | CPU 특권 모드 전환 + `sys_call_table` |
| 첫 프로세스 | `init` (pid 1) | `init` / `systemd` (pid 1) |
| 언어 | C++17 + STL | C (일부 Rust), 표준 라이브러리 사용 불가 |