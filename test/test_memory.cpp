#include "memory.hpp"

int main()
{
  MemoryManager mm;
  int a = mm.alloc_page();  // 0번 할당
  int b = mm.alloc_page();  // 1번 할당
  // bitmap 상태 1 1 0 0

  printf("a=%d, b=%d\n", a, b);
  mm.info();  // 2/64 사용

  mm.free_page(a);  // 0번 반환
  // bitmap 상태 0 1 0 0

  int c = mm.alloc_page();  // 0번 할당
  // bitmap 상태 1 1 0 0
  printf("c=%d\n", c);
  mm.info();  // 2/64 사용
}