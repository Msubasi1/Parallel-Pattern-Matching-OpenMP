# Makefile for Parallel Image Processing Project

# Compiler settings
CC = gcc-15
CFLAGS = -Wall -O3
OMPFLAGS = -fopenmp

# Directories
SRC_DIR = src
BIN_DIR = bin
IMG_DIR = images

# Targets
all: setup generate_image sequential_matcher parallel_static parallel_dynamic

# Create necessary directories
setup:
	@mkdir -p $(BIN_DIR)
	@mkdir -p $(IMG_DIR)
	@mkdir -p results

# Generate test image
generate_image: $(SRC_DIR)/generate_image.c
	$(CC) $(CFLAGS) -o $(BIN_DIR)/generate_image $(SRC_DIR)/generate_image.c
	@echo "✓ Image generator compiled"

# Sequential pattern matcher
sequential_matcher: $(SRC_DIR)/sequential_matcher.c
	$(CC) $(CFLAGS) -o $(BIN_DIR)/sequential_matcher $(SRC_DIR)/sequential_matcher.c
	@echo "✓ Sequential matcher compiled"

# Parallel pattern matcher - Static scheduling
parallel_static: $(SRC_DIR)/parallel_static.c
	$(CC) $(CFLAGS) $(OMPFLAGS) -o $(BIN_DIR)/parallel_static $(SRC_DIR)/parallel_static.c
	@echo "✓ Parallel matcher (static) compiled"

# Parallel pattern matcher - Dynamic scheduling
parallel_dynamic: $(SRC_DIR)/parallel_dynamic.c
	$(CC) $(CFLAGS) $(OMPFLAGS) -o $(BIN_DIR)/parallel_dynamic $(SRC_DIR)/parallel_dynamic.c
	@echo "✓ Parallel matcher (dynamic) compiled"

# Run test (generate image and run sequential)
test: all
	@echo "\n=== Generating Test Image ==="
	cd $(BIN_DIR) && ./generate_image
	@echo "\n=== Running Sequential Pattern Matching ==="
	cd $(BIN_DIR) && ./sequential_matcher

# Run all versions and compare performance
compare: all
	@echo "\n=== Generating Test Image ==="
	cd $(BIN_DIR) && ./generate_image
	@echo "\n=== Running Sequential Version ==="
	cd $(BIN_DIR) && ./sequential_matcher
	@echo "\n=== Running Parallel Version (Static Scheduling) ==="
	cd $(BIN_DIR) && ./parallel_static
	@echo "\n=== Running Parallel Version (Dynamic Scheduling) ==="
	cd $(BIN_DIR) && ./parallel_dynamic

# Test only parallel versions
test_parallel: parallel_static parallel_dynamic
	@echo "\n=== Running Parallel Version (Static Scheduling) ==="
	cd $(BIN_DIR) && ./parallel_static
	@echo "\n=== Running Parallel Version (Dynamic Scheduling) ==="
	cd $(BIN_DIR) && ./parallel_dynamic

# Clean build artifacts
clean:
	rm -rf $(BIN_DIR)
	rm -rf $(IMG_DIR)/*.bin
	@echo "✓ Cleaned build artifacts"

# Help
help:
	@echo "Available targets:"
	@echo "  make all              - Build all programs"
	@echo "  make test             - Generate image and run sequential test"
	@echo "  make compare          - Run all versions and compare performance"
	@echo "  make test_parallel    - Run only parallel versions"
	@echo "  make clean            - Remove build artifacts"
	@echo "  make generate_image   - Build image generator only"
	@echo "  make sequential_matcher - Build sequential matcher only"
	@echo "  make parallel_static  - Build parallel static matcher only"
	@echo "  make parallel_dynamic - Build parallel dynamic matcher only"

.PHONY: all setup test compare test_parallel clean help
