build: clean
	mkdir build
	cd build && cmake .. && cmake --build .

run:
	./build/protey_task

clean:
	rm -rf build
