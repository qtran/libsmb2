#!/bin/sh

. ./functions.sh

echo "Pending requests when a context is destroyed"

./smb2-destroy-context-test || failure
success

exit 0
