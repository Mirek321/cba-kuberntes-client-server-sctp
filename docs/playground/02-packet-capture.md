# 2 – Capture the packets

**Goal:** see the life of one association on the wire: the 4-way handshake,
data and acknowledgements, heartbeats on the standby path, and the shutdown.

> 📘 **Background: packets and chunks**
>
> An SCTP **packet** is a common header (ports, verification tag, checksum)
> followed by one or more **chunks**. Each chunk has a type: `INIT`, `DATA`,
> `SACK`, `HEARTBEAT`... Several chunks can share one packet (you will see a
> `SACK` and a `DATA` bundled together).
>
> | Chunk | Purpose |
> |-------|---------|
> | `INIT` / `INIT ACK` | Open an association; exchange IP address lists, stream counts, initial TSN |
> | `COOKIE ECHO` / `COOKIE ACK` | Finish the 4-way handshake (protects against SYN-flood style attacks) |
> | `DATA` | One message (or a fragment of one). Carries **TSN**, **stream id**, **stream sequence number** |
> | `SACK` | Selective acknowledgement of received TSNs |
> | `HEARTBEAT` / `HEARTBEAT ACK` | Check that an idle path still works |
> | `SHUTDOWN` / `SHUTDOWN ACK` / `SHUTDOWN COMPLETE` | Graceful close |
> | `ABORT` | Immediate close (exercise 5) |

## Steps

**1. Start a capture on the server**, on all interfaces at once (terminal A):

```bash
kubectl exec -it sctp-server -- tcpdump -i any -nn sctp
```

`-i any` shows which interface each packet used (`net1` = path A,
`net2` = path B).

**2. Run the client for about 40 seconds** (terminal B), then `Ctrl+C`:

```bash
kubectl exec -it sctp-client -- client --demo
```

40 seconds matters: heartbeats are sent every **30 s** per path.

**3. Stop the capture** with `Ctrl+C` in terminal A and read it from the top.

## What you should see

Handshake, all on `net1`:

```
17:07:39.412333 net1  In  IP 192.168.100.102.38578 > 192.168.100.101.9999: sctp (1) [INIT] [init tag: 2663215370] [rwnd: 106496] [OS: 1] [MIS: 1] [init TSN: 111216456]
17:07:39.412461 net1  Out IP 192.168.100.101.9999 > 192.168.100.102.38578: sctp (1) [INIT ACK] [init tag: 3436110062] [rwnd: 106496] [OS: 1] [MIS: 1] [init TSN: 996979766]
17:07:39.412488 net1  In  IP 192.168.100.102.38578 > 192.168.100.101.9999: sctp (1) [COOKIE ECHO]
17:07:39.412533 net1  Out IP 192.168.100.101.9999 > 192.168.100.102.38578: sctp (1) [COOKIE ACK]
```

Data and acknowledgements, still `net1`:

```
17:07:39.413479 net1  In  IP 192.168.100.102.38578 > 192.168.100.101.9999: sctp (1) [DATA] (B)(E) [TSN: 111216456] [SID: 0] [SSEQ 0] [PPID 0x0]
17:07:39.413497 net1  Out IP 192.168.100.101.9999 > 192.168.100.102.38578: sctp (1) [SACK] [cum ack 111216456] [a_rwnd 106476] [#gap acks 0] [#dup tsns 0]
17:07:39.414227 net1  Out IP 192.168.100.101.9999 > 192.168.100.102.38578: sctp (1) [DATA] (B)(E) [TSN: 996979766] [SID: 0] [SSEQ 0] [PPID 0x0]
17:07:39.414316 net1  In  IP 192.168.100.102.38578 > 192.168.100.101.9999: sctp (1) [SACK] [cum ack 996979766] [a_rwnd 106476] [#gap acks 0] [#dup tsns 0]
17:07:40.415401 net1  In  IP 192.168.100.102.38578 > 192.168.100.101.9999: sctp (1) [DATA] (B)(E) [TSN: 111216457] [SID: 0] [SSEQ 1] [PPID 0x0]
17:07:40.416025 net1  Out IP 192.168.100.101.9999 > 192.168.100.102.38578: sctp (1) [SACK] [cum ack 111216457] ... , (2) [DATA] (B)(E) [TSN: 996979767] [SID: 0] [SSEQ 1] [PPID 0x0]
```

Heartbeats, **only on `net2`**:

```
17:07:41.108083 net2  Out IP 192.168.200.101.9999 > 192.168.200.102.38578: sctp (1) [HB REQ]
17:07:41.108118 net2  In  IP 192.168.200.102.38578 > 192.168.200.101.9999: sctp (1) [HB ACK]
17:08:10.995735 net2  In  IP 192.168.200.102.38578 > 192.168.200.101.9999: sctp (1) [HB REQ]
17:08:10.995774 net2  Out IP 192.168.200.101.9999 > 192.168.200.102.38578: sctp (1) [HB ACK]
```

Graceful shutdown when you pressed `Ctrl+C`:

```
17:08:19.408968 net1  In  IP 192.168.100.102.38578 > 192.168.100.101.9999: sctp (1) [SHUTDOWN]
17:08:19.409034 net1  Out IP 192.168.100.101.9999 > 192.168.100.102.38578: sctp (1) [SHUTDOWN ACK]
17:08:19.409057 net1  In  IP 192.168.100.102.38578 > 192.168.100.101.9999: sctp (1) [SHUTDOWN COMPLETE]
```

## Questions

1. TCP opens with 3 packets. Why does SCTP need 4, and why is the server's state "in the cookie"?
   <details><summary>Answer</summary>

   On `INIT`, the server keeps **no state**. It puts everything it needs
   into a signed **state cookie** inside `INIT ACK`. Only when the client
   sends the cookie back (`COOKIE ECHO`), proving it can receive packets at
   that address, does the server create the association. A flood of fake
   `INIT`s therefore costs the server no memory, unlike a TCP SYN flood.
   </details>

2. `OS: 1 MIS: 1` in INIT. What are they, and why 1?
   <details><summary>Answer</summary>

   **O**utbound **S**treams the sender wants, and **M**aximum **I**nbound
   **S**treams it accepts. The client asks for 1 because `--streams`
   defaults to 1. Each side then uses `min(my OS, peer's MIS)`. Exercise 7
   raises it.
   </details>

3. Look at TSN and SSEQ across several DATA chunks. What is the difference?
   <details><summary>Answer</summary>

   **TSN** (Transmission Sequence Number) counts every DATA chunk in one
   direction of the association. It is what `SACK` acknowledges, and what
   reliability is built on. **SSEQ** (stream sequence number) counts messages
   *within one stream* and is used to deliver each stream in order. With one
   stream they increase together. In exercise 7 they won't.
   </details>

4. Why are there heartbeats on `net2` but none on `net1`?
   <details><summary>Answer</summary>

   `net1` carries the data, and every `SACK` already proves it works.
   Heartbeats are only needed on **idle** paths, here the standby path `net2`.
   Each side heartbeats every 30 s (`HBINT` in exercise 3) plus some jitter,
   so you see both directions.
   </details>

5. What do `(B)(E)` on a DATA chunk mean?
   <details><summary>Answer</summary>

   **B**eginning and **E**nd fragment: the whole message fits in this chunk.
   A message larger than the path MTU is split into chunks with `(B)`, none,
   …, `(E)`, and the receiver gives the application one complete message.
   </details>

## Optional: open it in Wireshark

```bash
kubectl exec sctp-server -- timeout 40 tcpdump -i any -w /tmp/sctp.pcap sctp &
kubectl exec -it sctp-client -- timeout 35 client --demo
kubectl cp sctp-server:/tmp/sctp.pcap ./sctp.pcap
```

Copy `sctp.pcap` to your laptop and open it in Wireshark. Try
*Telephony → SCTP → Analyse this Association*, which draws the TSNs over time.

## Cleanup

Nothing.
