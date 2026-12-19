




CXX      := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -Wpedantic -O2

SOURCES := main.cpp math3d.cpp mesh.cpp framebuffer.cpp renderer.cpp
OBJECTS := main.o math3d.o mesh.o framebuffer.o renderer.o



GENERATED_DIRS := frames_wireframe frames_opaque frames_lit_cube frames_torus

ifeq ($(OS),Windows_NT)
    TARGET := main.exe
    RUN    := $(TARGET)
    CLEAN  := cmd /c "del /Q /F main.exe *.o *.ppm *.png *.gif 2>NUL & rmdir /S /Q $(GENERATED_DIRS) 2>NUL"
else
    TARGET := main
    RUN    := ./$(TARGET)
    CLEAN  := rm -f main main.exe *.o *.ppm *.png *.gif; rm -rf $(GENERATED_DIRS)
endif

.PHONY: all run clean

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CXX) $(CXXFLAGS) $(OBJECTS) -o $(TARGET)

main.o: main.cpp render_lab.h
	$(CXX) $(CXXFLAGS) -c main.cpp -o main.o

math3d.o: math3d.cpp render_lab.h
	$(CXX) $(CXXFLAGS) -c math3d.cpp -o math3d.o

mesh.o: mesh.cpp render_lab.h
	$(CXX) $(CXXFLAGS) -c mesh.cpp -o mesh.o

framebuffer.o: framebuffer.cpp render_lab.h
	$(CXX) $(CXXFLAGS) -c framebuffer.cpp -o framebuffer.o

renderer.o: renderer.cpp render_lab.h
	$(CXX) $(CXXFLAGS) -c renderer.cpp -o renderer.o

run: $(TARGET)
	$(RUN)

clean:
	$(CLEAN)
