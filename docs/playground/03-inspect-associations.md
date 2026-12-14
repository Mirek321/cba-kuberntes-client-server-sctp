# 3 – Look at the kernel's view

**Goal:** inspect a live association with the tools you will use when
debugging real SCTP systems: `/proc/net/sctp/*` and `ss`.

> 📘 **Background: endpoints, associations, transports**
>
> * An **endpoint** is one side's socket: a port plus a *set* of local
>   addresses.
> * An **association** connects two endpoints.
> * A **transport** (or *path*) is one remote address of an association.
>   Each has its own state, RTT/RTO and error counter. The one that carries
>   data is the **primary** path.

## Steps

**1. Keep a client running** (terminal B):

```bash
kubectl exec -it sctp-client -- client --demo
```

**2. Endpoints** (listening sockets) on the server:

```bash
kubectl exec sctp-server -- cat /proc/net/sctp/eps
```
```
 ENDPT     SOCK   STY SST HBKT LPORT   UID INODE LADDRS
       0        0 2   10  38   9999      0 654491 192.168.100.101 192.168.200.101
```

**3. Associations:**

```bash
kubectl exec sctp-server -- cat /proc/net/sctp/assocs
```
```
 ASSOC     SOCK   STY SST ST HBKT ASSOC-ID TX_QUEUE RX_QUEUE UID INODE LPORT RPORT LADDRS <-> RADDRS HBINT INS OUTS MAXRT T1X T2X RTXC wmema wmemq sndbuf rcvbuf
       0        0 2   1   3  0      54        0        0       0 658045 9999  54967  192.168.100.101 192.168.200.101 <-> *192.168.100.102 192.168.200.102 	   30000     1     1   10    0    0        0        1        0   212992   212992
```

**4. Paths (remote addresses):**

```bash
kubectl exec sctp-server -- cat /proc/net/sctp/remaddr
```
```
ADDR ASSOC_ID HB_ACT RTO MAX_PATH_RTX REM_ADDR_RTX START STATE
192.168.100.102  54 1 1000 5 0 0 2
192.168.200.102  54 1 1000 5 0 0 2
```

**5. The same with `ss`:**

```bash
kubectl exec sctp-server -- ss -Sanpi
```
```
State    Recv-Q Send-Q        Local Address:Port    Peer Address:Port Process
LISTEN   0      10          192.168.100.101:9999         0.0.0.0:*     users:(("server",pid=8,fd=3))
	 locals:192.168.100.101,192.168.200.101 v4mapped:1
ESTAB    0      0           192.168.100.101:9999 192.168.100.102:54967 users:(("server",pid=8,fd=4))
	 locals:192.168.100.101,192.168.200.101 v4mapped:1
`- ESTAB 0      1216   192.168.100.101%net1:9999 192.168.100.102:54967 users:(("server",pid=8,fd=4))
	 locals:192.168.100.101,192.168.200.101 peers:192.168.100.102,192.168.200.102 tag:cb01b4aa state:ESTAB rwnd:106496 unackdata:1 instrms:1 outstrms:1 maxburst:4 maxseg:1452 prwnd:106476 ptag:f8d04146 pcapable:98 psack:2
```

**6. Protocol counters** for the whole network namespace:

```bash
kubectl exec sctp-server -- cat /proc/net/sctp/snmp
```
```
SctpCurrEstab                   	1
SctpPassiveEstabs               	11
SctpAborteds                    	0
SctpShutdowns                   	10
SctpOutSCTPPacks                	340
SctpInSCTPPacks                 	569
SctpT3Retransmits               	1
...
```

## Reading the columns

| File | Column | Meaning |
|------|--------|---------|
| `assocs` | `ST` | Association state; `3` = ESTABLISHED |
| `assocs` | `*` before an address | The **primary path** |
| `assocs` | `HBINT` | Heartbeat interval in ms (30 s) |
| `assocs` | `INS` / `OUTS` | Inbound / outbound streams negotiated |
| `assocs` | `MAXRT` | Max retransmissions of the whole association before it is declared dead |
| `assocs` | `RTXC` | Retransmissions so far |
| `remaddr` | `RTO` | Current retransmission timeout of this path, in ms |
| `remaddr` | `MAX_PATH_RTX` | Errors before this *path* is declared down (5) |
| `remaddr` | `REM_ADDR_RTX` | Retransmissions on this path so far |
| `remaddr` | `STATE` | `2` ACTIVE, `1` POTENTIALLY FAILED, `0` INACTIVE |

## Questions

1. Which client address is primary, and why that one?
   <details><summary>Answer</summary>

   `*192.168.100.102`. By default the primary path is the address the
   association was set up on. The client listed `192.168.100.101` first in
   `SCTP_CONNECT`, so the handshake went over `net1`. An application can
   change it with the `SCTP_PRIMARY_ADDR` socket option.
   </details>

2. `ss` shows `192.168.100.101%net1` in the sub-line. What does `%net1` tell you?
   <details><summary>Answer</summary>

   The interface the association's current primary path leaves through.
   It's useful when you have several interfaces and wonder which one the
   traffic actually uses.
   </details>

3. Why is `SctpPassiveEstabs` greater than 1 when only one client is connected?
   <details><summary>Answer</summary>

   It counts every association *ever* accepted in this network namespace,
   including the clients you ran earlier. `SctpCurrEstab` is the number of
   associations open right now.
   </details>

4. Run `cat /proc/net/sctp/assocs` in the **client** pod. What is different?
   <details><summary>Answer</summary>

   Local and remote addresses swap, the local port is a random ephemeral port,
   and the primary path is `*192.168.100.101`. Each side has its *own* view
   of the association and its *own* primary path.
   </details>

## Cleanup

Stop the client with `Ctrl+C`.
