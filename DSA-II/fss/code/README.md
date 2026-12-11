# CSE0613221 CEP, Problem 1: Emergency ambulance dispatch

## Compile
    g++ -std=c++17 -O2 ambulance.cpp -o ambulance

## Run
    ./ambulance < tests/10_example.txt
    ./ambulance --cache < tests/10_example.txt

On Windows use Command Prompt: `ambulance.exe < tests\10_example.txt`

## Input
    N M A H
    M lines: u v t
    A lines: station
    H lines: node beds
    Q
    Q lines: time CALL x CRITICAL|NORMAL
             time CLOSE u v
             time OPEN u v
             time DISCHARGE h
             time OUTAGE ON|OFF

## Tests
    g++ -std=c++17 -O2 gen.cpp -o gen
    g++ -std=c++17 -O2 run_tests.cpp -o run_tests
    g++ -std=c++17 -O2 check.cpp -o check

    ./gen 100000 2000 1 > big.txt     (nodes, events, seed)
    ./run_tests                       (named test cases)
    ./check                           (3000 random cases against brute force)

Compile ambulance.cpp first, in the same folder. Timing is printed to standard error; peak memory is reported on Linux only.
