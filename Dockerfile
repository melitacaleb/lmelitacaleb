FROM debian:bookworm-slim

RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential cmake git pkg-config \
    libpq-dev libpqxx-dev libssl-dev ca-certificates \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app
COPY . .

RUN cmake -B build -DCMAKE_BUILD_TYPE=Release \
    && cmake --build build --target motorist_server -j"$(nproc)"

WORKDIR /app/build

EXPOSE 8080
ENV PORT=8080
CMD ["./motorist_server"]
