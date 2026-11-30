"""Copies this project's Claude Code session transcripts into ClaudeSessions/, with secrets redacted.

The owner asked for the Claude sessions to be published with the source (decision 0003). Before
anything is written into the (public) repository, these are replaced:
  * e-mail addresses, except GitHub no-reply and Anthropic no-reply addresses -> [redacted-email]
  * GitHub tokens (ghp_/gho_/ghu_/ghs_/ghr_/github_pat_) and AWS access key IDs -> [redacted-token]
  * Unreal AndroidFileServer SecurityToken values, and any standalone 32-digit upper-case hex string
    -> [redacted] / [redacted-hex32]
  * PEM private-key blocks -> [redacted-private-key]
  * the signed-in Claude account e-mail and its user name (read at run time from ~/.claude.json),
    plus every literal listed in ~/.meridian-sync/redact-terms.txt (one per line; kept outside the
    repository so the secrets themselves are never published) -> [redacted]

Usage: python -I Tools/Sync/export_claude_sessions.py [--source DIR] [--dest DIR] [--self-test]
"""

from __future__ import annotations

import json
import re
import sys
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parents[2]
DEFAULT_SOURCE = Path.home() / ".claude" / "projects" / (
    "d--Freelancer-com--26-11-3-MyAccountAnalysis-Quarrybuild-com--26-12-1-WORLDSEAM-THE-MERIDIAN-SAGA-For-me-")
DEFAULT_DEST = REPO_ROOT / "ClaudeSessions"

EMAIL_RE = re.compile(r"[A-Za-z0-9._%+-]+@[A-Za-z0-9.-]+\.[A-Za-z]{2,}")
ALLOWED_EMAIL_SUFFIXES = ("@users.noreply.github.com", "noreply@anthropic.com")
TOKEN_RE = re.compile(r"\b(?:gh[pousr]_[A-Za-z0-9]{20,}|github_pat_[A-Za-z0-9_]{20,}|AKIA[0-9A-Z]{16})\b")
AFS_TOKEN_RE = re.compile(r"(SecurityToken=)[0-9A-Fa-f]{16,}")
PRIVATE_KEY_RE = re.compile(r"-----BEGIN [A-Z ]*PRIVATE KEY-----.*?-----END [A-Z ]*PRIVATE KEY-----", re.DOTALL)
HEX32_RE = re.compile(r"(?<![0-9A-Za-z])[0-9A-F]{32}(?![0-9A-Za-z])")
TERMS_FILE = Path.home() / ".meridian-sync" / "redact-terms.txt"
CLAUDE_CONFIG = Path.home() / ".claude.json"


def load_private_terms() -> list[str]:
    """Literal strings to remove: the Claude account e-mail (+ its user name) and the local terms file."""
    terms: list[str] = []
    try:
        account = json.loads(CLAUDE_CONFIG.read_text(encoding="utf-8")).get("oauthAccount") or {}
        email = account.get("emailAddress") or ""
        if email:
            terms.append(email)
            user_name = email.split("@", 1)[0]
            if len(user_name) >= 4:
                terms.append(user_name)
    except (OSError, ValueError):
        pass
    if TERMS_FILE.is_file():
        for line in TERMS_FILE.read_text(encoding="utf-8").splitlines():
            line = line.strip()
            if line and not line.startswith("#"):
                terms.append(line)
    # Longest first so an e-mail is replaced before its user name.
    return sorted(set(terms), key=len, reverse=True)


PRIVATE_TERMS = load_private_terms()


def redact(text: str, private_terms: list[str] | None = None) -> str:
    for term in PRIVATE_TERMS if private_terms is None else private_terms:
        text = re.sub(re.escape(term), "[redacted]", text, flags=re.IGNORECASE)
    text = PRIVATE_KEY_RE.sub("[redacted-private-key]", text)
    text = TOKEN_RE.sub("[redacted-token]", text)
    text = AFS_TOKEN_RE.sub(r"\1[redacted]", text)
    text = HEX32_RE.sub("[redacted-hex32]", text)

    def replace_email(match: re.Match[str]) -> str:
        address = match.group(0)
        return address if address.lower().endswith(ALLOWED_EMAIL_SUFFIXES) else "[redacted-email]"

    return EMAIL_RE.sub(replace_email, text)


def export(source: Path, dest: Path) -> int:
    if not source.is_dir():
        print(f"No session folder at {source}; nothing exported.")
        return 0
    dest.mkdir(parents=True, exist_ok=True)
    count = 0
    for transcript in sorted(source.rglob("*.jsonl")):
        if "memory" in transcript.relative_to(source).parts:
            continue
        relative = transcript.relative_to(source)
        target = dest / relative
        target.parent.mkdir(parents=True, exist_ok=True)
        text = transcript.read_text(encoding="utf-8", errors="replace")
        redacted = redact(text)
        if not target.exists() or target.read_text(encoding="utf-8", errors="replace") != redacted:
            target.write_text(redacted, encoding="utf-8", newline="")
        count += 1
    print(f"Exported {count} session transcript(s) to {dest}")
    return 0


def self_test() -> int:
    sample = ("user mail someone.name@gmail.com, bot noreply@anthropic.com, git 123+me@users.noreply.github.com, "
              "token gho_" + "a" * 36 + " pat github_pat_" + "B" * 30 + " SecurityToken=0123456789ABCDEF0123456789ABCDEF "
              "-----BEGIN RSA PRIVATE KEY-----\nabc\n-----END RSA PRIVATE KEY-----")
    out = redact(sample)
    checks = {
        "email redacted": "someone.name@gmail.com" not in out and "[redacted-email]" in out,
        "anthropic noreply kept": "noreply@anthropic.com" in out,
        "github noreply kept": "123+me@users.noreply.github.com" in out,
        "gh token redacted": "gho_aaaa" not in out,
        "pat redacted": "github_pat_BBBB" not in out,
        "afs token redacted": "0123456789ABCDEF0123456789ABCDEF" not in out and "SecurityToken=[redacted]" in out,
        "private key redacted": "abc" not in out,
    }
    # Private literals: user name alone, any case, and a bare 32-hex value outside SecurityToken=.
    private_out = redact("grep -c \"Jane.Doe42\" file; mail jane.doe42@example.org; id FEDCBA9876543210FEDCBA9876543210 ok",
                         private_terms=["jane.doe42@example.org", "jane.doe42"])
    checks["private user name redacted (case-insensitive)"] = "Jane.Doe42" not in private_out and "jane.doe42" not in private_out
    checks["bare 32-hex redacted"] = "FEDCBA9876543210FEDCBA9876543210" not in private_out
    checks["live private terms loaded"] = len(PRIVATE_TERMS) > 0
    for name, passed in checks.items():
        print(f"{'PASS' if passed else 'FAIL'}: {name}")
    return 0 if all(checks.values()) else 1


def verify(dest: Path) -> int:
    """Fails (exit 1) if any exported transcript still contains a private term, e-mail, token or key."""
    problems = 0
    for transcript in sorted(dest.rglob("*.jsonl")):
        text = transcript.read_text(encoding="utf-8", errors="replace")
        lowered = text.lower()
        found = sum(lowered.count(term.lower()) for term in PRIVATE_TERMS)
        found += sum(1 for match in EMAIL_RE.finditer(text) if not match.group(0).lower().endswith(ALLOWED_EMAIL_SUFFIXES))
        found += len(TOKEN_RE.findall(text)) + len(HEX32_RE.findall(text)) + len(PRIVATE_KEY_RE.findall(text))
        if found:
            print(f"VERIFY FAIL: {transcript.name}: {found} unredacted sensitive match(es)")
            problems += found
    print(f"Verify: {'PASS' if problems == 0 else 'FAIL'}")
    return 0 if problems == 0 else 1


def main(argv: list[str]) -> int:
    if "--self-test" in argv:
        return self_test()
    if "--verify" in argv:
        return verify(Path(argv[argv.index("--dest") + 1]) if "--dest" in argv else DEFAULT_DEST)
    source = Path(argv[argv.index("--source") + 1]) if "--source" in argv else DEFAULT_SOURCE
    dest = Path(argv[argv.index("--dest") + 1]) if "--dest" in argv else DEFAULT_DEST
    return export(source, dest)


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
