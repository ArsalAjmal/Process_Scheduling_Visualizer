CXX = g++
CXXFLAGS = -std=c++17 -Wall -I/opt/homebrew/opt/qt@6/include
LDFLAGS = -L/opt/homebrew/opt/qt@6/lib -pthread
QT_LIBS = -lQt6Core -lQt6Gui -lQt6Widgets

TARGET = os_scheduler
SRC_DIR = src
BUILD_DIR = build

SOURCES = $(SRC_DIR)/main.cpp $(SRC_DIR)/mainwindow.cpp $(SRC_DIR)/scheduler.cpp $(SRC_DIR)/logger.cpp
OBJECTS = $(patsubst $(SRC_DIR)/%.cpp,$(BUILD_DIR)/%.o,$(SOURCES))

all: $(BUILD_DIR) $(TARGET)

$(BUILD_DIR):
    mkdir -p $(BUILD_DIR)

$(TARGET): $(OBJECTS)
    $(CXX) $(OBJECTS) -o $(TARGET) $(LDFLAGS) $(QT_LIBS)

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.cpp
    $(CXX) $(CXXFLAGS) -c $< -o $@

clean:
    rm -rf $(BUILD_DIR) $(TARGET)

run: $(TARGET)
    ./$(TARGET)

.PHONY: all clean run