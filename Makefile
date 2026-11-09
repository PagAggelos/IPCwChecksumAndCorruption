CXX := g++
CPPFLAGS := -Iheaders -MMD -MP
CXXFLAGS := -std=c++2a -Wall -Wextra -g -pthread
LDLIBS := -lrt -pthread

SRC_DIR := srcs
BUILD_DIR := build

SRCS := $(wildcard $(SRC_DIR)/*.cpp)
OBJS := $(patsubst $(SRC_DIR)/%.cpp,$(BUILD_DIR)/%.o,$(SRCS))
DEPS := $(OBJS:.o=.d)

TARGET := start
LINK := proc

.PHONY: all clean rebuild run run-p1 run-p2 ls rm

all: $(TARGET) $(LINK)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) $(OBJS) -o $@ $(LDLIBS)

$(LINK): $(TARGET)
	ln -sfn $(TARGET) $(LINK)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.cpp | $(BUILD_DIR)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -c $< -o $@

clean:
	rm -rf $(BUILD_DIR) $(TARGET) $(LINK)

rebuild: clean
	$(MAKE) all

run: all
	./start -p 0.5 -n 1000

run-p1: all
	./proc 1

run-p2: all
	./proc 2

ls:
	ls -l /dev/shm
rm:
	rm -f /dev/shm/os_project

-include $(DEPS)
