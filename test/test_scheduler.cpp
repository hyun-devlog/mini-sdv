#include "scheduler.hpp"

int main()
{
  MemoryManager mm;
  Scheduler sched(mm);

  sched.spawn("init", 3, 1);
  sched.spawn("shell", 5, 2);
  sched.spawn("daemon", 2, 1);
  sched.ps();
  mm.info();

  printf("\n---타이머 5번---\n");
  for (int i = 0; i < 5; i++)
    sched.tick();

  printf("\n");
  sched.ps();
  mm.info();

  printf("\nkill 2: %s\n", sched.kill(2) ? "성공" : "실패");
  printf("kill 9: %s\n", sched.kill(9) ? "성공" : "실패");
  sched.ps();
  mm.info();
  sched.tick();
}