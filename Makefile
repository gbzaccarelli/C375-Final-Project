ile
CXX      ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra
HEADERS  := tsp_model.hpp baselines.hpp elastic_ring.hpp my_solver.hpp
 
# Works on Windows (cmd/PowerShell + mingw32-make) and Linux/macOS.
ifeq ($(OS),Windows_NT)
  EXE   := tsp.exe
  RUN   := .\tsp.exe
  CLEAN := -del /Q /F tsp.exe best_tour.svg 2>nul
else
  EXE   := tsp
  RUN   := ./tsp
  CLEAN := rm -f tsp best_tour.svg
endif
 
$(EXE): main.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) -o $@ main.cpp
 
run: $(EXE)
	$(RUN)
 
clean:
	$(CLEAN)
 
.PHONY: run clean
 