"""Checks Docs/ASSET_REGISTER.csv and Docs/AUDIO_REGISTER.csv against the project's licensing rules.

Rules (CLAUDE.md "Asset and licensing rules", decision 0001 C3, Test Plan status meanings):
  * header must match the canonical column list exactly (order included);
  * IDs are present and unique within each register;
  * ValidationStatus is one of NOT_STARTED, IN_PROGRESS, NEEDS_REVIEW, APPROVED, REJECTED;
  * a downloaded entry (SourceFile is not NOT_DOWNLOADED) needs SourceURL, Creator, License,
    CommercialUse, Attribution and a YYYY-MM-DD DownloadDate, plus license evidence in
    Docs/Licenses/ whose file or folder name starts with the entry ID;
  * a SourceFile path inside the repository must exist;
  * APPROVED needs a downloaded entry, license evidence and CommercialUse starting with "Yes";
  * a non-zero Cost needs "OWNER-APPROVED" in Notes (no purchases without owner approval);
  * audio entries that are downloaded need SampleRate, BitDepth and ChannelLayout, and Bus (if set)
    must be one of the game's buses.

Usage:
  python -I Tools/Validation/validate_registers.py            # check the real registers
  python -I Tools/Validation/validate_registers.py --self-test  # prove the rules on built-in samples
Exit code 0 = no errors (warnings are printed but do not fail).
"""

from __future__ import annotations

import csv
import io
import re
import sys
import tempfile
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parents[2]

ASSET_COLUMNS = [
    "AssetID", "AssetName", "World", "Category", "SourceURL", "Creator", "License", "CommercialUse",
    "Attribution", "EngineVersion", "SourceFile", "Modified", "ValidationStatus", "Notes",
    "DownloadDate", "Version", "Cost",
]
AUDIO_COLUMNS = [
    "AudioID", "AssetName", "World", "Category", "SourceURL", "Creator", "License", "CommercialUse",
    "Attribution", "DownloadDate", "SourceFile", "Modified", "ValidationStatus", "Notes",
    "EditHistory", "SampleRate", "BitDepth", "ChannelLayout", "LoudnessTarget", "LoopPoints",
    "AttenuationProfile", "Bus", "Tags", "SubtitleNeeded", "LocalizationStatus", "TestScene",
]
STATUSES = {"NOT_STARTED", "IN_PROGRESS", "NEEDS_REVIEW", "APPROVED", "REJECTED"}
AUDIO_BUSES = {"Master", "Music", "Ambience", "Sfx", "Ui", "Dialogue", "Vehicle", "Creature"}
FREE_COSTS = {"", "0", "0.00", "$0", "free", "Free", "FREE"}
NOT_DOWNLOADED = "NOT_DOWNLOADED"
DATE_RE = re.compile(r"^\d{4}-\d{2}-\d{2}$")


def has_license_evidence(licenses_dir: Path, entry_id: str) -> bool:
    if not licenses_dir.is_dir():
        return False
    return any(child.name.startswith(entry_id) for child in licenses_dir.iterdir())


def check_register(path: Path, columns: list[str], id_column: str, licenses_dir: Path, repo_root: Path,
                   is_audio: bool) -> tuple[list[str], list[str]]:
    errors: list[str] = []
    warnings: list[str] = []
    name = path.name
    if not path.is_file():
        return [f"{name}: file not found"], warnings

    with io.open(path, encoding="utf-8-sig", newline="") as handle:
        reader = csv.DictReader(handle)
        if reader.fieldnames != columns:
            errors.append(f"{name}: header does not match the canonical column list "
                          f"(expected {len(columns)} columns: {','.join(columns)})")
            return errors, warnings
        rows = list(reader)

    seen: set[str] = set()
    for line_number, row in enumerate(rows, start=2):
        entry_id = (row[id_column] or "").strip()
        where = f"{name}:{line_number} [{entry_id or '?'}]"
        if not entry_id:
            errors.append(f"{where}: {id_column} is empty")
            continue
        if entry_id in seen:
            errors.append(f"{where}: duplicate {id_column}")
        seen.add(entry_id)

        status = (row["ValidationStatus"] or "").strip()
        if status not in STATUSES:
            errors.append(f"{where}: ValidationStatus '{status}' is not one of {sorted(STATUSES)}")

        source_file = (row["SourceFile"] or "").strip()
        downloaded = source_file not in ("", NOT_DOWNLOADED)
        evidence = has_license_evidence(licenses_dir, entry_id)

        if downloaded:
            for field in ("SourceURL", "Creator", "License", "CommercialUse", "Attribution", "DownloadDate"):
                if not (row[field] or "").strip():
                    errors.append(f"{where}: downloaded entry needs {field}")
            if row["DownloadDate"] and not DATE_RE.match(row["DownloadDate"].strip()):
                errors.append(f"{where}: DownloadDate '{row['DownloadDate']}' is not YYYY-MM-DD")
            if not evidence:
                errors.append(f"{where}: no license evidence in Docs/Licenses/ starting with '{entry_id}'")
            candidate = (repo_root / source_file).resolve()
            if repo_root in candidate.parents and not candidate.exists():
                errors.append(f"{where}: SourceFile '{source_file}' does not exist in the repository")
            if is_audio:
                for field in ("SampleRate", "BitDepth", "ChannelLayout"):
                    if not (row[field] or "").strip():
                        errors.append(f"{where}: downloaded audio needs {field}")

        if status == "APPROVED":
            if not downloaded:
                errors.append(f"{where}: APPROVED but not downloaded")
            if not evidence:
                errors.append(f"{where}: APPROVED without license evidence")
            if not (row["CommercialUse"] or "").strip().lower().startswith("yes"):
                errors.append(f"{where}: APPROVED but CommercialUse does not start with 'Yes'")

        if not is_audio:
            cost = (row["Cost"] or "").strip()
            if cost not in FREE_COSTS and "OWNER-APPROVED" not in (row["Notes"] or ""):
                errors.append(f"{where}: Cost '{cost}' without OWNER-APPROVED in Notes (no purchases without owner approval)")

        if is_audio:
            bus = (row["Bus"] or "").strip()
            if bus and bus not in AUDIO_BUSES:
                errors.append(f"{where}: Bus '{bus}' is not one of {sorted(AUDIO_BUSES)}")

        if not downloaded and status not in ("NEEDS_REVIEW", "NOT_STARTED", "REJECTED"):
            warnings.append(f"{where}: not downloaded but status is {status}")

    return errors, warnings


def check_all(repo_root: Path) -> tuple[list[str], list[str]]:
    licenses = repo_root / "Docs" / "Licenses"
    errors, warnings = check_register(repo_root / "Docs" / "ASSET_REGISTER.csv", ASSET_COLUMNS, "AssetID",
                                      licenses, repo_root, is_audio=False)
    audio_errors, audio_warnings = check_register(repo_root / "Docs" / "AUDIO_REGISTER.csv", AUDIO_COLUMNS, "AudioID",
                                                  licenses, repo_root, is_audio=True)
    return errors + audio_errors, warnings + audio_warnings


def _write_csv(path: Path, columns: list[str], rows: list[dict[str, str]]) -> None:
    with io.open(path, "w", encoding="utf-8", newline="") as handle:
        writer = csv.DictWriter(handle, fieldnames=columns)
        writer.writeheader()
        for row in rows:
            writer.writerow({column: row.get(column, "") for column in columns})


def self_test() -> int:
    """Builds a temporary repo layout and checks that each rule fires (and that a clean entry passes)."""
    failures: list[str] = []
    with tempfile.TemporaryDirectory() as temp:
        root = Path(temp)
        (root / "Docs" / "Licenses").mkdir(parents=True)
        (root / "Docs" / "Licenses" / "A-GOOD_license.txt").write_text("CC0 evidence", encoding="utf-8")
        (root / "Docs" / "Licenses" / "S-GOOD_license.txt").write_text("CC0 evidence", encoding="utf-8")
        (root / "Content").mkdir()
        (root / "Content" / "rock.fbx").write_text("x", encoding="utf-8")

        good = {"AssetName": "Rock", "World": "W01", "Category": "Prop", "SourceURL": "https://example.org/rock",
                "Creator": "Someone", "License": "CC0 1.0", "CommercialUse": "Yes (CC0)", "Attribution": "No",
                "SourceFile": "Content/rock.fbx", "ValidationStatus": "APPROVED", "DownloadDate": "2026-11-30",
                "Cost": "0"}
        assets = [
            dict(good, AssetID="A-GOOD"),
            dict(good, AssetID="A-NOEVIDENCE"),                                   # missing license evidence
            dict(good, AssetID="A-GOOD"),                                         # duplicate ID
            dict(good, AssetID="A-PAID", Cost="19.99"),                           # cost without approval
            dict(good, AssetID="A-BADSTATUS", ValidationStatus="DONE"),           # unknown status
            dict(good, AssetID="A-MISSINGFILE", SourceFile="Content/none.fbx"),   # file not in repo
            dict(AssetID="A-LEAD", SourceFile=NOT_DOWNLOADED, ValidationStatus="NEEDS_REVIEW", Cost=""),  # fine
        ]
        audio_good = {"AssetName": "Wind", "World": "W01", "Category": "Ambience", "SourceURL": "https://example.org/wind",
                      "Creator": "Someone", "License": "CC0 1.0", "CommercialUse": "Yes", "Attribution": "No",
                      "DownloadDate": "2026-11-30", "SourceFile": "Content/rock.fbx", "ValidationStatus": "NEEDS_REVIEW",
                      "SampleRate": "48000", "BitDepth": "24", "ChannelLayout": "Stereo", "Bus": "Ambience"}
        audio = [
            dict(audio_good, AudioID="S-GOOD"),
            dict(audio_good, AudioID="S-GOOD2", Bus="Loud"),                      # unknown bus (+ no evidence)
        ]
        _write_csv(root / "Docs" / "ASSET_REGISTER.csv", ASSET_COLUMNS, assets)
        _write_csv(root / "Docs" / "AUDIO_REGISTER.csv", AUDIO_COLUMNS, audio)

        errors, _ = check_all(root)
        joined = "\n".join(errors)
        expectations = {
            "missing evidence": "[A-NOEVIDENCE]: no license evidence",
            "duplicate id": "[A-GOOD]: duplicate AssetID",
            "unapproved cost": "[A-PAID]: Cost '19.99'",
            "bad status": "[A-BADSTATUS]: ValidationStatus 'DONE'",
            "missing source file": "[A-MISSINGFILE]: SourceFile 'Content/none.fbx' does not exist",
            "bad bus": "[S-GOOD2]: Bus 'Loud'",
        }
        for label, needle in expectations.items():
            if needle not in joined:
                failures.append(f"rule did not fire: {label} ({needle})")
        for clean in ("[A-LEAD]", "[S-GOOD]:"):
            if clean in joined:
                failures.append(f"clean entry reported: {clean}")
        first_good = [error for error in errors if error.split(" ", 1)[0].endswith(":2") and "[A-GOOD]" in error]
        if first_good:
            failures.append(f"clean entry reported: {first_good}")

        bad_header = root / "Docs" / "ASSET_REGISTER.csv"
        _write_csv(bad_header, ASSET_COLUMNS[:-1], [])
        header_errors, _ = check_all(root)
        if not any("header does not match" in error for error in header_errors):
            failures.append("rule did not fire: header mismatch")

    for failure in failures:
        print(f"SELF-TEST FAIL: {failure}")
    print(f"Self-test: {'PASS' if not failures else 'FAIL'} ({len(failures)} failure(s))")
    return 0 if not failures else 1


def main(argv: list[str]) -> int:
    if "--self-test" in argv:
        return self_test()
    errors, warnings = check_all(REPO_ROOT)
    for warning in warnings:
        print(f"WARNING: {warning}")
    for error in errors:
        print(f"ERROR: {error}")
    print(f"Registers: {len(errors)} error(s), {len(warnings)} warning(s)")
    return 0 if not errors else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
