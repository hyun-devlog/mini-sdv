#include "kernel.hpp"

int main()
{
  Kernel k;
  k.boot();

  // 프로세스 생성 - SYS_SPAWN
  Args a;
  a.s1 = "shell";
  a.n1 = 4;
  a.n2 = 2;

  int pid = k.syscall(SYS_SPAWN, a);
  printf("SYS_SPAWN -> pid %d\n", pid);
  k.sched.ps();
  k.mm.info();

  // 파일 쓰기/읽기 - SYS_WRITE, SYS_READ
  Args w;
  w.s1 = "hello";
  w.s2 = "hi there";
  k.syscall(SYS_WRITE, w);

  Args r;
  r.s1 = "hello";
  if (k.syscall(SYS_READ, r) == 0)
  {
    printf("SYS_READ hello -> %s\n", r.s2.c_str());
  }

  r.s1 = "nope";
  printf("SYS_READ nope -> %d\n", k.syscall(SYS_READ, r));

  // 삭제와 kill
  Args u;
  u.s1 = "motd";
  printf("SYS_UNLINK motd -> %d\n", k.syscall(SYS_UNLINK, u));
  k.fs.ls();

  Args kl;
  kl.n1 = pid;
  printf("SYS_KILL %d -> %d\n", pid, k.syscall(SYS_KILL, kl));
  kl.n1 = 99;
  printf("SYS_KILL 99 -> %d\n", k.syscall(SYS_KILL, kl));
  k.sched.ps();
  k.mm.info();
}