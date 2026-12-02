# Claude Code session transcripts

Published at the owner's request with the source (decision `Docs/Decisions/0003-github-public-sync.md`).

- Each `.jsonl` file is one Claude Code session for this project. It has one JSON event per line: user prompts, assistant replies, tool calls and tool results.
- A session larger than 40 MB is split into numbered parts (`<session>.part001.jsonl`, `.part002.jsonl`, ...) at line boundaries, because GitHub refuses files over 100 MB. Read the parts in order.
- The files are refreshed by `Tools/Sync/export_claude_sessions.py` on every sync (daily, on each prompt, and after each milestone).
- **Redacted before publishing:** e-mail addresses (except GitHub and Anthropic no-reply addresses), GitHub/AWS tokens, Unreal AndroidFileServer security tokens and private-key blocks.
- Transcripts may quote design documents, logs and file contents from the repository at the time of the session.
