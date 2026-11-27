CXX ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -pthread

skilltracker: main.cpp ui.h
	$(CXX) $(CXXFLAGS) -o $@ main.cpp

run: skilltracker
	./skilltracker 8080

clean:
	rm -f skilltracker skills.db skills.db.tmp
