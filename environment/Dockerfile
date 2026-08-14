FROM gcc:13

# Build tools
RUN apt-get update && apt-get install -y --no-install-recommends \
        cmake \
        python3 \
        python3-pip \
        git \
        ca-certificates \
    && rm -rf /var/lib/apt/lists/*

# gcovr for coverage reporting
RUN pip3 install --no-cache-dir "gcovr==6.0"

# Workspace layout expected by the Harbor test runner:
#   /workspace/task-scheduler   -> the project the agent will modify
# The agent is given read/write access under /workspace/task-scheduler.
WORKDIR /workspace

# Default command: keep the container alive so the agent shell can attach.
CMD ["/bin/bash"]
