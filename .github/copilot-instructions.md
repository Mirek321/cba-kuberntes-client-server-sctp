# Copilot instructions for cba-kuberntes-client-server-sctp

C++20 SCTP echo server and client using the Linux kernel SCTP stack and
`libsctp` (one-to-one style sockets: `SOCK_STREAM` + `IPPROTO_SCTP`). There
are no Protocol Buffers and no unit tests.

* Build: `./manage.sh build` (CMake; binaries in `build/bin/`).
* Image: `./manage.sh image` builds `sctp-playground:local`; `./manage.sh k8s-load`
  also imports it into containerd (pods use `imagePullPolicy: Never`).
* Kubernetes: `./manage.sh up` / `down`; manifests in `kubernetes/`.
* Shared SCTP helpers live in `common/` (`sctp_utils`). Use them rather than
  repeating `sctp_bindx` / `SCTP_EVENTS` / `SCTP_INITMSG` code.
* All addresses, port, stream count and event printing are options with
  environment-variable fallbacks. Do not hardcode IPs.
* Output is unbuffered (`std::unitbuf`) and both binaries ignore `SIGPIPE`.
* `docs/playground/` contains exercises with real command output. When you
  change behaviour or output format, update the affected exercise.
