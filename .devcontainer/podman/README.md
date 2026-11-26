# Podman dev container

Note that the Compose filename and Dockerfile name are retained for Dev Containers compatibility; neither requires the Docker engine.

References:
- [Podman user namespaces and volume labels](https://docs.podman.io/en/latest/markdown/podman-run.1.html)
- [VS Code Podman support and Compose providers](https://code.visualstudio.com/remote/advancedcontainers/docker-options#_podman)

## Host setup

Make sure that Dev container user settings are pointing to Podman (if you won't use Docker), in `$HOME/.config/Code/User/settings.json` (for Linux):

```json
"dev.containers.dockerPath": "podman",
"dev.containers.dockerComposePath": "podman-compose"
```

Run as your normal user, not through `sudo`.

In VS Code, run **Dev Containers: Reopen in Container**, and choose **C/C++ Project Example (Podman)**. The `docker-compose.yml` filename is retained for Dev Containers compatibility.
