#!/bin/bash
set -eu
docker run --pull never --rm --network none --cap-drop ALL --security-opt no-new-privileges \
    --user "$(id -u):$(id -g)" -v "$HERE:/build" -v "$P:/apps:ro" -v "$LAB_OFFICIAL:/release:ro" \
    -w /build "${LAB_IMAGE:-y2-emulator:322}" bash -ec "$1"
