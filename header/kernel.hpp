/*
이 프로젝트에서 kernel.hpp는 2가지를 수행함
1. boot : 시스템을 시작하고 첫 프로세스를 만듦
2. syscall : 프로그램이 커널에 일을 부탁하는 유일한 창구

syscall이 필요한 이유
- 실제 컴퓨터에서는 일반 프로그램(사용자 영역, user space)이 하드웨어나 커널의 데이터에 직접 접근 불가
- CPU가 하드웨어 수준에서 막음
- 그래서 커널에게 부탁해야 함, 이것이 syscall
*/

#pragma once

#include "memory.hpp"
#include "scheduler.hpp"
#include "vfs.hpp"

// 시스템 콜 번호 (리눅스의 syscall table 구현)
// enum 사용 이유 - 시스템 콜은 정수로 다뤄지는 것이 더 자연스러움
enum Syscall
{
  SYS_SPAWN,  // 이름(s1), 작업량(n1), 페이지 수(n2)
  SYS_KILL,   // pid(n1)
  SYS_WRITE,  // 파일 이름(s1), 내용(s2)
  SYS_READ,   // 파일 이름(s1), 결과물 받을 칸(s2)
  SYS_UNLINK  // 파일 이름(s1)
};

// 시스템 콜 인자
struct Args
{
  std::string s1, s2;
  int n1 = 0, n2 = 0;
};

class Kernel
{
public:
  // composition - 객체를 멤버로 갖는 것
  MemoryManager mm;
  Scheduler sched{ mm };
  VFS fs;

  // 부팅 - 실제로는 Kernel k;를 선언하면 생성자들이 끝냄
  void boot()
  {
    printf("Mini Linux Kernel 부팅 중...\n");
    printf("    [ok] 메모리 관리자 (%d 페이지)\n", NUM_PAGES);
    printf("    [ok] 스케줄러 (라운드 로빈, time slice=%d)\n", Scheduler::TIME_SLICE);
    printf("    [ok] ramfs 마운트\n");
    fs.write("motd", "Welcome to Mini Linux Kernel!");
    sched.spawn("init", 3, 1);  // 첫 프로세스
    printf("부팅 완료. 'help'를 입력하세요.\n\n");
  }

  // 시스템 콜 처리
  // 사용자 영역 -> 커널 진입점. 반환값 < 0 이면 오류
  // Syscall no - 몇 번 시스템 콜인지
  // Args& a - const가 없는 이유는 SYS_READ에서 a.s2로 값을 넣어서 돌려주어야 하기 때문
  int syscall(Syscall no, Args& a)
  {
    switch (no)
    {
      case SYS_SPAWN:
        return sched.spawn(a.s1, a.n1, a.n2);
      case SYS_KILL:
        return sched.kill(a.n1) ? 0 : -1;
      case SYS_WRITE:
        fs.write(a.s1, a.s2);
        return 0;
      case SYS_READ:
        return fs.read(a.s1, a.s2) ? 0 : -1;
      case SYS_UNLINK:
        return fs.remove(a.s1) ? 0 : -1;
    }
    return -1;
  }
};