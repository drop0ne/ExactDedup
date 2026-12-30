CC ?= cc
CXX ?= c++
FLAGS ?= -O2
WARN = -Wall -Wextra -Wconversion -Wpedantic -Werror
.PHONY: all test clean
all: build/dedup-c build/dedup-cpp
build:
	mkdir -p $@
build/dedup-c: c/exact_dedup.c c/main.c c/exact_dedup.h filter.h | build
	$(CC) -std=c11 $(WARN) $(FLAGS) c/exact_dedup.c c/main.c -o $@
build/dedup-cpp: cpp/exact_dedup.hpp cpp/main.cpp filter.h | build
	$(CXX) -std=c++17 $(WARN) $(FLAGS) cpp/main.cpp -o $@
test: all
	$(CC) -std=c11 $(WARN) $(FLAGS) c/exact_dedup.c tests/api.c -o build/test-c
	$(CXX) -std=c++17 $(WARN) $(FLAGS) tests/api.cpp -o build/test-cpp
	./build/test-c
	./build/test-cpp
	python3 tests/check.py
clean:
	$(RM) build/dedup-c build/dedup-cpp build/test-c build/test-cpp
