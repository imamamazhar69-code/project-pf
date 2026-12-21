# Cross-platform Makefile for Rush Hour PF Project
CXX      = g++
CXXFLAGS = -Wall -Wextra -std=c++11 -O2
SRC      = 260201047_project.cpp

ifeq ($(OS),Windows_NT)
    TARGET = rush_hour.exe
    LIBS   = -lfreeglut -lopengl32 -lglu32
    RM_CMD = del /Q /F $(TARGET) 2>nul
else
    TARGET = rush_hour
    UNAME_S := $(shell uname -s)
    ifeq ($(UNAME_S), Darwin)
        LIBS = -framework GLUT -framework OpenGL
    else
        LIBS = -lglut -lGL -lGLU
    endif
    RM_CMD = rm -f $(TARGET)
endif

all: $(TARGET)

$(TARGET): $(SRC)
	$(CXX) $(CXXFLAGS) $(SRC) -o $(TARGET) $(LIBS)

run: $(TARGET)
ifeq ($(OS),Windows_NT)
	.\$(TARGET)
else
	./$(TARGET)
endif

clean:
	-$(RM_CMD)

.PHONY: all run clean
