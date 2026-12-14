# 7 – Streams and notifications (stretch)

**Goal:** use several streams in one association, see them on the wire, and
read the notifications the kernel sends to the application.

> 📘 **Background**
>
> * The number of streams is agreed in the handshake: `OS` (outbound streams
>   I want) and `MIS` (max inbound streams I accept) in `INIT` / `INIT ACK`.
>   Each direction uses the smaller of the two numbers.
> * A message is sent on one stream, chosen per `sctp_sendmsg` call.
> * **Notifications** are messages from the kernel *about* the association,
>   delivered on the same socket as data with the `MSG_NOTIFICATION` flag.
>   You choose which types you want with the `SCTP_EVENTS` socket option.

## Steps

**1. Capture** (terminal A):

```bash
kubectl exec -it sctp-server -- tcpdump -i any -nn sctp
```

**2. Client with 4 streams and notifications** (terminal B, `Ctrl+C` after 5 messages):

```bash
kubectl exec -it sctp-client -- client --demo --streams 4 --events
```
```
Connected on port 9999
  local addresses: 192.168.100.102, 192.168.200.102
  peer addresses:  192.168.100.101, 192.168.200.101
17:31:28.508 [event] ASSOC_CHANGE COMM_UP out-streams=4 in-streams=4
17:31:28.512 Server (stream 1): Telemetry message #1
17:31:29.519 Server (stream 2): Telemetry message #2
17:31:30.520 Server (stream 3): Telemetry message #3
17:31:31.522 Server (stream 0): Telemetry message #4
17:31:32.524 Server (stream 1): Telemetry message #5
```

**3. In the capture**, find `OS`/`MIS` and the `SID`, `SSEQ` and `TSN` of the
DATA chunks:

```
[INIT] [init tag: 47764805] [rwnd: 106496] [OS: 4] [MIS: 4] [init TSN: 3175197096]
[INIT ACK] [init tag: 2443429263] [rwnd: 106496] [OS: 4] [MIS: 4] [init TSN: 1117556028]
[DATA] (B)(E) [TSN: 3175197096] [SID: 1] [SSEQ 0] [PPID 0x0]
[DATA] (B)(E) [TSN: 1117556028] [SID: 1] [SSEQ 0] [PPID 0x0]
[DATA] (B)(E) [TSN: 3175197097] [SID: 2] [SSEQ 0] [PPID 0x0]
[DATA] (B)(E) [TSN: 1117556029] [SID: 2] [SSEQ 0] [PPID 0x0]
[DATA] (B)(E) [TSN: 3175197098] [SID: 3] [SSEQ 0] [PPID 0x0]
```

## Read the code

* `sctp_utils::set_streams` sets `SCTP_INITMSG` before connecting. That is where
  `OS` / `MIS` come from.
* `Client::run` picks `counter % streams` as the stream. `sctp_sendmsg` takes
  the stream number as its 8th argument.
* `Session::run` reads the incoming stream from `sctp_sndrcvinfo.sinfo_stream`
  and echoes on the same one.
* `sctp_utils::subscribe_events` enables `sctp_data_io_event` (always, so we
  get `sinfo_stream`) and, with `--events`, the association, address,
  shutdown and send-failure events. `print_notification` decodes them.

## Questions

1. The server allows 16 streams (`--streams` default). Why did the association get 4?
   <details><summary>Answer</summary>

   The client asked for `OS: 4` and accepts `MIS: 4`. Each direction gets the
   minimum of what the sender wants and what the receiver accepts, so 4 both
   ways. You can see it in `ASSOC_CHANGE COMM_UP out-streams=4 in-streams=4`.
   </details>

2. TSN went up by 1 for every message, but SSEQ stayed 0 for the first message on each stream. Why?
   <details><summary>Answer</summary>

   TSN is per **direction of the association** (used for reliability).
   SSEQ is per **stream** (used for ordering). Message #5 goes on stream 1
   again and has `SSEQ 1`.
   </details>

3. Try `--streams 40`. What happens?
   <details><summary>Answer</summary>

   The association gets **16** streams, the server's maximum:
   `ASSOC_CHANGE COMM_UP out-streams=16 in-streams=16`. The client ignores
   that and keeps cycling through 0–39. Message #16 goes to stream 16,
   which does not exist, and fails:

   ```
   17:31:08.956 Server (stream 15): Telemetry message #15
   sctp_sendmsg: Invalid argument
   ```

   A real application must read the negotiated stream count (from the
   `COMM_UP` event, or the `SCTP_STATUS` socket option) and stay below it.
   Fixing the client this way is a good exercise.
   </details>

4. Which notification told you that a path failed in exercise 4, and which one tells you the whole association is gone?
   <details><summary>Answer</summary>

   `PEER_ADDR_CHANGE <addr> ADDR_UNREACHABLE` for one path. `ASSOC_CHANGE
   COMM_LOST` when the association dies (all paths failed, or `MAXRT`
   reached). A graceful close is `SHUTDOWN_EVENT`, then `ASSOC_CHANGE SHUTDOWN_COMP`.
   </details>

## Ideas to go further

* Make the server reply on a *different* stream than the request came in on.
* Send with `SCTP_UNORDERED` (flags argument of `sctp_sendmsg`) and add
  `netem reorder` to see out-of-order delivery.
* Put a PPID (payload protocol identifier, the 5th argument of `sctp_sendmsg`)
  on messages and spot it in the capture. Real protocols use registered
  PPIDs, for example 46 for Diameter.
* Rewrite the server with a one-to-many (`SOCK_SEQPACKET`) socket: one socket,
  no `accept`, no threads.
