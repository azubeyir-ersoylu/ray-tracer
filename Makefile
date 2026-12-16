# Build with GNU make (on Windows/MinGW: mingw32-make).
#   make          build the ray tracer
#   make test     build and run the vec3 tests
#   make render   render both built-in scenes into images/
#   make clean    remove build outputs

CXX      ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -pthread
CPPFLAGS += -Isrc -Ithird_party
LDFLAGS  ?= -pthread

ifeq ($(OS),Windows_NT)
    EXE := .exe
    RM_FILES = del /Q /F
else
    EXE :=
    RM_FILES = rm -f
endif

TARGET  := raytracer$(EXE)
TESTBIN := test_vec3$(EXE)

SOURCES := src/main.cpp src/camera.cpp src/scenes.cpp src/stb_image_write_impl.cpp
OBJECTS := $(SOURCES:.cpp=.o)
HEADERS := $(wildcard src/*.h)

.PHONY: all test render clean

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CXX) $(CXXFLAGS) $(OBJECTS) -o $@ $(LDFLAGS)

src/%.o: src/%.cpp $(HEADERS)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

$(TESTBIN): tests/test_vec3.cpp $(HEADERS)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) tests/test_vec3.cpp -o $@ $(LDFLAGS)

test: $(TESTBIN)
	./$(TESTBIN)

render: $(TARGET)
	./$(TARGET) --scene materials --width 1200 --samples 500 --out images/materials.png
	./$(TARGET) --scene final --width 1200 --samples 500 --out images/final.png

clean:
ifeq ($(OS),Windows_NT)
	-$(RM_FILES) $(subst /,\,$(OBJECTS)) $(TARGET) $(TESTBIN) 2>nul
else
	$(RM_FILES) $(OBJECTS) $(TARGET) $(TESTBIN)
endif
