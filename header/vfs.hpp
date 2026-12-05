/*
리눅스 커널에는 VFS(Virtual File System)이라는 계층 존재
- 디스크, USB, 메모리 .. 상관 없이 open, read, write 같은 방식으로 파일을 다룰 수 있게 함

이 프로젝트에서는 ramfs(디스크 없이 메모리에만 존재하는 파일시스템) 구현
- 구조 : 파일 이름(key) → 파일 내용(value)
- 이름으로 내용을 찾는 dictionary 같은 구조, C++에서는 map으로 구현
*/

// 메모리 위의 아주 단순한 파일 시스템
#pragma once

#include <map>     // std::map 사용
#include <string>  // std::string 사용
#include <cstdio>  // printf 사용

class VFS
{
  // key(순서대로 자동 정렬됨) - 파일 이름, value - 파일 내용
  // .first : 키, .second : 값
  std::map<std::string, std::string> files;  // 파일 이름 → 내용, private으로 write/read/remove를 거쳐야 함

public:
  // file 쓰기
  // std:: string : 값 전달 - 문자열 전체 복사
  // std::string& : 참조 전달 - 복사 없이 원본 그대로 사용, 바꾸기 가능
  // const std::string& : const 참조 전달 - 복사 없이 원본을 씀, 바꾸기 금지
  void write(const std::string& name, const std::string& data)
  {
    // name에 해당하는 키의 값에 접근 - 기존에 값이 있으면 기존 값 접근, 없으면 빈값으로 새로 만든 뒤 접근 (파일 생성)
    files[name] = data;
  }

  // 파일 읽기
  bool read(const std::string& name, std::string& out) const
  {
    // find('key'값) : key를 찾으면 그 원소를 가리키는 iterator(컨테이너 안의 위치를 가리키는 객체) 돌려줌
    // auto: compiler가 추론하게 하는 키워드
    auto it = files.find(name);
    if (it == files.end())  // end() : 마지막 원소 다음 (실제 원소가 없는 곳) - 못찾았다는 의미
      return false;
    // out(string& : 참조 전달)에 값을 넣으면 호출한 쪽의 변수에 결과가 담긴다.
    // out과 같은 매개변수를 출력 매개변수 - 반환 값으로는 성공/실패, 매개변수로는 실제 데이터 돌려주는 패턴
    out = it->second;  // key에 해당하는 value 돌려주기
    return true;
  }

  // 파일 삭제
  bool remove(const std::string& name)
  {
    // map.erase('key'값) : key를 지우고, 지운 원소 개수 반환
    return files.erase(name) > 0;
  }

  // 목록 보기
  void ls() const
  {
    // &(참조) 사용으로 원소를 복사하지 않아 빠름
    for (auto& [name, data] : files)
      // printf는 C 함수, std::string 못받아서, c_str()로 C 스타일로 변경해줘야 함
      printf("%-12s %zu bytes\n", name.c_str(), data.size());
  }
};