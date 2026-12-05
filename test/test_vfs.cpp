#include "vfs.hpp"

int main()
{
  VFS fs;
  fs.write("hello", "hi there");
  fs.write("motd", "Welcome!");
  fs.ls();

  std::string data;
  if (fs.read("hello", data))
    printf("hello 내용: %s\n", data.c_str());

  if (!fs.read("nope", data))
    printf("nope: 파일 없음\n");

  fs.write("hello", "changed");
  fs.read("hello", data);
  printf("덮어쓴 뒤: %s\n", data.c_str());

  printf("motd 삭제: %s\n", fs.remove("motd") ? "성공" : "실패");
  printf("motd 다시 삭제: %s\n", fs.remove("motd") ? "성공" : "실패");
  fs.ls();
}