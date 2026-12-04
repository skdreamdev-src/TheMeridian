<#
.SYNOPSIS
  Publishes the repository to GitHub (skdreamdev-src/TheMeridian, public): exports the redacted Claude
  session transcripts, verifies nothing sensitive remains, commits pending changes and pushes main
  (Git LFS included). Decision 0003.

.DESCRIPTION
  Runs from three places:
    - the daily Windows scheduled task "TheMeridian GitHub sync" (Reason = daily);
    - the Claude Code UserPromptSubmit hook (Reason = prompt);
    - Claude Code after each verified milestone commit (Reason = milestone).
  Safe to run at any time: one instance at a time, no-op when nothing changed. Uncommitted work is
  committed as "Auto-sync" (it may be work in progress). If the redaction check fails, nothing is
  committed or pushed. Log (UTF-8): Saved\Logs\github_sync.log.

.EXAMPLE
  powershell -NoProfile -ExecutionPolicy Bypass -File Tools\Sync\Sync-GitHub.ps1 -Reason manual
#>
param(
    [string]$Reason = 'manual'
)

$ErrorActionPreference = 'Continue'
$Repo = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$LogDir = Join-Path $Repo 'Saved\Logs'
New-Item -ItemType Directory -Force $LogDir | Out-Null
$Log = Join-Path $LogDir 'github_sync.log'

function Write-SyncLog([string]$Message) {
    $Line = "{0} [{1}] {2}" -f (Get-Date -Format 's'), $Reason, $Message
    Add-Content -Path $Log -Value $Line -Encoding utf8
    Write-Host $Line
}

# Runs a native command, logs its combined output as UTF-8 and returns its exit code.
function Invoke-Logged([string]$Exe, [string[]]$Arguments) {
    $Output = & $Exe @Arguments 2>&1 | ForEach-Object { "$_" }
    $Code = $LASTEXITCODE
    if ($Output) { Add-Content -Path $Log -Value ($Output -join [Environment]::NewLine) -Encoding utf8 }
    return $Code
}

# One sync at a time (hook, schedule and milestone pushes can overlap).
$LockPath = Join-Path $Repo '.git\meridian-sync.lock'
try {
    $Lock = [System.IO.File]::Open($LockPath, 'OpenOrCreate', 'ReadWrite', 'None')
} catch {
    Write-SyncLog 'another sync is running; skipped'
    exit 0
}

try {
    $Exporter = Join-Path $PSScriptRoot 'export_claude_sessions.py'
    if ((Invoke-Logged 'python' @('-I', $Exporter)) -ne 0) { Write-SyncLog 'session export failed; nothing committed or pushed'; exit 1 }
    if ((Invoke-Logged 'python' @('-I', $Exporter, '--verify')) -ne 0) { Write-SyncLog 'REDACTION CHECK FAILED; nothing committed or pushed'; exit 1 }

    Invoke-Logged 'git' @('-C', $Repo, 'add', '-A') | Out-Null
    $Pending = @(git -C $Repo diff --cached --name-only)
    if ($Pending.Count -gt 0) {
        $Message = "Auto-sync {0} ({1})" -f (Get-Date -Format 'yyyy-MM-dd HH:mm'), $Reason
        $Body = 'Automatic publish of the working tree and redacted Claude session transcripts (decision 0003). May include work in progress.'
        if ((Invoke-Logged 'git' @('-C', $Repo, 'commit', '-q', '-m', $Message, '-m', $Body)) -ne 0) { Write-SyncLog 'commit failed'; exit 1 }
        Write-SyncLog ("committed {0} changed path(s)" -f $Pending.Count)
    }

    # Publish only as skdreamdev-src (decision 0003). The token is passed to gh/git through the
    # environment and the repo-local credential helper; it is never written to the log or to disk.
    $Owner = 'skdreamdev-src'
    $RepoName = 'TheMeridian'
    $Token = (& gh auth token -h github.com -u $Owner 2>$null)
    if ($LASTEXITCODE -ne 0 -or -not $Token) {
        Write-SyncLog "GitHub account $Owner is not signed in to the GitHub CLI; committed locally only. Fix once with: gh auth login --hostname github.com --web (sign in as $Owner)"
        exit 1
    }
    $env:GH_TOKEN = $Token
    & gh repo view "$Owner/$RepoName" --json name 2>$null | Out-Null
    if ($LASTEXITCODE -ne 0) {
        $Created = Invoke-Logged 'gh' @('repo', 'create', "$Owner/$RepoName", '--public',
            '--description', 'THE MERIDIAN: EIGHT WORLDS - Unreal Engine 5.8 project, built with Claude Code (sessions in ClaudeSessions/).')
        if ($Created -ne 0) { Write-SyncLog "could not create $Owner/$RepoName"; exit 1 }
        Write-SyncLog "created public repository $Owner/$RepoName"
    }
    $Remote = "https://github.com/$Owner/$RepoName.git"
    if ((git -C $Repo remote) -notcontains 'origin') { git -C $Repo remote add origin $Remote }
    else { git -C $Repo remote set-url origin $Remote }
    # Repo-local credential helper: answers git (and Git LFS) with this account's token only.
    # (Unset, then add: Windows PowerShell drops an empty '' argument, so --replace-all with '' failed and every
    # sync added one more copy of the helper.)
    git -C $Repo config --local --unset-all credential.https://github.com.helper 2>$null
    git -C $Repo config --local --add credential.https://github.com.helper "!f() { test `"`$1`" = get && echo username=$Owner && echo password=`$GH_TOKEN; }; f"

    # Name the commit being pushed, not HEAD afterwards (a commit made during the push would be logged as pushed).
    $Pushing = git -C $Repo rev-parse --short HEAD
    if ((Invoke-Logged 'git' @('-C', $Repo, 'push', '-u', 'origin', "$($Pushing):refs/heads/main")) -ne 0) { Write-SyncLog 'push failed'; exit 1 }
    Write-SyncLog ("pushed main at {0}" -f $Pushing)
    exit 0
} finally {
    $Lock.Close()
}
