# 4 – Multihoming and failover

**Goal:** take down the primary path while messages are flowing, watch SCTP
switch to the standby path, and follow the path through its states.

> 📘 **Background: how SCTP decides a path is down**
>
> Every path has an error counter. A DATA retransmission timeout or an
> unanswered HEARTBEAT on that path adds one.
>
> * Linux implements the **Potentially Failed (PF)** state (RFC 7829). After
>   the first timeout on the primary path it is marked *potentially failed*,
>   and new data goes to another active path **right away**.
> * When the counter passes `MAX_PATH_RTX` (5), the path becomes
>   **INACTIVE**, and the application gets a `PEER_ADDR_CHANGE …
>   ADDR_UNREACHABLE` notification.
> * When a heartbeat on a failed path is answered again, it becomes
>   **ACTIVE** (`ADDR_AVAILABLE`).
>
> Separately, if *all* paths fail and the association reaches `MAXRT` (10)
> retransmissions, the association itself is lost (`COMM_LOST`).

## Part A – quick failover

**1. Start a client with notifications** (terminal B):

```bash
kubectl exec -it sctp-client -- client --demo --events
```

**2. Pull the cable on the server's `net1`** (terminal C):

```bash
kubectl exec sctp-server -- ip link set net1 down
```

**3. Look at the client** (terminal B):

```
17:25:40.893 Server (stream 0): Telemetry message #4
17:25:41.896 Server (stream 0): Telemetry message #5
17:25:42.899 Server (stream 0): Telemetry message #6      <- net1 down at 17:25:42.425
17:25:45.971 Server (stream 0): Telemetry message #7      <- ~2 s late
17:25:46.973 Server (stream 0): Telemetry message #8
17:25:47.975 Server (stream 0): Telemetry message #9
```

No message is lost, and none arrives out of order. There's a single pause
of about 2 seconds, then messages arrive every second again.

**4. Look at the server's path to the client's `net1` address** (about 20 s
after `net1` went down):

```bash
kubectl exec sctp-server -- sed -n 2p /proc/net/sctp/remaddr
```
```
192.168.100.102  30 1 16000 5 0 0 1
```

The path is in state `1`, *potentially failed*, and its RTO has grown to
16 s. Check the `net2` path (`sed -n 3p`): it is still `2`, active.

## Part B – path declared unreachable

Leave `net1` down and check every 20 s:

```bash
watch -n 20 "kubectl exec sctp-server -- sed -n 2p /proc/net/sctp/remaddr"
```

What we measured:

| Time after `net1` down | RTO (ms) | STATE |
|------------------------|----------|-------|
| 20 s | 16000 | 1 (potentially failed) |
| 42 s | 32000 | 1 |
| 84 s | 60000 | 0 (inactive) |

At that point both sides receive a notification. In the client:

```
17:27:00.335 [event] PEER_ADDR_CHANGE 192.168.100.101 ADDR_UNREACHABLE
```

and in `kubectl logs sctp-server`:

```
17:27:07.635 Session [4] [event] PEER_ADDR_CHANGE 192.168.100.102 ADDR_UNREACHABLE
```

## Part C – recovery

```bash
kubectl exec sctp-server -- ip link set net1 up
```

The path comes back after its next heartbeat is answered. That can take
**over a minute**: the heartbeat interval is 30 s plus the path's RTO, which
has backed off to 60 s. We brought `net1` up at 17:27:24 and the client
reported:

```
17:28:33.777 [event] PEER_ADDR_CHANGE 192.168.100.101 ADDR_AVAILABLE
```

Each side probes on its own schedule, so the server may report
`ADDR_AVAILABLE` at a different moment.

## Questions

1. Why was the pause after `net1` went down only about 2 seconds?
   <details><summary>Answer</summary>

   It did see a gap, but a short one: #7 arrived about 3 s after #6
   instead of 1 s. Message #7 was sent on `net1` and lost. After one RTO
   (1 s) the retransmission timer fired, the path was marked *potentially
   failed*, and the retransmission went over `net2`. Without the PF state,
   the sender would keep retrying `net1` until `MAX_PATH_RTX` (5) errors with
   exponential backoff, a stall of about a minute.
   </details>

2. The RTO of the failed path grew 1000 → 16000 → 32000 → 60000. Why?
   <details><summary>Answer</summary>

   **Exponential backoff:** every timeout doubles the path's RTO, up to
   `rto_max` (60 s by default). Every unanswered heartbeat counts as a
   timeout, and after 5 errors the path is inactive.
   </details>

3. No event was printed when the path became "potentially failed". Why?
   <details><summary>Answer</summary>

   The PF state is a Linux optimisation. By default the kernel does not report
   it to applications (`net.sctp.pf_expose`). Applications only hear about
   the *real* state changes: UNREACHABLE and AVAILABLE. To see PF you have to
   read `/proc/net/sctp/remaddr`.
   </details>

4. Connect with only **one** server address, then take `net1` down again:
   `kubectl exec -it sctp-client -- client --demo --connect 192.168.100.101`.
   Does failover still work?
   <details><summary>Answer</summary>

   Yes. Even if you list only one server address, the server **announces both**
   in `INIT ACK`, so the association is still multihomed. The client's
   `--connect` list only says where to try connecting first. To get a
   single-path association, the **server** must bind one address. Edit
   `SCTP_BIND` in `kubernetes/pods.yaml`, then run `./manage.sh down && ./manage.sh up`.
   </details>

## Cleanup

```bash
kubectl exec sctp-server -- ip link set net1 up
```
