.PHONY: build run clean test rebuild cppcheck asan configure ue lte_server all

.DEFAULT_GOAL := build

configure:
	mkdir -p build
	cd build && cmake ..

build: all

run: ue
	./build/ue

test: build
	cd build && ctest --output-on-failure

clean:
	rm -rf build

rebuild: clean build

cppcheck:
	cppcheck --enable=all --inconclusive --std=c++17 --suppress=missingIncludeSystem -Iinclude src/ tests/

asan: clean
	mkdir build
	cd build && cmake -DCMAKE_CXX_COMPILER=/usr/bin/clang++ -DENABLE_ASAN=ON .. && cmake --build .
	cd build && ctest --output-on-failure

# Новые цели
ue: configure
	cd build && cmake --build . --target ue

lte_server: configure
	cd build && cmake --build . --target lte_server

all: ue lte_server
