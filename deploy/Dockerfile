FROM debian:bookworm-slim AS build
RUN apt-get update && apt-get install -y --no-install-recommends cmake g++ make qt6-base-dev
WORKDIR /src
COPY CMakeLists.txt .
COPY src src
RUN cmake -S . -B /build -DCMAKE_BUILD_TYPE=Release && cmake --build /build -j2

FROM debian:bookworm-slim
RUN apt-get update && apt-get install -y --no-install-recommends libqt6widgets6 libqt6network6 qt6-qpa-plugins xvfb x11vnc novnc websockify fonts-dejavu-core xauth && rm -rf /var/lib/apt/lists/*
COPY --from=build /build/iptables-ui /usr/local/bin/
COPY deploy/start-ui.sh /usr/local/bin/start-ui
CMD ["xvfb-run","-a","-s","-screen 0 1280x900x24","sh","/usr/local/bin/start-ui"]
