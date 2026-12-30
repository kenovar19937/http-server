CXX := c++
CXXFLAGS := -std=c++20 -Wall -Werror
SRCS := $(shell find src -type f -name '*.cpp')
OBJS := $(patsubst src/%.cpp,build/%.o,$(SRCS))
DEPS := $(OBJS:.o=.d)
TARGET := build/http_server

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $^ -o $@

build/%.o: src/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -MMD -MP -c $< -o $@

-include: $(DEPS)

.PHONY: all clean

clean:
	rm -rf build