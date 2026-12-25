# ============================================================
#  Makefile  –  Build Instructions for Rush Hour
#
#  How to use:
#    make          ->  compile the game (creates ./game)
#    make clean    ->  delete compiled files and start fresh
# ============================================================

# Compiler flags:
#   -g3   -> include debug information (useful for finding bugs)
#   -Wall -> show all compiler warnings
ifeq ($(OS),Windows_NT)
	CXXFLAGS = -g3 -Wall -fmessage-length=0 -D_fseeki64=fseeko64 -D_ftelli64=ftello64
	LIBS = -LC:/MinGW/lib -lfreeglut -lglew32 -lglu32 -lopengl32 -lgdi32
	TARGET = game.exe
	RM = cmd /C del /Q
else
	CXXFLAGS = -g3 -Wall -fmessage-length=0
	LIBS = -L/usr/X11R6/lib -L/sw/lib -L/usr/sww/lib -L/usr/sww/bin \
	       -L/usr/sww/pkg/Mesa/lib \
	       -lglut -lGLU -lGL -lX11 -lfreeimage -pthread
	TARGET = game
	RM = rm -f
endif

# Object files produced by compiling each .cpp source file
OBJS = util.o game.o

# Default build target: compile object files, then link into executable
$(TARGET): $(OBJS)
	$(CXX) -o $(TARGET) $(OBJS) $(LIBS)

all: $(TARGET)

# Remove compiled files so you can do a clean rebuild
clean:
	$(RM) $(OBJS) $(TARGET)
