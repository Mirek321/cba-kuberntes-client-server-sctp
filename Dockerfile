# ---- build stage -----------------------------------------------------------
FROM ubuntu:24.04 AS build

RUN apt-get update && \
    apt-get install -y --no-install-recommends g++ cmake make libsctp-dev && \
    rm -rf /var/lib/apt/lists/*

WORKDIR /src
COPY CMakeLists.txt .
COPY common ./common
COPY client ./client
COPY server ./server

RUN cmake -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build --parallel

# ---- runtime stage: binaries + tools used in the playground ----------------
FROM ubuntu:24.04

RUN apt-get update && \
    apt-get install -y --no-install-recommends \
        libsctp1 lksctp-tools iproute2 tcpdump procps iputils-ping && \
    rm -rf /var/lib/apt/lists/*

COPY --from=build /src/build/bin/server /src/build/bin/client /usr/local/bin/

EXPOSE 9999/sctp
CMD ["server"]
