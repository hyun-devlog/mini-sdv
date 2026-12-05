/*
CPU는 한 번에 하나의 프로그램만 실행 가능
- 커널의 스케줄러가 프로그램들을 아주 짧은 시간씩 번갈아 실행해서, 동시에 돌아가는 것처럼 보이게 함

이 프로젝트에는 2가지가 구현됨
- Task : 프로세스 하나의 정보, 리눅스에서는 task_struct 구조체
- Scheduler : 프로세스들을 round robin 방식으로 돌아가며 실행

Round Robin : 줄을 서서 차례대로 실행하는 방식

대기열: [init] [shell] [daemon]
- 맨 앞의 init를 꺼내 2 tick 실행, 아직 일이 남으면 맨 뒤로 다시 줄 서기

대기열: [shell] [daemon] [init]

tick : timer가 한 번 울리는 시간 단위, 실제로는 하드웨어 타이머가 1초에 수백-수천번 인터럽트를 걸고, 그때마다 커널이
다음 차례를 판단. 한 번 실행할 때 주는 시간 (ex. 2 tick)을 time slice라고 함.
*/

#pragma once

#include <deque>       // std::deque(대기열)
#include <string>      // std::string (프로세스 이름)
#include <vector>      // std::vector (페이지 목록)
#include <algorithm>   // std::min
#include <cstdio>      // printf
#include "memory.hpp"  // MemoryManager

// 상태 이름 붙이기
enum class State
{
  READY,    // 실행 대기
  RUNNING,  // CPU에서 실행 중
  DONE      // 종료
};

// 프로세스 정보
struct Task  // struct는 기본이 public - scheduler가 자유롭게 읽고 쓰는 정보
{
  int pid;                     // Process ID
  std::string name;            // 프로그램 이름
  State state = State::READY;  // 현재 상태 - 기본값이 READY
  int work;                    // 남은 작업량(tick 수) - 프로그램이 언제 끝날지 알기 위해 넣은 값(실제로는 없음)
  std::vector<int> pages;      // 이 프로세스가 가진 메모리 페이지
};

class Scheduler
{
  // class 멤버 변수
  std::deque<Task> queue;  // 실행 대기열 - 라운드 로빈은 앞에서 꺼내고 (pop_front), 뒤에서 넣음 (push_back)
  int next_pid = 1;        // 다음에 만들 프로세스 줄 번호 (리눅스 첫 프로세스 init(systemd) pid = 1)
  MemoryManager& mm;       // 참조 변수 - 스케줄러가 자신의 메모리 관리자를 갖는 것이 아닌 커널에 있는 메모리 관리자를
                           // 가리키기만 함

public:
  // static constexpr - 클래스 전체가 공유하는 상수
  // static이 붙은 멤버는 객체마다가 아닌 클래스에 1개만 존재 (객체 없이 클래스 이름으로 바로 접근 가능)
  static constexpr int TIME_SLICE = 2;  // 한 번에 실행할 tick 수

  // 생성자 - 클래스 이름과 같고, 반환 타입이 없음 (객체를 만들 때 자동 호출)
  // : mm(m) - 멤버 변수를 만들어지는 순간에 초기화
  // explicit - 명시적으로 생성할 때만 허용
  explicit Scheduler(MemoryManager& m) : mm(m)
  // {} 안에 mm = m; 을 넣으면 멤버가 이미 만들어진 후이므로, 컴파일 오류 발생
  // 참조는 만들 때 대상을 정해야 함. (참조 멤버와 const 멤버는 반드시 초기화 리스트로 초기화)
  {
  }

  // spawn - 프로세스 생성
  // fork(프로세스 복제) + exec(새 프로그램 실행) 역할 : 새 프로세스 생성
  int spawn(const std::string& name, int work, int npages)
  {
    // 집합체 초기화 - 선언 순서대로 초기화
    Task t{ next_pid++, name, State::READY, work, {} };
    for (int i = 0; i < npages; i++)
    {
      // 메모리 할당 반복 (요청한 페이지 수(npages)만큼 alloc_page 호출)
      int p = mm.alloc_page();
      if (p < 0)  // 할당 실패 - 프로세스는 받은 만큼의 페이지만 가진 채 생성
      {
        printf("메모리 부족!\n");
        break;
      }
      t.pages.push_back(p);
    }
    queue.push_back(t);  // 성공한 경우, push_back으로 page 번호를 프로세스의 목록에 추가 (프로세스가 끝날 때 이 목록을
                         // 보고 메모리 돌려줌)
    return t.pid;        // 새 pid 반환
  }

  // 타이머 인터럽트 한 번: 맨 앞 프로세스를 TIME_SLICE만큼 실행
  void tick()
  {
    if (queue.empty())  // 실제 리눅스도 실행할 프로세스가 없을 때 idle task (pid 0)로 CPU를 쉬게 함
    {
      printf("[idle] 실행할 프로세스 없음\n");
      return;
    }
    Task t = queue.front();  // 맨 앞 원소 읽음 (꺼내지는 않음) - 복사본
    queue.pop_front();       // 맨 앞 원소 지움 (반환값 없음)
    t.state = State::RUNNING;
    int run = std::min(TIME_SLICE, t.work);
    t.work -= run;
    printf("[sched] pid %d (%s) %d tick 실행, 남은 작업 %d\n", t.pid, t.name.c_str(), run, t.work);
    if (t.work <= 0)  // 종료 메모리 반환
    {
      for (int p : t.pages)  // 작업이 끝난 경우, 가지고 있던 페이지 전부 반환
        mm.free_page(p);
      printf("[sched] pid %d 종료\n", t.pid);
    }
    else  // 다시 대기열 뒤로
    {
      t.state = State::READY;  // 아직 작업이 남은 경우
      queue.push_back(t);      // 다시 줄 세우기
    }
  }

  // 강제 종료
  bool kill(int pid)
  {
    for (auto it = queue.begin(); it != queue.end(); ++it)
    {
      if (it->pid == pid)
      {
        for (int p : it->pages)  // process가 가진 메모리 전부 반환
        {
          mm.free_page(p);
        }
        queue.erase(it);  // 대기열에서 프로세스 지우기
        return true;
      }
    }
    return false;
  }

  // 프로세스 목록
  void ps() const  // 읽기만 하므로 const
  {
    printf("PID NAME        WORK    PAGES\n");
    for (auto& t : queue)
    {
      printf("%-4d %-11s %-5d %zu\n", t.pid, t.name.c_str(), t.work, t.pages.size());
    }
  }
};
