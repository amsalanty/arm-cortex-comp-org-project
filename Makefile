CXX = g++
CXXFLAGS = -O2 -Wall

iss: src/*.cpp
	$(CXX) $(CXXFLAGS) -o iss src/*.cpp

clean:
	rm -f iss
