# SCTP multihoming client/server on Kubernetes

A small C++20 SCTP echo server and client. The two run as Kubernetes pods,
each with two extra network interfaces from Multus (macvlan), so a single
SCTP association uses **two independent paths** and survives the failure of
one of them.

**New here? Start with the [SCTP playground](docs/playground/README.md).**
It is a half-day, hands-on walkthrough built on this repository.

## Layout

| Path | Contents |
|------|----------|
| `server/` | `server`: accepts associations, one thread per association, echoes each message on the stream it arrived on |
| `client/` | `client`: interactive, or `--demo` (one message per second) |
| `common/` | `sctp_utils`: multihomed bind, notification subscription, stream count, event printing |
| `kubernetes/networks.yaml` | Two Multus `NetworkAttachmentDefinition`s (macvlan on `enp0s3` and `enp0s8`) |
| `kubernetes/pods.yaml` | `sctp-server` (192.168.100.101 + 192.168.200.101) and `sctp-client` (.102 on both) |
| `Dockerfile` | Multi-stage image `sctp-playground:local`: both binaries plus `tcpdump`, `iproute2`, `lksctp-tools` |
| `manage.sh` | Build, image and Kubernetes helper commands |
| `docs/playground/` | Exercises for new team members |

## Build and run locally

Needs `g++`, `cmake` and `libsctp-dev` (Ubuntu: `sudo apt-get install -y g++ cmake libsctp-dev lksctp-tools`).

```bash
./manage.sh build
./manage.sh run server &                 # listens on all addresses, port 9999
./manage.sh run client --demo            # connects to 127.0.0.1
```

Options (each can also be set by an environment variable):

```
server [--bind IP[,IP...]] [--port N] [--streams N] [--events]
client [--demo] [--connect IP[,IP...]] [--bind IP[,IP...]] [--port N] [--streams N] [--events]
```

| Option | Env | Meaning |
|--------|-----|---------|
| `--bind` | `SCTP_BIND` | Local addresses (multihoming). Default: all (server), kernel's choice (client) |
| `--connect` | `SCTP_CONNECT` | Server addresses, passed to `sctp_connectx` |
| `--port` | `SCTP_PORT` | Default 9999 |
| `--streams` | `SCTP_STREAMS` | Streams requested; the client sends round-robin over them |
| `--events` | `SCTP_EVENTS=1` | Print SCTP notifications (association and path changes) |
| `--demo` | `SCTP_DEMO=1` | Client only: send one message per second |

## Run on Kubernetes

Needs a cluster with Multus, containerd, and the NICs named in
`kubernetes/networks.yaml`. Images are built locally, not pulled.

```bash
./manage.sh k8s-load     # docker build + import into containerd (sudo)
./manage.sh up           # networks + pods
kubectl logs -f sctp-server
kubectl exec -it sctp-client -- client --demo --events
./manage.sh down
```
