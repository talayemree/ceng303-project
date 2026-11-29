# ---------- build stage ----------
FROM ubuntu:24.04 AS build

ARG DEBIAN_FRONTEND=noninteractive
RUN apt-get update \
    && apt-get install -y --no-install-recommends build-essential cmake \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /src
COPY CMakeLists.txt ./
COPY include/ include/
COPY src/ src/

RUN cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
    && cmake --build build -j"$(nproc)"

# ---------- runtime stage ----------
FROM ubuntu:24.04

RUN useradd --create-home --shell /usr/sbin/nologin sis
COPY --from=build /src/build/sis /usr/local/bin/sis

USER sis
WORKDIR /home/sis

ENTRYPOINT ["sis"]
CMD ["--help"]
