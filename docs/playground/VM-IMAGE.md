# Building the playground VM image (for maintainers)

Newcomers import a VirtualBox appliance (`.ova`) and start at
[exercise 0](00-verify-your-vm.md). This page lists what the appliance must
contain. Exercise 0 checks most of it, so run exercise 0 on the VM as the
final test before exporting.

## VM

* VirtualBox, Ubuntu 24.04, at least 4 vCPU, 8 GB RAM, 40 GB disk.
* NICs named **`enp0s3`** and **`enp0s8`** (the macvlan `master`s in
  `kubernetes/networks.yaml`). Any adapter type works, because the playground
  pods talk to each other on the same node.
* A user with sudo (needed for `./manage.sh k8s-load`).

## Software

* Single-node Kubernetes (kubespray) with containerd, Calico and **Multus**.
* `docker` (to build the image), with the user in the `docker` group.
* `lksctp-tools` on the host (`checksctp`), and the `sctp` kernel module
  loaded at boot (`echo sctp | sudo tee /etc/modules-load.d/sctp.conf`).
* `g++`, `cmake`, `libsctp-dev` (for `./manage.sh build`).
* Optional: `wireshark` or `tshark`.

## State before export

1. Clone this repository into `~/cba-kuberntes-client-server-sctp`.
2. `./manage.sh k8s-load`. The image is then already in containerd, so
   newcomers need neither sudo nor internet access for exercises 1–7.
3. `kubectl apply -f kubernetes/networks.yaml`, but **no pods** (newcomers
   run `./manage.sh up`).
4. Nothing else in the `default` namespace. In particular, no pods named
   `sctp-server` / `sctp-client` and no other pods using the
   `192.168.100.x` / `192.168.200.x` IPs. Remove leftovers from other
   experiments, such as the `sctp-abort-drop` DaemonSet.
5. Free disk: `docker builder prune -af`, remove unused images, and keep at
   least **15 GB free**. Below about 15 % free, kubelet sets `disk-pressure`
   and pods stay `Pending`.
6. Run [exercise 0](00-verify-your-vm.md) and exercise 1, then `./manage.sh down`.
7. Shut down the VM and export it: *File → Export Appliance*.
