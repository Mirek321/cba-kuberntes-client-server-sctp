# SCTP playground

A hands-on introduction to **SCTP** (Stream Control Transmission Protocol)
using a small C++ echo server and client that run as two Kubernetes pods,
connected by **two independent networks**.

You will watch an SCTP association being set up, look at it from the kernel's
point of view, pull a network cable out (virtually) and see SCTP keep going,
break things on purpose, and use multiple streams.

**Time:** about half a day for the core path, plus an hour or two for the
stretch exercises.
**Audience:** everyone. If you already know a topic, skip the
📘 *Background* boxes.

## What you are working with

```
          sctp-client pod                          sctp-server pod
   ┌───────────────────────────┐            ┌───────────────────────────┐
   │  client                   │            │  server   (port 9999)     │
   │                           │            │                           │
   │  net1 192.168.100.102 ────┼── path A ──┼──── net1 192.168.100.101  │
   │  net2 192.168.200.102 ────┼── path B ──┼──── net2 192.168.200.101  │
   │  eth0 (Calico, unused)    │            │  eth0 (Calico, unused)    │
   └───────────────────────────┘            └───────────────────────────┘
```

* One **SCTP association** (SCTP's word for a connection) uses both paths.
  One is the *primary* path that carries data; the other is a standby that is
  only probed with heartbeats.
* `net1` and `net2` are extra interfaces added by **Multus** (see
  [exercise 0](00-verify-your-vm.md)).
* The server echoes every message back, on the same stream it came in on.

## Exercises

| # | Exercise | Time | Type |
|---|----------|------|------|
| 0 | [Verify your VM](00-verify-your-vm.md) | 10 min | setup |
| 1 | [Build, deploy, read the code](01-build-and-run.md) | 40 min | core |
| 2 | [Capture the packets](02-packet-capture.md) | 40 min | core |
| 3 | [Look at the kernel's view](03-inspect-associations.md) | 30 min | core |
| 4 | [Multihoming and failover](04-multihoming-failover.md) | 40 min | core |
| 5 | [Break things on purpose](05-break-things.md) | 40 min | core |
| 6 | [SCTP vs TCP](06-sctp-vs-tcp.md) | 30 min | stretch |
| 7 | [Streams and notifications](07-streams-and-events.md) | 45 min | stretch |

Do them in order: each one builds on the previous one.

## Cheat sheet

```bash
./manage.sh k8s-load            # build image + import into containerd (sudo)
./manage.sh up                  # create networks + pods, wait until Ready
./manage.sh down                # delete the pods

kubectl logs -f sctp-server                              # server output
kubectl exec -it sctp-client -- client                   # interactive client
kubectl exec -it sctp-client -- client --demo            # 1 message / second
kubectl exec -it sctp-server -- tcpdump -i any -nn sctp  # watch packets
kubectl exec sctp-server -- cat /proc/net/sctp/assocs    # live associations
```

`server --help` and `client --help` list all options. Every option can also be
set with an environment variable; the pods set `SCTP_BIND`, `SCTP_CONNECT` and
`SCTP_PORT`, which is why `client` with no arguments connects using both paths.

## Further reading

* [RFC 9260](https://www.rfc-editor.org/rfc/rfc9260) – the SCTP specification
  (sections 1–3 are a readable overview).
* [RFC 6458](https://www.rfc-editor.org/rfc/rfc6458) – the sockets API used in
  this code (`sctp_bindx`, `sctp_connectx`, `sctp_sendmsg`, notifications).
* `man 7 sctp` on any Linux machine.
