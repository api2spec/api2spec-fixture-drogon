FROM drogonframework/drogon AS build

WORKDIR /app
COPY CMakeLists.txt main.cpp ./
RUN cmake -B build && cmake --build build

FROM debian:bookworm-slim
RUN apt-get update && apt-get install -y libjsoncpp25 libuuid1 libssl3 && rm -rf /var/lib/apt/lists/*
WORKDIR /app
COPY --from=build /app/build/server .
EXPOSE 8080
CMD ["./server"]
