mkdir -p bin
clang -std=c11 -O3 -pthread ./Clang.c -o ./bin/Benchmark -lm
