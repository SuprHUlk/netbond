#!/usr/bin/env bash

scp -r ./src kyojin@192.168.29.59:/home/kyojin/netbond/

REMOTE_USER="kyojin"
REMOTE_HOST="192.168.29.59"
REMOTE_DIR="/home/kyojin/netbond/src"

ssh "$REMOTE_USER@$REMOTE_HOST" "
    cd $REMOTE_DIR &&
    gcc -Wall -Wextra -O2 main.c -o netbond &&
    echo 'Compilation successful!'
"
