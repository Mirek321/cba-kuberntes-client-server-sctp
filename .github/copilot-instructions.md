# Copilot Instructions for cba-kuberntes-client-server-sctp

## Overview

This is a **C++20 SCTP (Stream Control Transmission Protocol) client-server application** with Protocol Buffers-based message serialization. The architecture uses async I/O (Boost ASIO), state machine management (SML), and multi-threaded session handling on the server side.

## Build System & Commands

### Prerequisites
```bash
sudo apt-get update
sudo apt-get install -y gcc g++ make libsctp-dev lksctp-tools cmake
```

### CMake Build (Recommended - Primary Build System)

**Using the management script (simplest):**
```bash
./manage.sh build         # Build project
./manage.sh run server    # Run server
./manage.sh run client 127.0.0.1 5000 "hello"
./manage.sh test          # Run tests
./manage.sh rebuild       # Clean and rebuild
./manage.sh help          # Show all commands
```

**Manual CMake:**
```bash
cmake -B build
cmake --build build

./build/bin/server
./build/bin/client <host> <port> <message>
```

**CMake Configuration:**
- C++20 standard required
- Uses Protobuf 3 for message serialization
- Links against: Boost (header-only ASIO), Protobuf, Threads, libsctp
- Compile commands exported: `build/compile_commands.json` (for LSP integration)

### Legacy Makefile Build (Simplified, for individual targets)
```bash
# Root Makefile - builds simple SCTP echo server/client
make                # builds both
make clean          # cleanup

# Directory-specific Makefiles (client/, server/)
cd client && make   # builds simplified client executable
cd server && make   # builds simplified server executable
```

**Note:** Root Makefile is a basic C SCTP implementation for reference. The primary codebase uses C++ with CMake.

### Testing

GoogleTest framework is configured but test directory is commented out in root `CMakeLists.txt`.

To enable tests:
1. Create test files in `test/` directory with names matching `*_test.cpp`
2. Uncomment `add_subdirectory(test)` in root `CMakeLists.txt`
3. Build and run: `ctest --output-on-failure`

## Architecture

### Directory Structure
- **`client/`** - C++20 client implementation
  - `main.cpp` - Entry point
  - `src/client.cpp` - Client library implementation
  - `include/client.hpp` - Client interface
  
- **`server/`** - C++20 server implementation with session/FSM management
  - `main.cpp` - Entry point (creates Server, calls run())
  - `src/server_router.cpp` - Message routing logic
  - `src/fsm_registry.cpp` - Finite State Machine registry
  - `src/session.cpp` - Per-client session handler
  - `include/server.hpp` - Server class definition
  - `include/session.hpp` - Session class definition

- **`proto/`** - Protocol Buffer definitions
  - `Message.proto` - Message schema with MessageType enum (REGISTER, REGISTERED, END, ENDED, TALKING)
  - `proto_helper.cpp` - Protobuf utility functions
  - Generates C++ code during CMake build into `build/proto/`

### Key Design Patterns

1. **Async I/O with Boost ASIO** (header-only mode)
   - Set `BOOST_ASIO_HEADER_ONLY` compile definition to include ASIO headers directly

2. **State Machine Library (SML)** for protocol state management
   - Located in `external/sml/include/`
   - Used by both server FSM registry and client

3. **Message Flow**: Protocol Buffer → SCTP → Session Handler → State Machine
   - Server accepts connections per thread via `std::thread().detach()`
   - Each client gets a dedicated `Session` object
   - Messages serialized/deserialized using Protobuf

4. **Library Separation**
   - `server_lib` (STATIC): Reusable server components (routing, FSM, sessions)
   - `client_lib` (STATIC): Reusable client components
   - `proto_lib` (STATIC): Protobuf generated code and helpers

## Key Conventions

1. **Naming**: PascalCase for classes (`Server`, `Session`), snake_case for variables/functions
2. **Header includes**: Use angle brackets for external libraries; quotes for local headers
3. **SCTP Socket Options**: Protocol uses `SOCK_STREAM` over IPPROTO_SCTP with INADDR_ANY binding
4. **Error Handling**: Check socket operations; use `perror()` for system-level errors
5. **Memory**: Use RAII; sockets closed in destructors via `close(socket_)` checks
6. **Thread Safety**: Sessions run in detached threads; no explicit synchronization at this stage
7. **Default Ports**: 5000 for both server and client

## Common Workflows

**Add a new message type:**
1. Update `proto/Message.proto` with new MessageType enum value or payload field
2. Run CMake build (re-generates `build/proto/Message.pb.{h,cc}`)
3. Update routing logic in `server/src/server_router.cpp`

**Add client/server logic:**
- Extend `client_lib` or `server_lib` targets in respective CMakeLists.txt
- Link new source files to the library target

**Debug networking:**
- Use `tcpdump -i lo -X "port 5000"` to inspect SCTP traffic
- Server logs "New client connected" and listens on configured port
