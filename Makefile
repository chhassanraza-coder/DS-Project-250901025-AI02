CXX      := g++
CXXFLAGS := -std=c++17 -O2 -Wall -Wextra -Wpedantic

all: bioscan gen benchmark

bioscan: src/main.cpp src/*.h
	$(CXX) $(CXXFLAGS) -o $@ src/main.cpp

gen: data_scripts/generate_dataset.cpp src/csv_io.h src/variant.h
	$(CXX) $(CXXFLAGS) -o $@ data_scripts/generate_dataset.cpp

benchmark: benchmarks/benchmark.cpp src/*.h
	$(CXX) $(CXXFLAGS) -o $@ benchmarks/benchmark.cpp

test_structures: tests/test_structures.cpp src/*.h
	$(CXX) $(CXXFLAGS) -fsanitize=address,undefined -g -o $@ tests/test_structures.cpp

test: test_structures
	./test_structures

dataset: gen
	./gen 100000 42 data/variants_100k.csv

bench: benchmark dataset
	bash benchmarks/run_all.sh
	python3 benchmarks/plot_results.py

clean:
	rm -f bioscan gen benchmark test_structures *.o
