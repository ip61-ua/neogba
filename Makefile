CXX = g++
CXXFLAGS = -g -std=c++26 -Iinclude -Isrc -Wno-unused-variable -Wall -Wextra -Wpedantic -Wshadow -Wold-style-cast -march=native -fsanitize=address -fsanitize=undefined -MMD -MP
TEST_LDFLAGS = -lgtest -lgtest_main -pthread -lgmock

BUILD = build
TARGET = $(BUILD)/neogba
TEST_TARGET = $(BUILD)/test_runner

SRCS = $(shell find src -name '*.cpp')
TEST_SRCS = $(shell find tests -name '*.cpp')

OBJS = $(patsubst %.cpp, $(BUILD)/obj/%.o, $(SRCS))
TEST_OBJS = $(patsubst %.cpp, $(BUILD)/obj/%.o, $(TEST_SRCS))
OBJS_NO_MAIN = $(filter-out $(BUILD)/obj/src/main.o, $(OBJS))

DEPS = $(OBJS:.o=.d) $(TEST_OBJS:.o=.d)

.PHONY: all build run test clean docs serve

all: run

build: $(TARGET)

$(TARGET): $(OBJS)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -o $@ $^

$(TEST_TARGET): $(TEST_OBJS) $(OBJS_NO_MAIN)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(TEST_LDFLAGS) 

build/obj/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

run: build
	./$(TARGET)

test: $(TEST_TARGET)
	./$(TEST_TARGET)

docs:
	doxygen Doxyfile

serve: docs
	python -m http.server 8000 -d doxygen/html

clean:
	rm -rf build

asm/main.s: src/asm/main.s
	mkdir -p $(BUILD)/asm/
	arm-none-eabi-as -mcpu=arm7tdmi src/asm/main.s -o $(BUILD)/asm/main.o
	arm-none-eabi-ld -Ttext 0x08000000 $(BUILD)/asm/main.o -o $(BUILD)/asm/main.elf
	arm-none-eabi-objcopy -O binary $(BUILD)/asm/main.elf $(BUILD)/asm/main.gba
	gbafix $(BUILD)/asm/main.gba

-include $(DEPS)
