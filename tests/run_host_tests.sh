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

cc -std=c99 -g -fsanitize=address,undefined -Iinclude tests/http_body_test.c src/download/http_body.c -o "$tmp/body"
"$tmp/body"
cc -std=c99 -g -fsanitize=address,undefined -Iinclude tests/transfer_url_test.c src/download/transfer_url.c src/download/http.c src/download/profile.c -o "$tmp/provider"
"$tmp/provider"

cc -std=c99 -g -fsanitize=address,undefined -Isrc/download tests/data_publish_test.c src/download/data_publish.c -o "$tmp/publish"
"$tmp/publish"

c++ -std=c++17 -g -fsanitize=address,undefined tests/data_merge_test.cpp -o "$tmp/merge"
"$tmp/merge"

c++ -std=c++11 -g -fsanitize=address,undefined -Itests/busy_mock tests/busy_ui_test.cpp src/install/native_ui.cpp -o "$tmp/busy"
"$tmp/busy"

cc -std=c99 -g -fsanitize=address,undefined -Isrc/core tests/cards_test.c src/core/livearea_cards.c -o "$tmp/cards"
"$tmp/cards"

cc -std=c99 -g -fsanitize=address,undefined -DFM_SHARED_DATA_SERVICE -Itests/card_mock -Isrc/core tests/activity_test.c src/core/livearea_cards.c -o "$tmp/activity"
"$tmp/activity"

cc -std=c99 -g -fsanitize=address,undefined -Iinclude -Itests tests/protocol_touch_test.c src/download/data_job.c -o "$tmp/vpk-protocol"
"$tmp/vpk-protocol"
c++ -std=c++17 -g -fsanitize=address,undefined -Iinclude tests/file_delivery_test.cpp -o "$tmp/vpk-file"
"$tmp/vpk-file"

cc -std=c99 -Iinclude tests/beta_transfer.c -o "$tmp/beta-transfer"
"$tmp/beta-transfer"

# Shared client-side config compatibility guard; no console files are accessed.
cc -std=c99 -g -fsanitize=address,undefined -Iinclude -Iclient -c client/vdb_guard.c -o "$tmp/vdb.o"
cc -std=c99 -g -fsanitize=address,undefined -Iclient -c client/compat/tai_document.c -o "$tmp/tai-document.o"
c++ -std=c++17 -g -fsanitize=address,undefined -Iinclude -Iclient tests/vdb_guard.cpp "$tmp/vdb.o" "$tmp/tai-document.o" -o "$tmp/vdb"
"$tmp/vdb"
