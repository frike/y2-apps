#!/bin/bash
set -eu
bash local.sh 'python3 -u image.py >image.log 2>&1 || { tail -14 image.log | cut -c1-240; exit 1; }; tail -8 image.log'
