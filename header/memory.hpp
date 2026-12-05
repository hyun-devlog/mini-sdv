/*
물리 메모리 관리자
- 실제 리눅스 커널은 RAM을 page라는 4KB 단위 조각으로 나눠서 관리
- 프로그램이 메모리를 달라고 하면 커널이 비어있는 page를 찾아 빌려주고, 프로그램이 끝나면 돌려받음

이 프로젝트에서는 다음과 같이 물리 메모리 관리자를 구현
1. 전체 메모리를 64개의 page로 나눔 (64 x 4KB = 256KB)
2. page 마다 '사용 중이면 1, 비어있으면 0'이라는 표시를 두고, 이런 표를 bitmap이라고 함
*/

#pragma once  // 전처리기 지시문 - 컴파일 전에 처리 | 이 파일을 한 번만 컴파일 하라는 의미

#include <bitset>  // std::bitset 사용
#include <cstdio>  // C의 printf 사용

// constexpr - 이 값은 컴파일할 때 이미 정해진 상수 (값을 바꿀 수 없음, 컴파일 시점에 값이 정해져 템플릿 인자나 배열
// 크기로 사용가능) const는 바꿀 수 없음만 보장하고 값이 실행 중에 정해질 수 있음 (constexpr는 컴파일 시점에 값이
// 정해짐)
constexpr int PAGE_SIZE = 4096;  // 4KB 페이지
constexpr int NUM_PAGES = 64;    // 총 64 page = 256KB

// class - 데이터(멤버 변수)와 그 데이터를 다루는 함수(멤버 함수)를 하나로 묶는 사용자 정의 타입
class MemoryManager
{
  std::bitset<NUM_PAGES> used;  // 1 = 사용 중, used는 private (private이 아니면 같은 page를 두 process에 줄 수 있음)
public:                         // class 안에성 아무것도 사용하지 않으면 기본값 private
  // 빈 페이지 하나를 할당하고 번호를 반환 (실패 시 -1)
  // used가 반드시 alloc_page(), free_page()를 거치게 해서 규칙을 지키게 만듦
  int alloc_page()  // page 할당
  // First-Fit 방식 (page가 많으면 느리기 때문에, 실제 리눅스는 buddy allocator 방식 사용)
  {
    for (int i = 0; i < NUM_PAGES; i++)
    {
      if (!used[i])  // 처음으로 빈 page를 찾으면 사용 중으로 변경 후 page 번호를 돌려줌
      {
        used[i] = 1;
        return i;
      }
    }
    return -1;  // 반복문이 끝까지 돌았으면 빈 페이지가 없다는 의미
  }

  void free_page(int p)  // page 해제
  {
    if (p >= 0 && p < NUM_PAGES)  // short-circuit: 앞 조건이 거짓이면 뒤 조건 검사 안함
      used[p] = 0;
  }

  void info() const  // 상태 출력
  // 함수 뒤의 const - 이 함수는 객체의 멤버 변수를 바꾸지 않는다는 약속
  // %zu : size_t 타입 (부호 없는 크기)
  {
    printf("메모리: %zu/%d 페이지 사용 (%zu KB 남음)\n", used.count(), NUM_PAGES,
           (NUM_PAGES - used.count()) * PAGE_SIZE / 1024);
  }
};  // class 정의 끝에는 ;를 반드시 사용