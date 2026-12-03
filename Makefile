CXX = g++
CXXFLAGS = -std=c++17 -Wall -Iinclude

# Source files used to build the main application
SRC = src/FileInfo.cpp \
      src/FileOrganizer.cpp \
      src/DuplicateFinder.cpp \
      src/OperationLogger.cpp \
      src/main.cpp

# Name of the generated executable
TARGET = organizer

all: $(TARGET)

$(TARGET): $(SRC)
	$(CXX) $(CXXFLAGS) $(SRC) -o $(TARGET)

# Remove generated build artifacts
clean:
	rm -f $(TARGET)