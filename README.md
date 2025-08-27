# GStreamer Video Flip Application

A simple GStreamer application in C++ that captures video from your webcam, flips it vertically (upside down), displays it in a window, and saves it to an MP4 file when you press 'q'.

## Features

- **Live Video Capture**: Captures video from your default webcam (`/dev/video0`)
- **Video Processing**: Applies vertical flip transformation
- **Dual Output**: Simultaneously displays video in a window and records to file
- **User Control**: Press 'q' + Enter to stop recording and properly save the MP4 file
- **Proper File Finalization**: Uses EOS (End of Stream) signals to ensure MP4 files are correctly finalized

## Pipeline Architecture

```plaintext
v4l2src → videoflip → tee → queue1 → videoconvert → xvimagesink (display)
                       ↓
                    queue2 → videoconvert → x264enc → mp4mux → filesink (recording)
```

## Prerequisites

<!-- markdownlint-disable MD024 -->

### System Requirements

- Ubuntu 22.04 (or compatible Linux distribution)
- Webcam connected and accessible
- X11 display server for video output

### Dependencies

Install required GStreamer development libraries and plugins:

```bash
# Using Make
make install-deps

# Using CMake (from build directory)
cmake --build . --target install-deps

# Manual installation
sudo apt update
sudo apt install -y \
    build-essential \
    pkg-config \
    cmake \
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
```

## Building and Running

### Method 1: Using Makefile

#### Quick Start

```bash
# Install dependencies (one-time setup)
make install-deps

# Build and run
make run
```

#### Detailed Commands

```bash
# Clean any previous builds
make clean

# Build the application
make

# Run the application
./gstreamer_app
# or
make run

# Build with debug symbols
make debug

# View available make targets
make help
```

### Method 2: Using CMake

#### Quick Start

```bash
# Create build directory and configure
mkdir build && cd build
cmake ..

# Install dependencies (one-time setup)
cmake --build . --target install-deps

# Build and run
cmake --build . && ./gstreamer_app
```

#### Detailed Commands

```bash
# Create build directory
mkdir build
cd build

# Configure the project
cmake ..

# Install dependencies (one-time setup)
cmake --build . --target install-deps

# Build the application
cmake --build .
# or simply: make

# Run the application
./gstreamer_app
# or
cmake --build . --target run

# List available targets
cmake --build . --target help

# Clean build
rm -rf *
cmake ..
cmake --build .
```

## Usage

1. **Start the application**:

   ```bash
   ./gstreamer_app
   ```

2. **Video Display**: A window will open showing your vertically flipped webcam feed

3. **Recording**: The application automatically starts recording to `output.mp4`

4. **Stop Recording**: Press 'q' + Enter in the terminal to stop recording and properly save the video

5. **Output**: Check the `output.mp4` file in your current directory

## Testing the Output

Verify the recorded video using GStreamer:

```bash
gst-launch-1.0 filesrc location=output.mp4 ! decodebin ! videoconvert ! autovideosink
```

Or use standard video players:

```bash
vlc output.mp4
mpv output.mp4
```

## Troubleshooting

### Common Issues

**Camera Access Denied**:

```bash
sudo usermod -a -G video $USER
# Logout and login again
```

**Display Issues**:

- Ensure X11 is running and `DISPLAY` environment variable is set
- Try changing `xvimagesink` to `autovideosink` in the code

**Missing Plugins**:

```bash
gst-inspect-1.0 x264enc  # Check if encoder is available
gst-inspect-1.0 v4l2src  # Check if camera source is available
```

**Different Camera Device**:

```bash
ls -la /dev/video*  # List available video devices
# Modify the source element in code if needed
```

---

## GStreamer Functions Reference

### Core Functions

| Function                     | Purpose              | Usage Example                                             | Description                                                                                                                     |
| ---------------------------- | -------------------- | --------------------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------- |
| `gst_init()`                 | Initialize GStreamer | `gst_init(nullptr, nullptr);`                             | Must be called before using any other GStreamer functions. Initializes the GStreamer library and parses command line arguments. |
| `gst_pipeline_new()`         | Create pipeline      | `pipeline = gst_pipeline_new("my-pipeline");`             | Creates a new empty pipeline container that will hold all elements. The name parameter is optional.                             |
| `gst_element_factory_make()` | Create element       | `source = gst_element_factory_make("v4l2src", "source");` | Creates a new element from a factory. First parameter is factory name, second is element instance name (optional).              |

### Pipeline Management

| Function                  | Purpose                  | Usage Example                                                 | Description                                                                                    |
| ------------------------- | ------------------------ | ------------------------------------------------------------- | ---------------------------------------------------------------------------------------------- |
| `gst_bin_add_many()`      | Add elements to pipeline | `gst_bin_add_many(GST_BIN(pipeline), src, sink, nullptr);`    | Adds multiple elements to a bin (pipeline is a type of bin). Last parameter must be `nullptr`. |
| `gst_element_link_many()` | Link elements            | `gst_element_link_many(src, filter, sink, nullptr);`          | Links elements in sequence. Data flows from first to last. Returns `TRUE` on success.          |
| `gst_element_set_state()` | Change pipeline state    | `gst_element_set_state(pipeline, GST_STATE_PLAYING);`         | Sets pipeline state: `NULL`, `READY`, `PAUSED`, `PLAYING`. Returns state change result.        |
| `gst_element_get_state()` | Get current state        | `gst_element_get_state(pipeline, &state, &pending, timeout);` | Retrieves current and pending states. Use `GST_CLOCK_TIME_NONE` for infinite timeout.          |

### Element Configuration

| Function         | Purpose                | Usage Example                                         | Description                                                                       |
| ---------------- | ---------------------- | ----------------------------------------------------- | --------------------------------------------------------------------------------- |
| `g_object_set()` | Set element properties | `g_object_set(encoder, "bitrate", 2000, nullptr);`    | Sets properties on GStreamer elements. Use `nullptr` to terminate parameter list. |
| `g_object_get()` | Get element properties | `g_object_get(element, "property", &value, nullptr);` | Retrieves property values from elements.                                          |

### Bus and Message Handling

| Function                            | Purpose                | Usage Example                                                 | Description                                                                               |
| ----------------------------------- | ---------------------- | ------------------------------------------------------------- | ----------------------------------------------------------------------------------------- |
| `gst_element_get_bus()`             | Get pipeline bus       | `bus = gst_element_get_bus(pipeline);`                        | Retrieves the message bus from a pipeline for monitoring messages and events.             |
| `gst_bus_add_watch()`               | Add bus callback       | `gst_bus_add_watch(bus, bus_callback, userdata);`             | Sets up a callback function to handle bus messages asynchronously.                        |
| `gst_message_parse_error()`         | Parse error messages   | `gst_message_parse_error(msg, &error, &debug);`               | Extracts error information from error messages. Remember to free error and debug strings. |
| `gst_message_parse_warning()`       | Parse warning messages | `gst_message_parse_warning(msg, &error, &debug);`             | Extracts warning information from warning messages.                                       |
| `gst_message_parse_state_changed()` | Parse state change     | `gst_message_parse_state_changed(msg, &old, &new, &pending);` | Gets old, new, and pending states from state change messages.                             |

### Event Handling

| Function                   | Purpose               | Usage Example                              | Description                                                                   |
| -------------------------- | --------------------- | ------------------------------------------ | ----------------------------------------------------------------------------- |
| `gst_event_new_eos()`      | Create EOS event      | `event = gst_event_new_eos();`             | Creates an End-of-Stream event to signal the end of data flow.                |
| `gst_element_send_event()` | Send event to element | `gst_element_send_event(pipeline, event);` | Sends an event to an element or pipeline. Events travel through the pipeline. |

### Main Loop Functions

| Function             | Purpose          | Usage Example                             | Description                                                                            |
| -------------------- | ---------------- | ----------------------------------------- | -------------------------------------------------------------------------------------- |
| `g_main_loop_new()`  | Create main loop | `loop = g_main_loop_new(nullptr, FALSE);` | Creates a new GLib main loop. Second parameter indicates if loop should run initially. |
| `g_main_loop_run()`  | Start main loop  | `g_main_loop_run(loop);`                  | Runs the main loop, processing events until `g_main_loop_quit()` is called.            |
| `g_main_loop_quit()` | Stop main loop   | `g_main_loop_quit(loop);`                 | Stops a running main loop, causing `g_main_loop_run()` to return.                      |

### Memory Management

| Function              | Purpose                  | Usage Example                 | Description                                                                                |
| --------------------- | ------------------------ | ----------------------------- | ------------------------------------------------------------------------------------------ |
| `gst_object_unref()`  | Decrease reference count | `gst_object_unref(pipeline);` | Decreases reference count of GStreamer objects. Objects are freed when count reaches zero. |
| `g_main_loop_unref()` | Unreference main loop    | `g_main_loop_unref(loop);`    | Decreases reference count of main loop object.                                             |
| `g_free()`            | Free GLib memory         | `g_free(debug_string);`       | Frees memory allocated by GLib functions like message parsing.                             |
| `g_error_free()`      | Free error objects       | `g_error_free(error);`        | Frees GError objects returned by message parsing functions.                                |

### Utility Functions

| Function                       | Purpose            | Usage Example                               | Description                                                                   |
| ------------------------------ | ------------------ | ------------------------------------------- | ----------------------------------------------------------------------------- |
| `gst_element_state_get_name()` | Get state name     | `name = gst_element_state_get_name(state);` | Returns human-readable name for a pipeline state (e.g., "PLAYING", "PAUSED"). |
| `GST_MESSAGE_TYPE()`           | Get message type   | `type = GST_MESSAGE_TYPE(message);`         | Macro that returns the type of a bus message for switch statements.           |
| `GST_MESSAGE_SRC()`            | Get message source | `src = GST_MESSAGE_SRC(message);`           | Macro that returns the element that sent the message.                         |
| `GST_BIN()`                    | Cast to bin        | `gst_bin_add(GST_BIN(pipeline), element);`  | Macro for casting pipeline to bin type for bin-specific functions.            |
| `GST_OBJECT()`                 | Cast to object     | `GST_OBJECT(pipeline)`                      | Macro for casting to GstObject type for comparisons and operations.           |

### Element-Specific Properties

#### v4l2src (Video4Linux2 Source)

| Property | Description       | Example                                                |
| -------- | ----------------- | ------------------------------------------------------ |
| `device` | Video device path | `g_object_set(src, "device", "/dev/video1", nullptr);` |

#### videoflip

| Property | Description | Values                                                                                                                                                   |
| -------- | ----------- | -------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `method` | Flip method | `0`=none, `1`=clockwise, `2`=rotate-180, `3`=counterclockwise, `4`=horizontal-flip, `5`=vertical-flip, `6`=upper-left-diagonal, `7`=upper-right-diagonal |

#### x264enc (H.264 Encoder)

| Property       | Description            | Example                                                                      |
| -------------- | ---------------------- | ---------------------------------------------------------------------------- |
| `bitrate`      | Target bitrate in kbps | `g_object_set(enc, "bitrate", 2000, nullptr);`                               |
| `speed-preset` | Encoding speed         | `1`=ultrafast, `2`=superfast, `3`=veryfast, `4`=faster, `5`=fast, `6`=medium |
| `tune`         | Encoding optimization  | `0x00000004`=zerolatency                                                     |

#### queue

| Property           | Description          | Example                                                    |
| ------------------ | -------------------- | ---------------------------------------------------------- |
| `max-size-buffers` | Maximum buffer count | `g_object_set(queue, "max-size-buffers", 10, nullptr);`    |
| `max-size-bytes`   | Maximum bytes        | `g_object_set(queue, "max-size-bytes", 1048576, nullptr);` |

#### filesink

| Property   | Description      | Example                                                  |
| ---------- | ---------------- | -------------------------------------------------------- |
| `location` | Output file path | `g_object_set(sink, "location", "output.mp4", nullptr);` |

### Common Message Types

| Message Type                | When Occurs             | Typical Response                 |
| --------------------------- | ----------------------- | -------------------------------- |
| `GST_MESSAGE_EOS`           | End of stream reached   | Stop pipeline, clean up          |
| `GST_MESSAGE_ERROR`         | Critical error occurred | Parse error, log, stop pipeline  |
| `GST_MESSAGE_WARNING`       | Non-critical issue      | Parse warning, log, continue     |
| `GST_MESSAGE_STATE_CHANGED` | Pipeline state changed  | Update UI, log state             |
| `GST_MESSAGE_BUFFERING`     | Buffer level changed    | Pause/resume based on percentage |
| `GST_MESSAGE_NEW_CLOCK`     | New clock selected      | Usually no action needed         |

### Pipeline States

| State               | Description            | Usage                          |
| ------------------- | ---------------------- | ------------------------------ |
| `GST_STATE_NULL`    | No resources allocated | Default state, use for cleanup |
| `GST_STATE_READY`   | Resources allocated    | Prepared but not processing    |
| `GST_STATE_PAUSED`  | Processing paused      | Ready to process, single frame |
| `GST_STATE_PLAYING` | Processing data        | Active processing state        |

This reference covers the essential GStreamer functions used in the video flip application and provides a foundation for building more complex GStreamer applications.
