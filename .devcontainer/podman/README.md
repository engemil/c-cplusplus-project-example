# Podman dev container

Note that the Compose filename and Dockerfile name are retained for Dev Containers compatibility; neither requires the Docker engine.

References:
- [Podman user namespaces and volume labels](https://docs.podman.io/en/latest/markdown/podman-run.1.html)
- [VS Code Podman support and Compose providers](https://code.visualstudio.com/remote/advancedcontainers/docker-options#_podman)

## Host setup

Install `podman` and `podman-compose` on the host. For rootless Podman, make sure `newuidmap` and `newgidmap` are available (provided by `uidmap` on Debian/Ubuntu) and your user has subordinate ID ranges in `/etc/subuid` and `/etc/subgid`. The Compose profile uses `keep-id` to map your host user to UID/GID `1000:1000` inside the container. Run Podman as your normal user, not through `sudo`.

Make sure that Dev container user settings are pointing to Podman (if you won't use Docker), in `$HOME/.config/Code/User/settings.json` (for Linux):

```json
"dev.containers.dockerPath": "podman",
"dev.containers.dockerComposePath": "podman-compose"
```

Check the installed provider with `podman-compose --version`. If the Dev Containers log shows `podman compose` invoking Docker Compose, run `podman compose version` to see which provider is selected. To select `podman-compose` explicitly, fully quit VS Code and reopen it from the project root with `PODMAN_COMPOSE_PROVIDER="$(command -v podman-compose)" code .`.

In VS Code, run **Dev Containers: Reopen in Container**, and choose **C/C++ Project Example (Podman)**. The `docker-compose.yml` filename is retained for Dev Containers compatibility.
