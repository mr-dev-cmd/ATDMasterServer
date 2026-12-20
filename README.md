# ATD Master Server

An early RakNet master server prototype for Airline Tycoon Deluxe. It manages
game rooms and registrations, provides NAT punchthrough and UDP proxy services,
and exposes some status data through a small HTTP API. The game itself is not
run by the master server.

## Services and ports

| Service | Port | Purpose |
| --- | ---: | --- |
| RakNet server browser | UDP 61013 | Register players and manage rooms |
| NAT punchthrough/coordinator | UDP 61013 | RakNet NAT and UDP proxy coordination |
| UDP proxy control | UDP 61014 | Register the proxy service with the coordinator |
| UDP relay sockets | UDP 62000–62063 | Fixed port range for forwarded game packets |
| HTTP API | TCP 8000 | Retrieve status data for browsers or monitoring |

The HTTP server currently listens on `0.0.0.0:8000`.

## HTTP endpoints

| Path | Content |
| --- | --- |
| `/api/v1/nat/users` | Number of NAT punchthrough users |
| `/api/v1/browser/users` | Users who have joined a room |
| `/api/v1/browser/rooms` | Rooms and their members |
| `/api/v1/browser/history/rooms` | Successful room creations since startup |
| `/api/v1/browser/history/users` | Successful user registrations since startup |

Example: `http://localhost:8000/api/v1/browser/rooms`

There is currently no HTML page; the WebView component only provides HTTP
endpoints for status data.

For connections from the internet, forward UDP ports 61013, 61014, and
62000–62063 to the server and allow them through the firewall. TCP port 8000 is
only required for external access to the status API. The process must also set
the `ATD_UDP_PROXY_PUBLIC_IP` environment variable to an address reachable by
the clients (the public IP for internet clients, or the LAN IP for local
clients). Without this setting, the coordinator may report `127.0.0.1` as the
relay address when a client registers over loopback.

## Linux: build and run

You need CMake, GCC/G++, and GNU Make. On Debian or Ubuntu, install them with:

```sh
sudo apt update
sudo apt install build-essential cmake
```

Run the following commands from the project directory. CMake creates the build
files in `build/` and compiles the server:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=DebugLinux \
  -DCMAKE_C_COMPILER=gcc -DCMAKE_CXX_COMPILER=g++
cmake --build build --config DebugLinux --parallel
```

Before starting the server, set `ATD_UDP_PROXY_PUBLIC_IP` to an address that
clients can use to reach it. For a local test, `127.0.0.1` is sufficient:

```sh
ATD_UDP_PROXY_PUBLIC_IP=127.0.0.1 ./build/ATDMasterServer
```

For LAN or internet clients, use the appropriate LAN or public IP address
instead. The server runs in the foreground; press `Ctrl+C` to stop it. The
status API is then available at
`http://localhost:8000/api/v1/browser/rooms`.
