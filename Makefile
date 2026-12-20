.PHONY: configure build tests clean

configure:
	cmake -S . -B build

build: configure
	cmake --build build --config Debug

tests: build
	ctest --test-dir build -C Debug --output-on-failure

clean:
	rm -rf build
