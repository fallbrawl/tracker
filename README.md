# SentryVision: Real-Time Target Tracking

A high-performance Computer Vision system built for embedded environments. This project utilizes a dual-pipeline GStreamer architecture to perform real-time "hot-spot" detection on video streams, bridging a camera into a Dockerized ROS 2 environment for analysis.

## Demo
![Target Tracking](demo.gif)

## 🚀 System Architecture

The project implements a "Producer-Consumer" model designed for low-latency apps.

- **Ingestion:** GStreamer captures host hardware video and streams it via UDP (H.264 encoded).
- **Processing Engine:** A C++ ROS 2 Node utilizes `appsink` to map GStreamer buffers into OpenCV `cv::Mat` objects for spatial analysis.
- **Analysis:** NumPy-style matrix operations in C++ identify the highest intensity pixels (simulating heat signatures).
- **Messaging:** Coordinates are published to a ROS 2 topic (`/target_coords`).
- **Visualization:** Processed frames with crosshair overlays are re-encoded and streamed back to a host-side display.

## 🛠 Tech Stack
- **Language:** C++ 17
- **Middleware:** ROS 2 Humble
- **Video Framework:** GStreamer 1.0 (with AppSink/AppSrc)
- **Vision:** OpenCV 4.x
- **Deployment:** Docker & Docker Compose
- **Hardware Platform:** Apple Silicon (ARM64)

## 📦 Installation & Setup

### Prerequisites
- Docker Desktop
- GStreamer installed on your Host OS (`brew install gstreamer`)

### 1. Build the Container
```bash
docker-compose build --no-cache
```

### 2. Start the Vision Engine
```Bash
docker-compose up
```

### 3. Launch the Feed (Host Terminal)
```Bash
gst-launch-1.0 avfvideosrc ! videoconvert ! x264enc tune=zerolatency bitrate=2000 ! rtph264pay ! queue ! udpsink host=127.0.0.1 port=5000 sync=false
```

### 4. View the Tracking (Host Terminal)
```Bash
gst-launch-1.0 -v udpsrc port=5001 ! "application/x-rtp, payload=96" ! rtph264depay ! h264parse ! vtdec ! videoconvert ! autovideosink sync=false
```