# 1 – Build, deploy, read the code

**Goal:** get the server and client talking, and understand the ~300 lines
of code that make it happen.

> 📘 **Background: SCTP in one paragraph**
>
> SCTP is a transport protocol, like TCP and UDP. Like **TCP** it is
> connection-oriented and reliable: lost packets are retransmitted, data
> arrives in order. Like **UDP** it is message-oriented: one `send` is
> one message at the other end, never merged or split. On top of that it adds
> **multihoming** (one connection over several IP addresses, so it survives a
> network failure) and **streams** (several independent ordered channels
> inside one connection). Telecom signalling (S1AP, NGAP, Diameter, M3UA…)
> runs on SCTP for exactly these reasons. A connection is called an
> **association**.

## Steps

**1. Build locally (optional, to check the code compiles)**

```bash
./manage.sh build
./build/bin/server --help
```
```
Usage: server [--bind IP[,IP...]] [--port N] [--streams N] [--events]

  --bind     local addresses to listen on (default: all)   env SCTP_BIND
  --port     SCTP port (default: 9999)                      env SCTP_PORT
  --streams  max inbound/outbound streams (default: 16)     env SCTP_STREAMS
  --events   print SCTP notifications                       env SCTP_EVENTS=1
```

**2. Deploy.** If you did exercise 0, the pods are already running. Otherwise:

```bash
./manage.sh up
```

**3. Watch the server** in a second terminal and leave it open for the whole
playground:

```bash
kubectl logs -f sctp-server
```
```
SCTP server listening on port 9999
  local addresses: 192.168.100.101, 192.168.200.101
```

**4. Run the client in demo mode** (one message per second, `Ctrl+C` to stop):

```bash
kubectl exec -it sctp-client -- client --demo
```
```
Connected on port 9999
  local addresses: 192.168.100.102, 192.168.200.102
  peer addresses:  192.168.100.101, 192.168.200.101
17:25:20.929 Server (stream 0): Telemetry message #1
17:25:21.935 Server (stream 0): Telemetry message #2
17:25:22.936 Server (stream 0): Telemetry message #3
17:25:23.945 Server (stream 0): Telemetry message #4
```

The server terminal shows:

```
New association, peer addresses: 192.168.100.102, 192.168.200.102
Session [4] started
17:25:20.927 Session [4] [event] ASSOC_CHANGE COMM_UP out-streams=1 in-streams=1
17:25:20.929 Session [4] stream 0 received: Telemetry message #1
17:25:21.933 Session [4] stream 0 received: Telemetry message #2
17:25:22.935 Session [4] stream 0 received: Telemetry message #3
17:25:23.944 Session [4] stream 0 received: Telemetry message #4
17:25:24.088 Session [4] [event] PEER_ADDR_CHANGE 192.168.200.102 ADDR_CONFIRMED
17:25:24.417 Session [4] [event] SHUTDOWN_EVENT (peer started shutdown)
17:25:24.417 Session [4] [event] ASSOC_CHANGE SHUTDOWN_COMP out-streams=0 in-streams=0
Session [4] ended
```

The `[event]` lines are SCTP **notifications**: messages from the kernel
about the association itself (the server pod runs with `SCTP_EVENTS=1`).
Exercise 7 covers them.

**5. Run the client interactively.** Type a few lines, then `exit`:

```bash
kubectl exec -it sctp-client -- client
```
```
> hello
17:25:25.118 Server (stream 0): hello
> exit
```

## Read the code

Open these files in order. Each is short.

| File | What to look for |
|------|------------------|
| `client/main.cpp`, `server/main.cpp` | Options and environment variables. |
| `server/src/server.cpp` | `socket(AF_INET, SOCK_STREAM, IPPROTO_SCTP)`, then `sctp_bindx` (via `sctp_utils::bind_all`) with **two** addresses, then the usual `listen` / `accept`. |
| `server/src/session.cpp` | `sctp_recvmsg` returns one whole message plus `sctp_sndrcvinfo` (which stream it came on). Notifications arrive on the same socket, flagged `MSG_NOTIFICATION`. |
| `client/src/client.cpp` | `sctp_connectx` with **all** server addresses at once. |
| `common/src/sctp_utils.cpp` | The helpers: binding, notification subscription, stream count, printing events. |

## Questions

1. The server's socket is `SOCK_STREAM`. Does that make it a byte stream like TCP?
   <details><summary>Answer</summary>

   No. With SCTP, `SOCK_STREAM` only picks the **one-to-one style** API: one
   socket per association, with `listen` / `accept` / `connect` like TCP. The
   data is still messages. The other style, `SOCK_SEQPACKET`, is
   **one-to-many**: one socket handles many associations, like a UDP socket.
   </details>

2. What would change if the server called plain `bind()` with one address instead of `sctp_bindx` with two?
   <details><summary>Answer</summary>

   The server would offer only that one address to the client in INIT ACK,
   so the association would have a single path and no failover. Try it in
   exercise 4: `--bind 192.168.100.101`.
   </details>

3. The client pod's command is `sleep infinity`. Why not run the client directly?
   <details><summary>Answer</summary>

   So that you can start, stop and restart clients with different options
   using `kubectl exec`, without recreating the pod. The pod sets
   `SCTP_BIND` / `SCTP_CONNECT`, so `client` with no arguments already knows
   both paths.
   </details>

## Cleanup

Nothing: keep the pods running for the next exercise.
