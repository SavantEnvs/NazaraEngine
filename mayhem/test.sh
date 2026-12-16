#!/usr/bin/env bash
# mayhem/test.sh — runs the tests mayhem/build.sh built, and emits one CTRF report:
#  1) upstream's Catch2 UnitTests (tests/UnitTests, what upstream CI runs with `xmake test`), built by
#     build.sh into build/unittests: 75 TEST_CASE/SCENARIOs over Core, Math, Network, Audio, Physics2D
#     and TextRenderer, run from there so they find the pinned assets (../../assets/unittests) and the
#     UnitTests_sub* helper programs.
#     Excluded, with reason: the "WebService" scenario (tag [WebService]; it sends HTTPS requests to
#     test.digitalpulse.software through a dynamically loaded libcurl, and the test environment is
#     offline), and the "IpAddress" scenario (tag [IPADDRESS]; its "We resolve Cloudflare DNS" section
#     resolves one.one.one.one through real DNS, and Catch2 cannot exclude a single section; the selftest
#     below still checks IP parsing). Both are counted as skipped.
#  2) our extra known-answer selftest (build/nazara_selftest): IP parsing, Unicode StringExt helpers,
#     PNG decoding, OBJ mesh loading and WAV decoding against expected values.
set -uo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${SRC:=/mayhem}"
cd "$SRC"

emit_ctrf() {
  local tool="$1" passed="$2" failed="$3" skipped="${4:-0}" pending="${5:-0}" other="${6:-0}"
  local tests=$(( passed + failed + skipped + pending + other ))
  cat > "${CTRF_REPORT:-$SRC/ctrf-report.json}" <<JSON
{
  "results": {
    "tool": { "name": "$tool" },
    "summary": {
      "tests": $tests,
      "passed": $passed,
      "failed": $failed,
      "pending": $pending,
      "skipped": $skipped,
      "other": $other
    }
  }
}
JSON
  printf 'CTRF {"results":{"tool":{"name":"%s"},"summary":{"tests":%d,"passed":%d,"failed":%d,"pending":%d,"skipped":%d,"other":%d}}}\n' \
    "$tool" "$tests" "$passed" "$failed" "$pending" "$skipped" "$other"
  [ "$failed" -eq 0 ]
}

TOOL=catch2+nazara-selftest
# Upstream's TEST_CASE/SCENARIO count (75) minus the two excluded below.
UT_EXPECTED=73
UT_EXCLUDED=("[WebService]" "[IPADDRESS]")
ST_EXPECTED=17
passed=0; failed=0; skipped=${#UT_EXCLUDED[@]}

# 1) Catch2 UnitTests, XML reporter: one <TestCase> per TEST_CASE/SCENARIO with its <OverallResult>.
rundir="$SRC/build/unittests"
ut="$rundir/UnitTests"
if [ ! -x "$ut" ]; then
  echo "missing $ut — run mayhem/build.sh first" >&2
  failed=$(( failed + UT_EXPECTED ))
else
  xml=$(mktemp "${TMPDIR:-/tmp}/catch2.XXXXXX.xml")
  spec=(); for t in "${UT_EXCLUDED[@]}"; do spec+=("~$t"); done
  (cd "$rundir" && ./UnitTests "${spec[@]}" --reporter console --reporter "xml::out=$xml"); rc=$?
  read -r p f s < <(python3 -I - "$xml" <<'PY'
import sys, xml.etree.ElementTree as ET
p = f = s = 0
try:
    root = ET.parse(sys.argv[1]).getroot()
except Exception:
    root = None
for tc in ([] if root is None else root.iter("TestCase")):
    r = tc.find("OverallResult")
    if r is None or r.get("success") != "true":
        f += 1
    elif int(r.get("skips", "0") or 0) > 0:
        s += 1
    else:
        p += 1
print(p, f, s)
PY
)
  rm -f "$xml"
  echo "UnitTests: passed=$p failed=$f skipped=$s (exit $rc)"
  # Cases that never reported (crash, early exit, no-op binary) count as failures.
  missing=$(( UT_EXPECTED - p - f - s ))
  [ "$missing" -le 0 ] || f=$(( f + missing ))
  [ "$rc" -eq 0 ] || [ "$f" -gt 0 ] || f=1
  passed=$(( passed + p )); failed=$(( failed + f )); skipped=$(( skipped + s ))
fi

# 2) Known-answer selftest.
runner="$SRC/build/nazara_selftest"
if [ ! -x "$runner" ]; then
  echo "missing $runner — run mayhem/build.sh first" >&2
  failed=$(( failed + ST_EXPECTED ))
else
  out=$("$runner" "$SRC/mayhem/testdata" 2>&1); rc=$?
  echo "$out"
  p=$(grep -c '^PASS ' <<<"$out"); f=$(grep -c '^FAIL ' <<<"$out")
  missing=$(( ST_EXPECTED - p - f ))
  [ "$missing" -le 0 ] || f=$(( f + missing ))
  [ "$rc" -eq 0 ] || [ "$f" -gt 0 ] || f=1
  passed=$(( passed + p )); failed=$(( failed + f ))
fi

emit_ctrf "$TOOL" "$passed" "$failed" "$skipped"
