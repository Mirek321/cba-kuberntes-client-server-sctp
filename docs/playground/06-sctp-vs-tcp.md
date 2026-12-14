# 6 – SCTP vs TCP (stretch)

**Goal:** understand what SCTP gives you that TCP does not, and see one of
those differences on the wire.

> 📘 **Background: the comparison**
>
> | | TCP | UDP | SCTP |
> |---|---|---|---|
> | Connection | yes | no | yes (association) |
> | Reliable, retransmits | yes | no | yes (can be made partial, RFC 3758) |
> | Unit of data | **byte stream** | message | **message** |
> | Ordering | everything | none | **per stream**; unordered also possible |
> | Several IP addresses per connection | no (only with MPTCP) | – | **yes** |
> | Handshake | 3-way | – | 4-way with cookie |
> | Keepalive of idle paths | optional | – | heartbeats per path, always on |

## Experiment – one big message

TCP has no idea where your messages begin and end. A program that writes
5000 bytes may see them arrive as 1448 + 1448 + 2104, and has to add its own
framing (a length prefix, newlines...). SCTP keeps the boundary.

Start a capture (terminal A):

```bash
kubectl exec -it sctp-server -- tcpdump -i any -nn sctp
```

Send one 5000-byte message (terminal B):

```bash
kubectl exec sctp-client -- sh -c 'head -c 5000 /dev/zero | tr "\0" x; echo; echo exit' \
  | kubectl exec -i sctp-client -- client > /dev/null
```

Capture:

```
net1  In  IP 192.168.100.102.60243 > 192.168.100.101.9999: sctp (1) [DATA] (B) [TSN: 1510677496] [SID: 0] [SSEQ 0] [PPID 0x0]
net1  In  IP 192.168.100.102.60243 > 192.168.100.101.9999: sctp (1) [DATA] [TSN: 1510677497] [SID: 0] [SSEQ 0] [PPID 0x0]
net1  In  IP 192.168.100.102.60243 > 192.168.100.101.9999: sctp (1) [DATA] [TSN: 1510677498] [SID: 0] [SSEQ 0] [PPID 0x0]
net1  In  IP 192.168.100.102.60243 > 192.168.100.101.9999: sctp (1) [DATA] (E) [TSN: 1510677499] [SID: 0] [SSEQ 0] [PPID 0x0]
net1  Out IP 192.168.100.101.9999 > 192.168.100.102.60243: sctp (1) [SACK] [cum ack 1510677499] ... , (2) [DATA] (B) [TSN: 2881091852] [SID: 0] [SSEQ 0] [PPID 0x0]
net1  Out IP 192.168.100.101.9999 > 192.168.100.102.60243: sctp (1) [DATA] [TSN: 2881091853] [SID: 0] [SSEQ 0] [PPID 0x0]
net1  Out IP 192.168.100.101.9999 > 192.168.100.102.60243: sctp (1) [DATA] [TSN: 2881091854] [SID: 0] [SSEQ 0] [PPID 0x0]
net1  Out IP 192.168.100.101.9999 > 192.168.100.102.60243: sctp (1) [DATA] (E) [TSN: 2881091855] [SID: 0] [SSEQ 0] [PPID 0x0]
```

Server log (`kubectl logs sctp-server --tail=3`): **one** `received:` line with
all 5000 `x`.

## Questions

1. How many DATA chunks carried the 5000-byte message, and how can the receiver tell where the message ends?
   <details><summary>Answer</summary>

   Four, each with its own TSN, because the message does not fit in one
   packet (`maxseg:1452` in `ss` from exercise 3). The first is flagged
   `(B)`egin, the last `(E)`nd, and the middle ones have no flag. All four
   share one `SSEQ`, because together they are one message. The receiving
   kernel puts them back together and `sctp_recvmsg` returns all 5000 bytes
   at once. The application never sees fragments.
   </details>

2. What is **head-of-line blocking**, and how do SCTP streams avoid it?
   <details><summary>Answer</summary>

   With TCP, if one segment is lost, *everything* behind it waits for the
   retransmission, even data that has nothing to do with the lost segment.
   In SCTP, ordering is per **stream**. A lost message on stream 1 only holds
   back later messages on stream 1; messages on stream 2 are delivered at
   once. Signalling protocols use this to put independent dialogues or
   procedures on different streams.
   </details>

3. Multipath TCP (MPTCP) also uses several paths. How is it different from SCTP multihoming?
   <details><summary>Answer</summary>

   MPTCP sends over **all** paths at the same time, to add bandwidth. Classic
   SCTP multihoming uses **one** primary path, and the others are standbys
   for redundancy. (Concurrent multipath transfer for SCTP exists as an
   extension, but the Linux kernel does not implement it.)
   </details>

4. Why does telecom signalling use SCTP, while the web moved from TCP to QUIC?
   <details><summary>Answer</summary>

   Signalling runs inside operator networks, where nodes have several
   interfaces on separate networks, and failover within seconds is a
   requirement. SCTP gives that in the kernel. On the internet, middleboxes
   (NAT, firewalls) often drop anything that is not TCP or UDP, so new
   protocols are built on UDP instead. QUIC borrowed SCTP ideas: streams
   without head-of-line blocking, and connection migration.
   </details>

## Cleanup

Nothing.
