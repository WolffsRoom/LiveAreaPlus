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

cc -std=c99 -Wall -Wextra -Isrc/install tests/notification_identity.c -o "$tmp/notice"
"$tmp/notice"

# Execute the production metadata adapter against isolated API/IO mocks.
cc -std=c99 -ffunction-sections -Isrc/core -Ithird_party/miniz -c src/core/background_zip.c -o "$tmp/notice-crc.o"
c++ -std=c++11 -g -fsanitize=address,undefined -ffunction-sections -Wl,--gc-sections -Itests/notice_mock -Isrc -Isrc/install -Iinclude tests/notification_metadata_mock.cpp "$tmp/notice-crc.o" -o "$tmp/notice-metadata"
"$tmp/notice-metadata"

cc -std=c99 -g -fsanitize=address,undefined -Itests/power_mock tests/power_lifecycle.c -o "$tmp/power"
"$tmp/power"

c++ -std=c++11 -g -fsanitize=address,undefined -Itests/progress_mock -Itests/notice_mock -Isrc -Iinclude tests/progress_finish.cpp -o "$tmp/progress"
"$tmp/progress"
