# ASP Chat Server and Client (C++)

An experimental chat application implemented in C++ that demonstrates how to build a simple TCP server and client using non-blocking sockets and Grand Central Dispatch (GCD) on macOS. The server accepts multiple local clients, forwards messages by inspecting a light-weight protocol header, and relays the payload to every other connected client.

## Features

- Non-blocking TCP sockets managed via `dispatch_source_t` events.
- Simple protocol header (`ProtocolID`, `DataSize`, `Data`) shared between server and client.
- Broadcast-style relay that forwards each received message to every other connected client.
- Minimal code footprint for experimenting with networking concepts on macOS.

## Project Layout

| Path | Description |
| ---- | ----------- |
| `Server/` | Core server sources (`Network`, `Protocol`, `struct` helpers, and entry point). |
| `Client/Client.cpp` | Standalone client that connects to the server and streams user input. |
| `Build/Server` | Prebuilt server binary (Mach-O) produced on macOS. |
| `Build/Client` | Prebuilt client binary (Mach-O) produced on macOS. |

## Prerequisites

- macOS with Xcode Command Line Tools (or Apple Clang) installed.
- C++17 compiler support.
- The binaries and source both depend on Grand Central Dispatch (`<dispatch/dispatch.h>`), which is only available on Apple platforms.

## Building from Source

The project does not use an external build system. You can compile directly with `clang++` (or `g++` that ships with the Xcode toolchain):

```bash
# From the repository root
clang++ -std=c++17 Server/*.cpp -framework Dispatch -o Build/Server
clang++ -std=c++17 Client/Client.cpp -framework Dispatch -o Build/Client
```

> The `-framework Dispatch` flag is required on macOS to link against Grand Central Dispatch. If you run the commands on a clean tree, create the `Build/` directory beforehand.

## Running the Demo

1. Launch the server in one terminal:
   ```bash
   ./Build/Server
   ```
   You should see `Server started and listening on port 8080...`.

2. In another terminal, start the client and pass the display name to tag outgoing messages:
   ```bash
   ./Build/Client Alice
   ```

3. Begin typing messages. Each line you enter is sent to the server, which relays it to every connected client (except the sender). You can open additional client instances (with different names) to observe the broadcast behaviour.

The server runs an internal dispatch queue and stays alive through `dispatch_main()`, so you can stop it with `Ctrl+C` when you are done testing.

## Protocol Overview

Messages travel over the wire in two parts:

1. A `Protocol` header describing the payload type and size.
2. A `Test` payload (used by `ProtocolID = 0`) that currently carries:
   - `Name`: sender label.
   - `Message`: text body.

When the server receives a packet, it looks up the handler mapped to the `ProtocolID` (see `Server/Protocol.cpp`) and forwards the payload to other clients via `NetworkServer::relayData`.

> The current implementation copies C++ `std::string` objects directly into the payload buffer. This works in the local experiment but is not portable or binary-safe. If you extend the project, consider serialising data (e.g., JSON, protobuf, or manual string encoding) before sending it across the network.

## Extending the Project

- Add authentication or user session management.
- Replace the ad-hoc payload with a serialised format that is cross-platform safe.
- Port the networking layer to a platform-agnostic event loop (e.g., `asio`) for Linux and Windows support.
- Wrap the server logic into a class and expose configuration options such as port or broadcast rules.

## Troubleshooting

- **`EADDRINUSE` on server startup**: Another process already listens on port `8080`. Stop the conflicting process or change `SERVER_PORT` in `Server/Network.h`.
- **Client never connects**: Ensure the server is running, and you start the client on the same machine (current code connects to `127.0.0.1`).
- **Build errors about `dispatch/dispatch.h`**: Install Xcode Command Line Tools (`xcode-select --install`) or compile on macOS, as GCD is not available on non-Apple platforms.

---

Feel free to adapt the README or the source code to fit your specific use case or platform requirements.
