# Makefile for GStreamer Video Flip Application

# Compiler
CXX = g++

# Executable name
TARGET = gstreamer_app

# Source files
SOURCES = main.cpp

# GStreamer packages
GST_PACKAGES = gstreamer-1.0 gstreamer-video-1.0

# Get compile and link flags from pkg-config
CXXFLAGS = $(shell pkg-config --cflags $(GST_PACKAGES)) -std=c++11 -Wall -Wextra
LDFLAGS = $(shell pkg-config --libs $(GST_PACKAGES)) -lpthread

# Object files
OBJECTS = $(SOURCES:.cpp=.o)

# Default target
all: $(TARGET)

# Link the executable
$(TARGET): $(OBJECTS)
	$(CXX) $(OBJECTS) -o $(TARGET) $(LDFLAGS)

# Compile source files
%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Clean build files
clean:
	rm -f $(OBJECTS) $(TARGET) output.mp4

# Install dependencies (Ubuntu/Debian)
# 		libgstreamer-plugins-ugly1.0-dev \

install-deps:
	sudo apt update
	sudo apt install -y \
		build-essential \
		pkg-config \
		libglib2.0-dev \
		libgstreamer1.0-dev \
		libgstreamer-plugins-base1.0-dev \
		libgstreamer-plugins-bad1.0-dev \
		libgstreamer-plugins-good1.0-dev \
		gstreamer1.0-plugins-base \
		gstreamer1.0-plugins-good \
		gstreamer1.0-plugins-bad \
		gstreamer1.0-plugins-ugly \
		gstreamer1.0-libav \
		gstreamer1.0-tools \
		gstreamer1.0-x \
		gstreamer1.0-alsa \
		gstreamer1.0-gl \
		gstreamer1.0-gtk3 \
		gstreamer1.0-qt5 \
		gstreamer1.0-pulseaudio

# Run the application
run: $(TARGET)
	./$(TARGET)

# Debug build
debug: CXXFLAGS += -g -DDEBUG
debug: $(TARGET)

# Help
help:
	@echo "Available targets:"
	@echo "  all          - Build the application (default)"
	@echo "  clean        - Remove build files and output"
	@echo "  install-deps - Install required dependencies on Ubuntu/Debian"
	@echo "  run          - Build and run the application"
	@echo "  debug        - Build with debug symbols"
	@echo "  help         - Show this help message"

.PHONY: all clean install-deps run debug help