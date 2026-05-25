CXX = g++
CXXFLAGS = -std=c++17 `wx-config --cxxflags`
LIBS = `wx-config --libs`
TARGET = file_manager
SRCS = FileManager.cpp
HEADERS = FileManager.hpp
$(TARGET): $(SRCS) $(HEADERS)
	$(CXX) $(CXXFLAGS) $(SRCS) -o $(TARGET) $(LIBS)
clean:
	rm -f $(TARGET)