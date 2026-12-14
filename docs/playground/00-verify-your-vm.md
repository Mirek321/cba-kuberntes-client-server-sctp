# 0 – Verify your VM

**Goal:** make sure the playground VM you imported has everything the
exercises need, before you spend time on them.

> 📘 **Background: what is on the VM?**
>
> * **Kubernetes** (one node, installed with kubespray) runs containers in
>   *pods*. Every pod gets a normal network interface, `eth0`, from the cluster
>   network plugin (Calico).
> * **Multus** is a "meta" network plugin: it lets a pod have *more than one*
>   interface. A `NetworkAttachmentDefinition` (NAD) describes one extra
>   network; a pod asks for it with the `k8s.v1.cni.cncf.io/networks`
>   annotation.
> * Our two NADs use **macvlan**: each pod interface becomes a virtual copy of
>   a physical NIC of the VM (`enp0s3` for path A, `enp0s8` for path B), with
>   its own MAC and a fixed IP.
> * **SCTP** is implemented in the Linux kernel (module `sctp`). Programs use
>   it through ordinary sockets plus a few extra functions from `libsctp`.

## Steps

Run these on the VM, in the repository folder (`~/cba-kuberntes-client-server-sctp`).

**1. The node is ready**

```bash
kubectl get nodes
```
```
NAME    STATUS   ROLES           AGE    VERSION
node1   Ready    control-plane   119d   v1.36.3
```

**2. Multus is running and both networks exist**

```bash
kubectl get pods -n kube-system | grep multus
kubectl get network-attachment-definitions
```
```
kube-multus-ds-amd64-drs8d   1/1     Running   82 (153m ago)   119d
NAME            AGE
macvlan-conf    116d
macvlan-conf2   115d
```

If the NADs are missing, create them: `kubectl apply -f kubernetes/networks.yaml`.

**3. The two NICs that the networks use are up**

```bash
ip -br link show enp0s3
ip -br link show enp0s8
```
```
enp0s3           UP             08:00:27:9d:c3:24 <BROADCAST,MULTICAST,UP,LOWER_UP>
enp0s8           UP             08:00:27:7b:dc:06 <BROADCAST,MULTICAST,UP,LOWER_UP>
```

**4. The kernel supports SCTP**

```bash
checksctp
```
```
SCTP supported
```

**5. The playground image is in containerd**

```bash
sudo crictl images | grep sctp-playground
```
```
docker.io/library/sctp-playground   local   <image id>   <size>
```

If it is missing, build and import it: `./manage.sh k8s-load` (takes a few
minutes the first time).

**6. There is enough free disk**

```bash
df -h /
```

You need at least **15 GB free** (and less than ~85 % used). Below that,
Kubernetes marks the node with `disk-pressure` and refuses to start pods: they
stay `Pending`, and `kubectl describe pod` shows
`node(s) had untolerated taint(s)`. Free space with `docker builder prune -f`.

**7. Start the playground**

```bash
./manage.sh up
kubectl get pods
```
```
pod/sctp-client condition met
pod/sctp-server condition met
NAME          READY   STATUS    RESTARTS   AGE
sctp-client   1/1     Running   0          9s
sctp-server   1/1     Running   0          10s
```

✅ All seven steps worked? Go to [exercise 1](01-build-and-run.md).

## Troubleshooting

| Symptom | Likely cause |
|---------|--------------|
| Pod stuck in `ContainerCreating`, events say `Pulling image` | The image is not in containerd, so Kubernetes tries Docker Hub. Run `./manage.sh k8s-load`. |
| Pod `ErrImageNeverPull` | Same: image not imported. |
| Pod `Pending`, taint `disk-pressure` | Disk too full, see step 6. |
| `kubectl apply` says `pod updates may not change fields` | A pod with the same name, from something else, already exists. Delete it first. |
| Events mention `macvlan` / `master` not found | The VM's NICs have different names. Change `master` in `kubernetes/networks.yaml`. |
