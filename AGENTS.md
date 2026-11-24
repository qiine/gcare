## Development Rules
Write idiomatic, maintainable code
Follow KISS, DRY, SSOT, principles
Codebase style wins if exists
Prefer standard library features and language-native constructs
Fewer, carefully chosen dependencies
Naming: snake_case; short names; avoid one letter
Prefer 4 spaces over tabs
Comments: complex logic only
Human readability remain important
Testing: 
(pipeline: spec/failures → code → E2E → artifact):
- Never write unit tests after code: post-hoc = confirmatory, encodes what code does, not what it should do
- E2E is primary mechanism for complex features; derive cases from failure-mode list, not implementation
- At end of E2E, produce verifiable, repeatable artifact: seed RNGs, record inputs, hash outputs
- Isolation testing: FIRST list all failure modes, THEN write code
- Tautological tests harmful: expected values mirroring implementation verify the compiler, not code
- Change-detector tests harmful: assert observable behavior; pin internals only when they are the contract (wire formats, schemas)
- No regression tests without genuine behavior-testing gap; exception: rare-but-severe bugs or expensive repro

## Git
Multiple pi sessions may be running in this cwd at the same time, each modifying different files. Git operations that touch unstaged, staged, or untracked files outside your own changes will stomp on other sessions' work. Follow these rules:
Committing:
    Only commit files YOU changed in THIS session.
    Stage explicit paths (git add <path1> <path2>); never git add -A / git add ..
    Before committing, run git status and verify you are only staging your files.
    packages/ai/src/models.generated.ts may always be included alongside your files.
    Message format: {feat,fix,docs}[(ai,tui,agent,coding-agent)]: <commit message> (optionally multiple lines). Message is informative and concise.

Never run (destroys other agents' work or bypasses checks):
    git reset --hard, git checkout ., git clean -fd, git stash, git add -A, git add ., git commit --no-verify.

If rebase conflicts occur:
    Resolve conflicts only in files you modified.
    If a conflict is in a file you did not modify, abort and ask the user.
    Never force push.

