# WebSocket Metrics Monitor

## About

A simple WebSocket-based system metrics monitoring tool for macOS. The server collects CPU usage and memory statistics from the local machine and broadcasts them to connected clients via WebSocket.

### Features

- Real-time CPU usage monitoring (percentage across all cores)
- Memory usage monitoring (used/total in bytes and GB)
- JSON-formatted data transmission
- Multiple client support

### Components

- **server**: Collects system metrics using macOS APIs and sends them to clients every second
- **client**: Connects to the server and displays received metrics in the console

## Requirements

- macOS
- Homebrew
- Boost library (with Beast for WebSocket support)
- C++17 compatible compiler

### Install Dependencies

```bash
brew install boost
```

## Build

```bash
make clean
make server
make client
```

Binaries will be created in the `bin/` directory.

## Usage

### 1. Start the Server

Open a terminal and run:

```bash
./bin/server
```

By default, the server listens on `0.0.0.0:9002`.

To specify a custom address and port:

```bash
./bin/server 0.0.0.0 8080
```

### 2. Start the Client

Open another terminal and run:

```bash
./bin/client
```

By default, the client connects to `localhost:9002`.

To specify a custom host and port:

```bash
./bin/client localhost 8080
```

### 3. View Metrics

The client will display metrics in JSON format:

```
[Metrics] {"cpu_percent":15.2,"mem_used_bytes":12345678901,"mem_total_bytes":17179869184,"mem_used_gb":11.5,"mem_total_gb":16,"ts_ms":123456789}
```

Press `Ctrl+C` to stop the client.

## Output Format

The server sends JSON with the following fields:

| Field | Description |
|-------|-------------|
| cpu_percent | CPU usage percentage (0-100) |
| mem_used_bytes | Used memory in bytes |
| mem_total_bytes | Total memory in bytes |
| mem_used_gb | Used memory in gigabytes |
| mem_total_gb | Total memory in gigabytes |
| ts_ms | Timestamp in milliseconds |

## Reference

This project is based on the WebSocket examples from:

- https://github.com/ohwada/MAC_cpp_Samples/tree/master/websocketpp

## License

See the original repository for license information.
