# Kubernetes test deployment

These manifests create a single-instance Moosehead deployment in a separate
`moosehead` namespace. The game is exposed on node port 31748 and the HTTP API on node port 31749. The deployment starts at zero replicas so an empty volume cannot boot.
The existing application image expects the full game data tree at
`/mud/moosehead/data` and requires the build version, MUD port, and HTTP port
as positional arguments.

The claim uses the cluster's `local-path` storage class. This is node-local,
not replicated, and `ReadWriteOnce` does not guarantee a single pod writer.
Use one replica and the `Recreate` strategy. Back up data independently. The
2 GiB claim is an initial request; verify capacity for the restored backup and
future growth. Local-path provisioning may not enforce that requested size.

## Initial setup

1. Restore the chosen backup to a local directory containing `area/area.act`,
   `area/new_helps.are`, and `player/`. Inspect the backup before copying it.
   The production backup location and archive layout depend on the existing
   backup configuration, which is not stored in this repository.
2. Apply `deploy/namespace.yaml`, then apply `deploy/storage.yaml` and
   `deploy/mud.yaml` in the `moosehead` namespace.
3. Run `bin/seed-data.sh /path/to/restored-data`. It copies the complete data
   tree, refuses to overwrite a nonempty claim, and requires the game to be
   scaled down. A failed copy can leave a partially populated claim; inspect
   it before deciding how to recover.
4. Run `bin/deploy.sh IMAGE_TAG` to set the image and start the game. The
   CI publishes images tagged with the first seven characters of the commit SHA.
   Full SHA tags are also shown in-game as their first seven characters, and
   non-SHA tags are shown unchanged. The default image tag in the manifest is
   the commit available when these files were prepared. The CI image registry may require an image pull secret if
   the package is private.
5. Check the pod logs and use `kubectl -n moosehead port-forward svc/moosehead
   4000:4000` for an isolated playtest. The HTTP API is available internally on
   port 4080. To connect through the network, use a cluster node address and
   port 31748 for the game or 31749 for HTTP. External access may also require
   router or firewall configuration.

For another namespace, pass it as the first argument to either script. Apply
that namespace separately before applying the namespaced manifests.

The listener-based startup and readiness probes check the HTTP socket, which
opens after area loading. They do not verify that the main game loop is
progressing. No liveness probe is configured. Moosehead does not yet perform a
clean save in response to Kubernetes SIGTERM; do not treat this test setup as a
production cutover until graceful shutdown and backup/restore have been tested.

## S3 backups

`backup.yaml` defines daily, weekly, and monthly CronJobs that archive the
`moosehead-data` claim to S3 with the same backup image as the local Docker
volume script. They run at 01:00 UTC daily, 02:00 UTC on Monday, and 03:00 UTC
on the first of each month, respectively. Retention is 7, 31, and 365 days.
Each job has a five-minute start window and a 55-minute deadline to keep the
regularly scheduled jobs from overlapping.

The daily, weekly, and monthly jobs target `mhs-mud-data-backup`,
`mhs-mud-data-backup-weekly`, and `mhs-mud-data-backup-monthly`, respectively.
Create a Kubernetes Secret named `moosehead-backup-s3` containing S3
authentication settings with access to these buckets. For example, using a local
environment file that is not checked into Git:

```sh
kubectl -n moosehead create secret generic moosehead-backup-s3 --from-env-file=/path/to/s3-credentials.env
kubectl -n moosehead apply -f deploy/backup.yaml
```

The environment file can contain `AWS_ACCESS_KEY_ID` and
`AWS_SECRET_ACCESS_KEY` if static credentials are required, or the backup
image's supported IAM settings. Limit access to the intended buckets and
protect the Kubernetes Secret. The policy in `backup-iam-policy.json` scopes
access to the new archive prefixes in the three buckets. Check `kubectl -n moosehead get cronjobs,jobs`
and job logs for success. A one-off test can be started with
`kubectl -n moosehead create job --from=cronjob/moosehead-backup-daily moosehead-backup-test`.

Archives use distinct `k8s-moosehead-{daily,weekly,monthly}-` prefixes, and
pruning is restricted to each tier's prefix; existing backup objects are left
alone. Each job reads the volume while the game is running. This matches the
old volume backup approach but is not a point-in-time snapshot: files modified
during the archive may be inconsistent. Extract an archive into a temporary
directory and pass its `backup/data` directory to `bin/seed-data.sh` when
restoring into an empty, stopped deployment. Verify a restore before relying on
the backups.
