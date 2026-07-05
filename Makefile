CXX := g++
CXXFLAGS := -std=c++17 -O2 -Wall -Wextra

.PHONY: all phase1 phase2 phase3 clean

all: phase1 phase2 phase3

phase1:
	$(CXX) $(CXXFLAGS) -IPhase-1 Phase-1/main.cpp -o phase1

phase2:
	$(CXX) $(CXXFLAGS) -IPhase-2 -IPhase-1 Phase-2/main.cpp -o phase2

phase3:
	$(CXX) $(CXXFLAGS) -IPhase-3 -IPhase-1 Phase-3/main.cpp -o phase3

clean:
	rm -f phase1 phase2 phase3
