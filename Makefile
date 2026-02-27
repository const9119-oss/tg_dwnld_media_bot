CXX = g++
CXXFLAGS = -Wall -g
LINKERFLAGS = -lcurl
BUILD_DIR = ./build
TARGET = $(BUILD_DIR)/app
SOURCE = main.cpp
OBJECT = $(BUILD_DIR)/$(SOURCE:.cpp=.o)

all: $(TARGET)

$(TARGET): $(OBJECT)
	$(CXX) $(OBJECT) -o $(TARGET)

$(OBJECT): $(SOURCE)
	mkdir $(BUILD_DIR)
	$(CXX) $(CXXFLAGS) $(LINKERFLAGS) -c $(SOURCE) -o $(OBJECT)

clean:
	rm -r $(BUILD_DIR)