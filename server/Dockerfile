FROM ubuntu:24.04

RUN apt-get update && \
    apt-get install -y \
        g++ \
        cmake \
        make \
        git \
        libsctp-dev \
        lksctp-tools \
	iproute2 \
        bash && \
    rm -rf /var/lib/apt/lists/*

WORKDIR /server

COPY client ./client
COPY server ./server
COPY CMakeLists.txt .
COPY manage.sh .

RUN chmod +x ./manage.sh && \
    ./manage.sh build

EXPOSE 9999/sctp

CMD ["./manage.sh", "run", "server"]
