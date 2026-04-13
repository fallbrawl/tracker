FROM ros:humble-ros-base

RUN apt-get update && apt-get install -y \
    pkg-config \
    python3-pip \
    python3-opencv \
    ros-humble-geometry-msgs \
    libgstreamer1.0-dev \
    libgstreamer-plugins-base1.0-dev \
    gstreamer1.0-plugins-good \
    gstreamer1.0-plugins-bad \
    libopencv-dev \
    gstreamer1.0-plugins-ugly \
    gstreamer1.0-libav \
    && rm -rf /var/lib/apt/lists/*

RUN pip3 install numpy

WORKDIR /ros2_ws

RUN mkdir -p /ros2_ws/src/sentry_vision/src
COPY ./src/CMakeLists.txt /ros2_ws/src/sentry_vision/
COPY ./src/package.xml /ros2_ws/src/sentry_vision/
COPY ./src/vision-node.cpp /ros2_ws/src/sentry_vision/src/

RUN /bin/bash -c "source /opt/ros/humble/setup.bash && colcon build"

COPY ./entrypoint.sh /entrypoint.sh
RUN chmod +x /entrypoint.sh

ENTRYPOINT ["/entrypoint.sh"]

CMD ["ros2", "run", "sentry_vision", "vision_node"]