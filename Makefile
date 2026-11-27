CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -pedantic -Iinclude
TARGET = erl_hub
SOURCES = src/main.cpp src/relief_hub.cpp

all: $(TARGET)

$(TARGET): $(SOURCES) include/relief_hub.hpp
	$(CXX) $(CXXFLAGS) $(SOURCES) -o $(TARGET)

clean:
	rm -f $(TARGET) $(TARGET).exe incident_history.bin incident_history.bin.tmp manifest_audit.bin
