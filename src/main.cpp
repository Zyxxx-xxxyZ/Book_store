#include <iostream>

#include "core/system.h"

int main() {
  std::ios::sync_with_stdio(false);
  std::cin.tie(nullptr);
  BookstoreSystem system;
  system.run(std::cin, std::cout);
  return 0;
}
