FROM ubuntu:24.04 AS build

ARG DEBIAN_FRONTEND=noninteractive
RUN apt-get update && apt-get install -y --no-install-recommends \
        build-essential cmake git ca-certificates \
        libpqxx-dev libasio-dev libssl-dev libcurl4-openssl-dev \
    && rm -rf /var/lib/apt/lists/*


RUN git clone --depth 1 --branch v1.2.0 https://github.com/CrowCpp/Crow.git /tmp/crow \
    && cmake -S /tmp/crow -B /tmp/crow/build -DCROW_BUILD_EXAMPLES=OFF -DCROW_BUILD_TESTS=OFF \
    && cmake --install /tmp/crow/build

    
RUN git clone --depth 1 --branch 1.11.2 https://github.com/libcpr/cpr.git /tmp/cpr \
    && cmake -S /tmp/cpr -B /tmp/cpr/build -DCMAKE_BUILD_TYPE=Release \
         -DCPR_USE_SYSTEM_CURL=ON -DBUILD_SHARED_LIBS=ON -DCPR_BUILD_TESTS=OFF \
    && cmake --build /tmp/cpr/build -j"$(nproc)" \
    && cmake --install /tmp/cpr/build

WORKDIR /src
COPY . .
RUN make clean && make -j"$(nproc)"

# Запуск
FROM ubuntu:24.04

ARG DEBIAN_FRONTEND=noninteractive
RUN apt-get update && apt-get install -y --no-install-recommends \
        libpqxx-7.8t64 libcurl4t64 libssl3t64 ca-certificates \
    && rm -rf /var/lib/apt/lists/*

COPY --from=build /usr/local/lib/libcpr.so* /usr/local/lib/
RUN ldconfig

RUN useradd --system --no-create-home app
WORKDIR /app
COPY --from=build /src/server ./server
COPY templates ./templates
COPY static ./static

USER app
EXPOSE 3000
CMD ["./server"]
