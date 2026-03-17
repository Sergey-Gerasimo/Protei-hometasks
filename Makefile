.PHONY: build run clean test rebuild cppcheck asan configure app server all

.DEFAULT_GOAL := build

configure:
	mkdir -p build
	cd build && cmake ..

build: configure
	cd build && cmake --build .

run: build
	./build/protey_task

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
app: configure
	cd build && cmake --build . --target protey_task

server: configure
	cd build && cmake --build . --target server

all: app server
