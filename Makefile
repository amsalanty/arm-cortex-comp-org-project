CXX = g++
CXXFLAGS = -O2 -Wall -Isrc

# Every .cpp in src/ and in the per-member folders (src/a_loads_stores, ...).
# -Isrc lets the folder code #include "cpu.h", "decoder.h", ... from src/.
SRCS = $(wildcard src/*.cpp src/*/*.cpp)
HDRS = $(wildcard src/*.h src/*/*.h)

iss: $(SRCS) $(HDRS)
	$(CXX) $(CXXFLAGS) -o iss $(SRCS)

clean:
	rm -f iss

.PHONY: clean
