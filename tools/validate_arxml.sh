#!/usr/bin/env bash
# Validate all ARXML files of the example.
#
#  1. Well-formedness via xmllint (if installed).
#  2. Schema validation, first applicable of:
#     a) AUTOSAR_XSD=/path/to/AUTOSAR_00055.xsd  -> xmllint --schema
#        (the XSD is available from autosar.org and is not redistributed here)
#     b) Python package "autosar-data" (pip install autosar-data) -> strict
#        schema-aware load of all files + reference check.
#        Use PYTHON=/path/to/venv/bin/python to select an interpreter.
#  Exit codes: 0 ok, 1 errors, 77 nothing to validate with (CTest: skipped).
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
PYTHON="${PYTHON:-python3}"
shopt -s nullglob
FILES=("$ROOT"/arxml/*.arxml)
[ ${#FILES[@]} -gt 0 ] || { echo "no ARXML files found"; exit 1; }
checked=0

if command -v xmllint >/dev/null; then
  xmllint --noout "${FILES[@]}"
  echo "well-formed: ${#FILES[@]} files"
  checked=1
fi

if [ -n "${AUTOSAR_XSD:-}" ]; then
  xmllint --noout --schema "$AUTOSAR_XSD" "${FILES[@]}"
  echo "XSD valid against $(basename "$AUTOSAR_XSD")"
  exit 0
fi

if "$PYTHON" -c "import autosar_data" 2>/dev/null; then
  "$PYTHON" - "${FILES[@]}" <<'PY'
import sys
import autosar_data as ad

model = ad.AutosarModel()
for f in sys.argv[1:]:
    _, _ = model.load_file(f, strict=True)  # raises on any schema violation
versions = {str(fl.version) for fl in model.files}
broken = model.check_references()
print("schema valid (autosar-data, strict): %d files, version(s): %s" % (len(sys.argv) - 1, ", ".join(sorted(versions))))
if broken:
    for b in broken:
        print("broken reference:", b.path if hasattr(b, "path") else b)
    sys.exit(1)
print("references: all resolved")
PY
  exit 0
fi

if [ "$checked" -eq 1 ]; then
  echo "NOTE: no schema validation done - set AUTOSAR_XSD or install autosar-data"
  exit 0
fi
echo "SKIP: neither xmllint nor autosar-data available"
exit 77
