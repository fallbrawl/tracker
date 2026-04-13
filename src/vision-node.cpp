#include <rclcpp/rclcpp.hpp>
#include <geometry_msgs/msg/point.hpp>
#include <gst/gst.h>
#include <gst/app/gstappsink.h>
#include <opencv2/opencv.hpp>
#include <gst/app/gstappsrc.h>

class VisionNode : public rclcpp::Node {
public:
    VisionNode() : Node("vision_node") {
        gst_init(nullptr, nullptr);
        
        auto pipeline_str = "udpsrc port=5000 ! application/x-rtp,payload=96 ! "
                                   "rtph264depay ! avdec_h264 ! videoconvert ! "
                                   "video/x-raw,format=BGR ! appsink name=sink";

        pipeline_ = gst_parse_launch(pipeline_str.c_str(), nullptr);
        sink_ = gst_bin_get_by_name(GST_BIN(pipeline_), "sink");

        publisher_ = this->create_publisher<geometry_msgs::msg::Point>("target_coords", 10);

        gst_element_set_state(pipeline_, GST_STATE_PLAYING);
        
        timer_ = this->create_wall_timer(std::chrono::milliseconds(33), 
                 std::bind(&VisionNode::process_frame, this));
        
        RCLCPP_INFO(this->get_logger(), "Vision Node Started. Listening on UDP 5000...");
        
        
        auto out_str = "appsrc name=mysrc ! videoconvert ! x264enc tune=zerolatency ! rtph264pay ! udpsink host=host.docker.internal port=5001";
        out_pipeline_ = gst_parse_launch(out_str.c_str(), nullptr);
        appsrc_ = gst_bin_get_by_name(GST_BIN(out_pipeline_), "mysrc");

        auto *caps = gst_caps_new_simple("video/x-raw",
        "format", G_TYPE_STRING, "BGR",
        "width", G_TYPE_INT, 640,
        "height", G_TYPE_INT, 480,
        "framerate", GST_TYPE_FRACTION, 30, 1, NULL);
        g_object_set(appsrc_, "caps", caps, NULL);
        gst_caps_unref(caps);

        gst_element_set_state(out_pipeline_, GST_STATE_PLAYING);
        
    }

private:
    void process_frame() {
        auto *sample = gst_app_sink_pull_sample(GST_APP_SINK(sink_));
        if (!sample) return;

        auto *buffer = gst_sample_get_buffer(sample);
        GstMapInfo map;
        gst_buffer_map(buffer, &map, GST_MAP_READ);

        cv::Mat frame(cv::Size(640, 480), CV_8UC3, (char *)map.data);

        if (!frame.empty()) {
            cv::Mat gray;
            cv::cvtColor(frame, gray, cv::COLOR_BGR2GRAY);
            double minVal, maxVal;
            cv::Point maxLoc;
            cv::minMaxLoc(gray, &minVal, &maxVal, nullptr, &maxLoc);

            auto msg = geometry_msgs::msg::Point();
            msg.x = maxLoc.x;
            msg.y = maxLoc.y;
            publisher_->publish(msg);

            cv::circle(frame, maxLoc, 10, cv::Scalar(0, 0, 255), 2);
            cv::line(frame, cv::Point(maxLoc.x-15, maxLoc.y), cv::Point(maxLoc.x+15, maxLoc.y), cv::Scalar(0, 255, 0), 2); // Green Cross

            auto *out_buf = gst_buffer_new_allocate(nullptr, frame.total() * frame.elemSize(), nullptr);
            gst_buffer_fill(out_buf, 0, frame.data, frame.total() * frame.elemSize());
    
            GST_BUFFER_PTS(out_buf) = GST_CLOCK_TIME_NONE; 
            gst_app_src_push_buffer(GST_APP_SRC(appsrc_), out_buf);
        }

        gst_buffer_unmap(buffer, &map);
        gst_sample_unref(sample);
    }

    GstElement *pipeline_;
    GstElement *sink_;
    GstElement *out_pipeline_;
    GstElement *appsrc_;

    rclcpp::Publisher<geometry_msgs::msg::Point>::SharedPtr publisher_;
    rclcpp::TimerBase::SharedPtr timer_;
};

int main(int argc, char **argv) {
    rclcpp::init(argc, argv);
    rclcpp::spin(std::make_shared<VisionNode>());
    rclcpp::shutdown();
    
    return 0;
}