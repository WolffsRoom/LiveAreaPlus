#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
cc -std=c99 -Wall -Wextra -Iinclude -Isrc tests/resident_contract.c src/download/data_job.c -o "$tmp/data"
"$tmp/data"
cc -std=c99 -Wall -Wextra -Iinclude -Isrc tests/service_contract.c src/core/local_install.c -o "$tmp/service"
"$tmp/service"
cc -std=c99 -Wall -Wextra -Iinclude -Itests/mock_vita tests/loader_mock.c client/service_client.c -o "$tmp/loader"
"$tmp/loader"

cc -std=c99 -Wall -Wextra -Iinclude tests/media_http_contract.c src/download/media_http.c src/download/media_job.c src/download/http.c src/download/profile.c -o "$tmp/media"
"$tmp/media"
