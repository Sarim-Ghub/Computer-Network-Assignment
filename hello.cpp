// hello.cpp - test the compiler (Section 2.3)
#include <iostream>

#ifdef _WIN32
  #define PLATFORM "Windows"
#else
  #define PLATFORM "Linux"
#endif

int main() {
  std::cout << "C++ works on " << PLATFORM << "\n";
  return 0;
}
