FROM docker.io/library/debian:13.7@sha256:9c6e381421d0f48d1b8133e573f33c185ee16cbf505eda9c4a8a4791b25ea8a6

# TO DO: Adjust the following as needed for your development environment
# - Get host OS user UID/GID and set them as build args to avoid permission issues with mounted volumes

# Avoid interactive prompts during package installation
ENV DEBIAN_FRONTEND=noninteractive

# Refresh the package index and install tools in the same layer.
RUN apt-get update \
    && apt-get install -y --no-install-recommends \
        afl++ \
        build-essential \
        ca-certificates \
        clang-format-19 \
        clang-tidy-19 \
        cppcheck \
        gdb \
        git \
        lcov \
        libc6-dbg \
        libgmock-dev \
        libgtest-dev \
        locales \
        sudo \
        valgrind \
    && rm -rf /var/lib/apt/lists/*

# Generate UTF-8 locale so host LANG/LC_* env vars (forwarded by VS Code) resolve
RUN sed -i 's/^# *en_US.UTF-8 UTF-8/en_US.UTF-8 UTF-8/' /etc/locale.gen && locale-gen
ENV LANG=en_US.UTF-8 LANGUAGE=en_US:en LC_ALL=en_US.UTF-8

# If you have permission issues due to running a root in container, you can run the
# following command inside the container: sudo chown -R $(whoami):$(whoami) /workspace

ARG USERNAME=engemil

# Keep these IDs aligned with user and userns_mode in docker-compose.yml
RUN groupadd --gid 1000 "$USERNAME" \
    && useradd --uid 1000 --gid 1000 --create-home --shell /bin/bash "$USERNAME" \
    && printf '%s ALL=(ALL:ALL) NOPASSWD:ALL\n' "$USERNAME" > /etc/sudoers.d/devcontainer \
    && chmod 0440 /etc/sudoers.d/devcontainer

# Switch to the new user
USER ${USERNAME}
WORKDIR /workspace

## Here you can add any additional tools or dependencies that you want to install as the non-root user with sudo privileges.

