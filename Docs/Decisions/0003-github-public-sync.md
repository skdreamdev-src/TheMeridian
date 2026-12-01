# 0003 — Public GitHub repository with daily sync

- **Date:** 2026-11-30
- **Owner instruction:** "push all source files to the GitHub (skdreamdev-src) (logged in VS Code) as public including Claude Session everyday whenever I give you any prompt or command or although I don't give you any command once this session is active".
- **Replaces:** decision 0001 D5 (local Git only).

## What was set up
| Item | Value |
|---|---|
| Remote | `https://github.com/skdreamdev-src/TheMeridian` (public), `origin`, branch `main`, Git LFS for binaries |
| Credentials | GitHub CLI login for `skdreamdev-src`. The repo-local Git credential helper asks `gh` for that account's token, so the owner's other GitHub accounts and global Git settings are untouched. |
| Sync script | `Tools/Sync/Sync-GitHub.ps1`: export redacted session transcripts → commit pending changes as "Auto-sync" → push. One instance at a time; no-op when nothing changed; log in `Saved/Logs/github_sync.log` |
| When it runs | (1) daily Windows scheduled task "TheMeridian GitHub sync", which runs once missed if the PC was off; (2) Claude Code `UserPromptSubmit` hook, i.e. every prompt in this project; (3) Claude Code after each verified milestone commit |
| Session transcripts | `ClaudeSessions/*.jsonl`, exported by `Tools/Sync/export_claude_sessions.py` with e-mails, tokens and private keys redacted (self-test: `--self-test`) |

## Consequences the owner accepted by asking for a public repository
- The complete design package (`ProjectBrief/`, including the story bible and concept images) and all session transcripts are publicly readable.
- Auto-sync commits can contain work in progress (the build may not pass at that commit). Milestone commits are the verified ones, and their messages state the test results.
- **Commit author (the owner's choice, 2026-12-01):** every commit is signed as `skdreamdev-src` with its GitHub no-reply address, set in this repository's own Git config. The 51 commits made before the first push were re-signed the same way, with file contents and dates unchanged, before anything was published. The old history stays on the local branch `backup/before-author-rewrite-2026-12-01`, which the sync never pushes (it pushes only `main`).

## Clean-up done before the first public push
- The Android file-server plugin is disabled in `Meridian.uproject` (Windows-only project), and its editor-generated `SecurityToken` was removed from `Config/DefaultEngine.ini`. The old token remains in the first commit's history. It only authorises connections to an Android development file server, which this project never builds.

## How to stop or change it
- Daily task: `Unregister-ScheduledTask -TaskName "TheMeridian GitHub sync" -Confirm:$false`
- Prompt hook: remove the `UserPromptSubmit` entry from `.claude/settings.local.json` in the Claude Code working folder.
- Make the repository private: GitHub → repository Settings → Danger Zone → Change visibility.
