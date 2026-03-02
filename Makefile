.PHONY: build run clean test rebuild

build: clean
	mkdir build
	cd build && cmake .. && cmake --build .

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
