// 부팅 후 간단한 shell 실행 (사용자 영역)
#include <iostream>    // std:;cin, std::cout, std::getline
#include <sstream>     // std::istringstream
#include "kernel.hpp"  // Kernel, Args, SYS_, ...

int main()
{
  Kernel k;  // 실행 되는 순간 mm -> sched -> fs 순으로 생성
  k.boot();

  std::string line;
  // flush: 버퍼에 모았다가 한번에 출력, \n이 없는 프롬프트는 버퍼에 머물러서 화면에 안보일 수 있음
  // std::getline(std::cin, line): Enter를 누를 때까지 한 줄 전체를 읽어 line에 넣음
  // 쉼표 연산자로 (A, B)이면 A를 실행하고, 그 다음 B를 실행하고, 전체 결과는 B 값이 됨
  while (std::cout << "minik$ " << std::flush, std::getline(std::cin, line))
  {
    // 한 줄을 단어로 나누기
    std::istringstream in(line);
    std::string cmd;
    in >> cmd;
    Args a;

    if (cmd == "help")
    {
      puts(
          "run <이름> <작업량> <페이지수>  프로세스 생성\n"
          "kill <pid>                    프로세스 종료\n"
          "tick [n]                      타이머 n번 진행\n"
          "ps | mem | ls                 상태 보기\n"
          "write <파일> <내용>           파일 쓰기\n"
          "cat <파일> | rm <파일>        파일 읽기/삭제\n"
          "exit                          종료");
    }
    else if (cmd == "run")
    {
      if (in >> a.s1 >> a.n1 >> a.n2)
        printf("pid %d 생성\n", k.syscall(SYS_SPAWN, a));
      else
        puts("사용법: run <이름> <작업량> <페이지수>");
    }
    else if (cmd == "kill")
    {
      in >> a.n1;
      puts(k.syscall(SYS_KILL, a) == 0 ? "종료됨" : "해당 pid 없음");
    }
    else if (cmd == "tick")
    {
      int n = 1;
      in >> n;
      while (n-- > 0)
        k.sched.tick();
    }
    else if (cmd == "ps")
      k.sched.ps();
    else if (cmd == "mem")
      k.mm.info();
    else if (cmd == "ls")
      k.fs.ls();
    else if (cmd == "write")
    {
      in >> a.s1;
      std::getline(in >> std::ws, a.s2);
      k.syscall(SYS_WRITE, a);
    }
    else if (cmd == "cat")
    {
      in >> a.s1;
      puts(k.syscall(SYS_READ, a) == 0 ? a.s2.c_str() : "파일 없음");
    }
    else if (cmd == "rm")
    {
      in >> a.s1;
      if (k.syscall(SYS_UNLINK, a) < 0)
        puts("파일 없음");
    }
    else if (cmd == "exit")
      break;
    else if (!cmd.empty())
      puts("알 수 없는 명령 (help 참고)");
  }
  puts("시스템 종료.");
}