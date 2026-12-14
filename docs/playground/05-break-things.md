# 5 – Break things on purpose

**Goal:** see how SCTP reacts to a closed port, packet loss and a crashing
peer. These are the situations you will debug in real systems.

> 📘 **Background: ABORT vs SHUTDOWN**
>
> `SHUTDOWN` is a polite close: both sides first deliver all outstanding
> data. `ABORT` is an immediate close with no delivery guarantees. A host
> also answers with `ABORT` when it receives a packet that belongs to no
> association, called an **"out of the blue" (OOTB)** packet: for example an
> `INIT` to a port nobody listens on (TCP would send a RST).

## A – connect to a closed port

Terminal A:

```bash
kubectl exec -it sctp-server -- tcpdump -i any -nn sctp
```

Terminal B (stop it with `Ctrl+C` after a few seconds):

```bash
kubectl exec -it sctp-client -- client --port 9998
```
```
sctp_connectx: Connection refused
Server not ready, retrying in 2 seconds...
sctp_connectx: Connection refused
Server not ready, retrying in 2 seconds...
```

Capture:

```
net1  In  IP 192.168.100.102.54409 > 192.168.100.101.9998: sctp (1) [INIT] [init tag: 1820706362] [rwnd: 106496] [OS: 1] [MIS: 1] [init TSN: 4289258944]
net1  Out IP 192.168.100.101.9998 > 192.168.100.102.54409: sctp (1) [ABORT]
```

## B – packet loss on the primary path

`tc netem` makes the kernel drop packets. Drop 30 % of what the **client**
sends on `net1`:

```bash
kubectl exec sctp-client -- tc qdisc add dev net1 root netem loss 30%
kubectl exec -it sctp-client -- client --demo
```

Let it run for 20–30 s. In a third terminal, look at the client's paths and
counters:

```bash
kubectl exec sctp-client -- cat /proc/net/sctp/remaddr
kubectl exec sctp-client -- grep -E 'T3Retransmits|FastRetransmits' /proc/net/sctp/snmp
```
```
ADDR ASSOC_ID HB_ACT RTO MAX_PATH_RTX REM_ADDR_RTX START STATE
192.168.100.101  39 1 3000 5 0 0 2
192.168.200.101  39 1 1000 5 0 0 2
SctpT3Retransmits               	1
SctpFastRetransmits             	0
```

Remove the loss when you are done:

```bash
kubectl exec sctp-client -- tc qdisc del dev net1 root
```

## C – the server crashes

Keep a client running (terminal B: `client --demo`) and kill the server
process:

```bash
kubectl exec sctp-server -- pkill server
```

Client:

```
17:30:17.742 Server (stream 0): Telemetry message #4
17:30:18.744 Server (stream 0): Telemetry message #5
sctp_sendmsg: Broken pipe
```

A capture in the **client** pod (`kubectl exec -it sctp-client -- tcpdump -i any -nn sctp`;
a capture in the server pod dies with the server container) shows:

```
net1  In  IP 192.168.100.101.9999 > 192.168.100.102.44392: sctp (1) [SHUTDOWN]
net1  Out IP 192.168.100.102.44392 > 192.168.100.101.9999: sctp (1) [SHUTDOWN ACK]
net1  In  IP 192.168.100.101.9999 > 192.168.100.102.44392: sctp (1) [SHUTDOWN COMPLETE]
```

Kubernetes restarts the server container (`RESTARTS` becomes 1 in
`kubectl get pods`). Start the client again: it connects to the new server
straight away.

## Questions

1. In part A the client gets `Connection refused`. Which packet caused that?
   <details><summary>Answer</summary>

   The `ABORT` that the server's kernel sent in reply to the `INIT`. No
   process listens on port 9998, so the `INIT` was out of the blue.
   </details>

2. In part B, with 30 % loss, did any message get lost or arrive out of order?
   <details><summary>Answer</summary>

   No. Every lost DATA chunk is retransmitted (count them in
   `SctpT3Retransmits`), and each stream is delivered in order. The cost is
   time: each loss adds about one RTO (≥ 1 s here), and you can see the RTO of
   the lossy path grow in `remaddr`. SCTP may also retransmit on the *other*
   path: RFC 9260 recommends sending retransmissions to a different active
   address if one exists.
   </details>

3. In part C, did the client see `ABORT` or `SHUTDOWN`?
   <details><summary>Answer</summary>

   `SHUTDOWN`. When a process dies, the **kernel** closes its sockets, and
   closing an SCTP socket does a graceful shutdown, so the client sees no
   `ABORT`. The client only notices on its next `sctp_sendmsg`, which fails
   with `EPIPE` (*Broken pipe*). (The client ignores `SIGPIPE`; otherwise
   the signal would have killed it silently.) You get an `ABORT` when the whole
   host or pod disappears and comes back. The new kernel knows nothing of the
   association, so it answers the next packet as out of the blue. Try
   `kubectl delete pod sctp-server`, then `./manage.sh up`, with a client still running.
   </details>

## Cleanup

```bash
kubectl exec sctp-client -- tc qdisc del dev net1 root 2>/dev/null || true
```
