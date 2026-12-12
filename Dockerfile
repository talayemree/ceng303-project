# ---------- build stage ----------
FROM ubuntu:24.04 AS build

ARG DEBIAN_FRONTEND=noninteractive
RUN apt-get update \
    && apt-get install -y --no-install-recommends \
        build-essential cmake pkg-config libpqxx-dev \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /src
COPY CMakeLists.txt ./
COPY include/ include/
COPY src/ src/

# tests/ is not copied into the image, so don't build the tests here
RUN cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DSIS_BUILD_TESTS=OFF \
    && cmake --build build -j"$(nproc)"

# ---------- runtime stage ----------
FROM ubuntu:24.04

ARG DEBIAN_FRONTEND=noninteractive
# only the shared library is needed to run, not the -dev package
RUN apt-get update \
    && apt-get install -y --no-install-recommends libpqxx-7.8t64 \
    && rm -rf /var/lib/apt/lists/*

RUN useradd --create-home --shell /usr/sbin/nologin sis \
    && mkdir -p /var/log/sis && chown sis:sis /var/log/sis
COPY --from=build /src/build/sis /usr/local/bin/sis

USER sis
WORKDIR /home/sis
# every command is logged here, see: docker exec sis-app tail /var/log/sis/sis.log
ENV SIS_LOG_FILE=/var/log/sis/sis.log

ENTRYPOINT ["sis"]
CMD ["--help"]
