CXX := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -pedantic -O2 -Ibackend/include

SRC := backend/src/json.cpp \
	backend/src/conflict_detector.cpp \
	backend/src/resolver.cpp \
	backend/src/scheduler.cpp \
	backend/src/rescheduler.cpp \
	backend/src/main.cpp

TARGET := backend/bin/timetable_backend

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(SRC)
	mkdir -p backend/bin
	$(CXX) $(CXXFLAGS) $(SRC) -o $(TARGET)

clean:
	rm -rf backend/bin
