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
4. Run `bin/bootstrap-proxy.sh IMAGE_TAG` to install the proxy, set the image, and start the game. The first installation restarts the game and disconnects existing clients; ask players to save and log out first. Once installed, use `bin/deploy.sh IMAGE_TAG` for coordinated updates. The
   CI builds and publishes an image when a Git tag is pushed, using the Git tag as the image tag. Use a Docker-compatible tag such as `v0.1.0` (letters, digits, underscores, periods, and hyphens; no slash).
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

## Connection-preserving game updates

The game service on node port 31748 targets a separate, single-replica proxy.
The proxy connects directly to the game through the headless
`moosehead-upstream` service and shares the data volume. The PVC's node
constraints keep both pods on the storage node. Player addresses are passed to
the game through private files on that volume so existing site rules continue
to use the address the proxy sees.

Build and publish an image containing the handoff code before the one-time
`bin/bootstrap-proxy.sh IMAGE_TAG` step. The bootstrap installs the proxy
ConfigMap and Deployment, switches the game image, and directs the node port to
the proxy. This first restart does **not** preserve existing connections or save
players on their behalf. Ask everyone to save and log out first. Both scripts
accept an optional namespace before the image, defaulting to `moosehead`.

For later updates, `bin/deploy.sh IMAGE_TAG` pauses input at the proxy, asks the
game to save players, waits for the game to freeze, replaces the game pod, and
restores sessions after the replacement is ready. The game world boots normally:
combat and other in-memory world state reset; ordinary pits are emptied, while
persistent clan containers are saved. Players in character creation or
at login return to the login screen. Text typed during the pause and unsaved
editor or note drafts may be discarded.
If an individual session cannot be restored, that player is returned to login
when possible.

If a save fails, the script cancels the update and resumes the current game. If
the game does not finish preparing or the rollout fails, the proxy remains
paused to protect the saved state. The preparation timeout defaults to 300
seconds and can be changed with `MHS_HANDOFF_TIMEOUT`. Inspect the game and proxy logs. Once the
problem is resolved, rerun `bin/deploy.sh` with a working handoff-capable image;
the script resumes the pending handoff. Reconnect tokens expire after 15 minutes,
after which affected players must log in again. If preparation failed before the
game froze, `kubectl -n moosehead exec deployment/moosehead-proxy -- python
/app/proxy.py cancel` can resume normal operation; do not cancel after a
successful snapshot, because the old game is frozen. Deployments take an
exclusive lock on the data volume; if a deploy process is forcibly killed,
verify no deployment is running before removing `/data/handoff/deploy.lock`
from the proxy pod.

A restart or failure of the proxy pod itself disconnects players. Updating the
proxy ConfigMap does not change the running Python process; a proxy rollout must
be planned as a disconnecting maintenance event. Direct connections to the game
service bypass the proxy and cannot be preserved. The game and proxy must be the
only writers of the private `handoff` directory on the data volume. Avoid manual
rollouts or `kubectl set image` for the game: they bypass the save and handoff.

## Deployment change notes

After a successful coordinated rollout, `bin/deploy.sh` prepares a note for
players to read with `changes` if the deployment includes player-facing
changelog entries. It collects entries from every version after the previously
deployed version, including versions built but never deployed. The game imports
the note itself, keeping the running note list and saved notes in sync. If no
player entries are present, no note is created, but the deployed-version
baseline still advances.

Keep the local repository's Git history and changelog up to date before
deploying. Add player-facing text as an indented `Player:` item beneath the
corresponding versioned developer entry, for example:

```markdown
* `f11d4f6` — Fix pager buffer handling.
  * Player: Long output no longer cuts off or closes your connection.
```

A version can have multiple `Player:` items. Omit them for internal changes;
developer descriptions and missing versions do not appear in player notes.
The current note generator recognizes only seven-character commit SHA image tags;
release-tagged images do not yet generate deployment notes. The generator can be previewed with
`python3 bin/deployment-changes.py PREVIOUS_SHA TARGET_SHA`; if there are
player changes, the first line is delivery metadata followed by the note text.
Very long notes must be shortened to fit the game's note size limit.

The previous successful version is tracked in the shared handoff directory.
On the first deployment, the script uses the running game's `BUILD_VERSION`
as the baseline if it is a Git SHA. If no usable baseline exists, it warns and
starts tracking the new version without creating a historical note. Rollbacks do not automatically produce a player note. Other
image tags and older images without note-import support still deploy, but do
not receive automatic notes. A release tag beginning with `v` is recorded separately after a successful rollout,
and the previous SHA note baseline is retained while release-based notes are
under development. Other non-SHA image tags clear that baseline. If Git history is unavailable or the versions
are unrelated, deployment continues with a warning and retains the previous
baseline for a later attempt.

A note is staged only after the new game is ready. The game writes it to the
change-note file atomically and imports it into its in-memory list; retries of
the same staged note do not duplicate it. If a note remains pending, the next
deployment stops before pausing players so it cannot overwrite the
note. Check the game logs and the files in `/data/handoff` before resolving a
stuck note. The handoff directory is shared with the proxy and should remain
private to these services.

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
