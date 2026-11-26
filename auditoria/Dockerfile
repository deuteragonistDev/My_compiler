FROM ubuntu:24.04
RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential nasm coreutils python3 ca-certificates \
    && rm -rf /var/lib/apt/lists/* \
    && useradd --create-home --uid 10001 auditor \
    && mkdir -p /tmp/audit && chown auditor:auditor /tmp/audit
USER auditor
WORKDIR /tmp/audit
