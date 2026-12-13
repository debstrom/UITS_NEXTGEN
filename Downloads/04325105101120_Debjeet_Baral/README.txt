CSE0613222 DSA II Lab CEP | Debjeet Baral | 04325105101120 | Seed S = 1120
Part A: CEP-01 (metro.cpp)    Part B: CEP-05 (fiber.cpp)

Build (C++17):
  g++ -std=c++17 -O2 -Wall -Wextra metro.cpp -o metro
  g++ -std=c++17 -O2 -Wall -Wextra fiber.cpp -o fiber

Run:
  ./metro test | ./metro bench | ./metro full | ./metro run tests/metro_sample.txt
  ./fiber test | ./fiber bench | ./fiber run tests/fiber_sample.txt

Note: metro reads /proc/self/status for peak memory, so that figure is Linux only.
"metro run" writes merged_log.txt in the current folder.
