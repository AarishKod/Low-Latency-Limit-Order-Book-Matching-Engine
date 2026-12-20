.PHONY: configure build tests clean

configure:
	cmake -S . -B build

build: configure
	cmake --build build

tests: build
	ctest --test-dir build --output-on-failure

clean:
	rm -rf build
