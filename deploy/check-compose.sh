#!/bin/sh
set -eu
docker compose up -d --build --wait
curl --fail --retry 20 --retry-all-errors --retry-delay 2 http://127.0.0.1:6080/vnc.html >/dev/null
docker compose exec -T storage python - <<'PY'
import urllib.request as http
from urllib.error import HTTPError

url = "http://localhost:8080/profile"
with http.urlopen(url) as initial:
    revision = initial.headers["ETag"]
sample = b'[{"id":7,"chain":"INPUT","protocol":"TCP","destinationPort":443,"action":"ACCEPT"}]'
request = http.Request(url, sample, {"If-Match": revision}, method="PUT")
with http.urlopen(request) as saved:
    assert saved.status == 200
try:
    http.urlopen(request)
except HTTPError as error:
    assert error.code == 412
else:
    raise AssertionError("stale write accepted")
PY
docker compose restart storage
docker compose exec -T storage python - <<'PY'
import json
import time
import urllib.request
for attempt in range(20):
    try:
        with urllib.request.urlopen("http://localhost:8080/profile") as response:
            assert json.load(response)[0]["id"] == 7
        break
    except OSError:
        if attempt == 19:
            raise
        time.sleep(1)
PY
