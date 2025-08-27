#include <gst/gst.h>
#include <glib.h>
#include <iostream>
#include <thread>
#include <atomic>
#include <chrono>

// Forward declaration
class VideoFlipApp;

// Bus callback function declaration
static gboolean bus_call(GstBus *bus, GstMessage *msg, gpointer data);

class VideoFlipApp
{
private:
    GstElement *pipeline;
    GstElement *source, *videoflip, *tee, *queue1, *queue2;
    GstElement *videosink, *videoconvert1, *videoconvert2;
    GstElement *encoder, *mux, *filesink;
    GMainLoop *loop;
    GstBus *bus;
    std::atomic<bool> recording;
    std::atomic<bool> should_quit;
    std::thread input_thread;

public:
    VideoFlipApp() : pipeline(nullptr), loop(nullptr), bus(nullptr), recording(false), should_quit(false) {}

    ~VideoFlipApp()
    {
        cleanup();
    }

    bool initialize()
    {
        // Initialize GStreamer
        gst_init(nullptr, nullptr);

        // Create the main loop
        loop = g_main_loop_new(nullptr, FALSE);

        // Create pipeline and elements
        pipeline = gst_pipeline_new("video-flip-pipeline");

        // Source: webcam
        source = gst_element_factory_make("v4l2src", "source");

        // Video flip: vertical flip (upside down)
        videoflip = gst_element_factory_make("videoflip", "flip");

        // Tee to split the stream
        tee = gst_element_factory_make("tee", "tee");

        // Queue elements
        queue1 = gst_element_factory_make("queue", "queue1");
        queue2 = gst_element_factory_make("queue", "queue2");

        // Video converters
        videoconvert1 = gst_element_factory_make("videoconvert", "convert1");
        videoconvert2 = gst_element_factory_make("videoconvert", "convert2");

        // Display sink
        videosink = gst_element_factory_make("xvimagesink", "videosink");

        // File recording elements
        encoder = gst_element_factory_make("x264enc", "encoder");
        mux = gst_element_factory_make("mp4mux", "mux");
        filesink = gst_element_factory_make("filesink", "filesink");

        // Check if all elements were created successfully
        if (!pipeline || !source || !videoflip || !tee || !queue1 || !queue2 ||
            !videoconvert1 || !videoconvert2 || !videosink || !encoder || !mux || !filesink)
        {
            std::cerr << "Failed to create GStreamer elements!" << std::endl;
            return false;
        }

        // Set properties
        g_object_set(videoflip, "method", 2, nullptr); // 2 = vertical flip
        g_object_set(filesink, "location", "output.mp4", nullptr);

        // Set encoder properties for better performance and file compatibility
        g_object_set(encoder, "speed-preset", 2, nullptr);  // superfast (was ultrafast)
        g_object_set(encoder, "tune", 0x00000004, nullptr); // zerolatency
        g_object_set(encoder, "key-int-max", 30, nullptr);  // keyframe every 30 frames
        g_object_set(encoder, "bitrate", 2000, nullptr);    // 2 Mbps bitrate

        // Set queue properties for better buffering
        g_object_set(queue1, "max-size-buffers", 10, nullptr);
        g_object_set(queue2, "max-size-buffers", 10, nullptr);

        // Add all elements to pipeline
        gst_bin_add_many(GST_BIN(pipeline), source, videoflip, tee, queue1, queue2,
                         videoconvert1, videoconvert2, videosink, encoder, mux, filesink, nullptr);

        // Link elements: source -> videoflip -> tee
        if (!gst_element_link_many(source, videoflip, tee, nullptr))
        {
            std::cerr << "Failed to link source elements!" << std::endl;
            return false;
        }

        // Link display branch: tee -> queue1 -> videoconvert1 -> videosink
        if (!gst_element_link_many(tee, queue1, videoconvert1, videosink, nullptr))
        {
            std::cerr << "Failed to link display elements!" << std::endl;
            return false;
        }

        // Link recording branch: tee -> queue2 -> videoconvert2 -> encoder -> mux -> filesink
        if (!gst_element_link_many(tee, queue2, videoconvert2, encoder, mux, filesink, nullptr))
        {
            std::cerr << "Failed to link recording elements!" << std::endl;
            return false;
        }

        // Set up bus for message handling
        bus = gst_element_get_bus(pipeline);
        gst_bus_add_watch(bus, bus_call, this);
        gst_object_unref(bus);

        return true;
    }

    void start()
    {
        // Set pipeline to playing state
        GstStateChangeReturn ret = gst_element_set_state(pipeline, GST_STATE_PLAYING);

        if (ret == GST_STATE_CHANGE_FAILURE)
        {
            std::cerr << "Failed to start pipeline!" << std::endl;
            return;
        }

        std::cout << "Pipeline started. Video will be displayed and recorded to output.mp4" << std::endl;
        std::cout << "Press 'q' to quit and save the video." << std::endl;

        // Start input monitoring thread
        input_thread = std::thread(&VideoFlipApp::monitorInput, this);

        // Run the main loop
        g_main_loop_run(loop);

        // Wait for input thread to finish
        if (input_thread.joinable())
        {
            input_thread.join();
        }
    }

    void quitMainLoop()
    {
        if (loop)
        {
            g_main_loop_quit(loop);
        }
    }

    GstElement *getPipeline() const
    {
        return pipeline;
    }

private:
    void monitorInput()
    {
        char input;
        while (!should_quit)
        {
            std::cin >> input;
            if (input == 'q' || input == 'Q')
            {
                std::cout << "Stopping recording and finalizing video..." << std::endl;
                should_quit = true;
                sendEOS();
                break;
            }
        }
    }

    void sendEOS()
    {
        if (pipeline)
        {
            std::cout << "Sending EOS signal to pipeline..." << std::endl;
            gst_element_send_event(pipeline, gst_event_new_eos());

            // Give the pipeline a moment to process the EOS
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
    }

    void cleanup()
    {
        if (pipeline)
        {
            // Set pipeline to NULL state and wait for state change
            std::cout << "Setting pipeline to NULL state..." << std::endl;
            GstStateChangeReturn ret = gst_element_set_state(pipeline, GST_STATE_NULL);

            if (ret == GST_STATE_CHANGE_ASYNC)
            {
                // Wait for the state change to complete
                GstState state, pending;
                ret = gst_element_get_state(pipeline, &state, &pending, GST_CLOCK_TIME_NONE);
                if (ret == GST_STATE_CHANGE_SUCCESS)
                {
                    std::cout << "Pipeline stopped successfully." << std::endl;
                }
            }

            gst_object_unref(pipeline);
            pipeline = nullptr;
        }

        if (loop)
        {
            g_main_loop_unref(loop);
            loop = nullptr;
        }
    }
};

// Bus callback for handling messages
static gboolean bus_call(GstBus * /*bus*/, GstMessage *msg, gpointer data)
{
    VideoFlipApp *app = (VideoFlipApp *)data;

    switch (GST_MESSAGE_TYPE(msg))
    {
    case GST_MESSAGE_EOS:
        std::cout << "End of stream received. Video file has been properly saved." << std::endl;
        app->quitMainLoop();
        break;

    case GST_MESSAGE_ERROR:
    {
        gchar *debug;
        GError *error;

        gst_message_parse_error(msg, &error, &debug);
        std::cerr << "Error: " << error->message << std::endl;
        if (debug)
        {
            std::cerr << "Debug info: " << debug << std::endl;
            g_free(debug);
        }
        g_error_free(error);

        app->quitMainLoop();
        break;
    }
    case GST_MESSAGE_WARNING:
    {
        gchar *debug;
        GError *error;

        gst_message_parse_warning(msg, &error, &debug);
        std::cout << "Warning: " << error->message << std::endl;
        if (debug)
        {
            std::cout << "Debug info: " << debug << std::endl;
            g_free(debug);
        }
        g_error_free(error);
        break;
    }
    case GST_MESSAGE_STATE_CHANGED:
    {
        // Only print state changes for the pipeline itself, not individual elements
        if (GST_MESSAGE_SRC(msg) == GST_OBJECT(app->getPipeline()))
        {
            GstState old_state, new_state, pending_state;
            gst_message_parse_state_changed(msg, &old_state, &new_state, &pending_state);

            std::cout << "Pipeline state changed from "
                      << gst_element_state_get_name(old_state) << " to "
                      << gst_element_state_get_name(new_state) << std::endl;
        }
        break;
    }
    default:
        break;
    }

    return TRUE;
}

int main(int /*argc*/, char * /*argv*/[])
{
    VideoFlipApp app;

    std::cout << "Initializing GStreamer Video Flip Application..." << std::endl;

    if (!app.initialize())
    {
        std::cerr << "Failed to initialize application!" << std::endl;
        std::cerr << "Make sure your webcam is connected and GStreamer plugins are installed." << std::endl;
        return -1;
    }

    app.start();

    std::cout << "Application finished successfully." << std::endl;
    std::cout << "Check output.mp4 file for the recorded video." << std::endl;
    return 0;
}