CXX ?= g++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -Wpedantic -O2 -Isource -Isource/headers
JSON_DIR := build/_deps/nlohmann_json-src/include
JSON_HEADER := $(JSON_DIR)/nlohmann/json.hpp
JSON_INCLUDE ?= -I$(JSON_DIR)
TARGET := CCMS
CORE := source/models/Order.cpp source/services/MenuService.cpp source/services/OrderService.cpp source/storage/JsonStorage.cpp
UI := source/src/display.cpp

.PHONY: all clean rebuild run
all: $(TARGET)
$(TARGET): $(JSON_HEADER) main.cpp $(CORE) $(UI)
	$(CXX) $(CXXFLAGS) $(JSON_INCLUDE) -o $@ main.cpp $(CORE) $(UI)

$(JSON_HEADER):
	cmake -S . -B build -DCAFE_POS_BUILD_TESTS=OFF
run: $(TARGET)
	./$(TARGET)
clean:
	rm -f $(TARGET) CCMS.exe
rebuild: clean all
