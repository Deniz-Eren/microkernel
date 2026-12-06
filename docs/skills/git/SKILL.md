---
name: git
description: >-
  Git conventions for this project, with commit identity, Conventional Commits
  messages, the Assisted-by footer, commit modes, git hooks (pre-commit and
  commit-msg), and branch rules. Use this skill when you install git hooks,
  make commits, write commit messages, tag releases, or manage branches.
---

# Git

## Commit mode

The commit mode is `operations.commit_mode` in `.agent-scaffolding.yml` at the
project root.

- **AUTONOMOUS (`--no-gpg-sign`):** The agent makes commits without a pause. Use
  this mode for usual maintenance and document changes.
- **HITL (default signature):** Write `WAITING FOR GPG SIGNATURE` and wait for
  the human. Use this mode for important changes, access-control changes, and
  releases.

## Identity

Read the identity from `.agent-scaffolding.yml` (`identity.git_author_name`,
`identity.git_author_email`). The value `current_user` sets the identity to the
active user. Get the name and email from the environment git configuration (`git
config user.name`, `git config user.email`). Give these values inline. Do not
start `git config` to change the identity:

```bash
git -c user.name="<name>" -c user.email="<email>" commit -F <message-file>
```

In AUTONOMOUS mode, add `--no-gpg-sign`.

## Message format

Obey [Conventional Commits](references/COMMITS.md):

```
<type>[(scope)][!]: <description>

[body]

Assisted-by: <AgentName>:<Model> [+ <Tool> ...]
```

- Types: `feat`, `fix`, `docs`, `style`, `refactor`, `perf`, `test`, `build`,
  `ci`, `chore`, `revert`, `scaffold`.
- For changes that are not compatible, put `!` after the type, or add a
  `BREAKING CHANGE:` footer.
- `Assisted-by:` is necessary for commits made with AI aid. It gives the names
  of the agent and model **of the active session**. Do not make a copy of the
  footer from previous commits.

Example:

```
feat(parser): support nested tables

Assisted-by: agent-name:model-name
```

## Git hooks

This repository keeps tracked `pre-commit` and `commit-msg` hooks in
`scripts/hooks/`. Start `./scripts/install-git-hooks.sh` one time on each
repository instance. Do a check first to see if the hooks are already installed:

```bash
./scripts/install-git-hooks.sh --check || ./scripts/install-git-hooks.sh
```

The installer links (or copies) each file in `scripts/hooks/` into the local git
hooks directory. It skips hooks that are already installed.

- **`scripts/hooks/pre-commit`:** Starts `formatter-agent.sh`, full-repo
  `check_text.py --root .`, optional `tools/check_ste.py --root .`, staged doc
  hygiene checks (home paths, template markers, backtick links, relative links,
  and state headers), doctree cleanup, and full CTest. When
  `scripts/build-agent.sh` passes with no mid-build changes, it writes a local
  `.git/.build-agent-pass` stamp for that working-tree hash and `HEAD`. The
  `pre-commit` hook skips the duplicate CTest run only when `git write-tree`
  matches the stamp, `HEAD` matches, and the stamp is under two hours old. Set
  `MICROKERNEL_PRECOMMIT_FULL=1` to force CTest in `pre-commit`.
- **`scripts/hooks/commit-msg`:** Does a check of Conventional Commits headers,
  blank-line separation, uppercase `BREAKING CHANGE:` tokens, and the
  `Assisted-by:` footer in the last trailer block. It also checks
  `docs-traceability-setup` 80-column line width and greedy prose packing, no
  absolute home paths, and `BDR_0003` POSIX phrasing rules. For commits with no
  AI help, set `ALLOW_NO_ASSISTED_BY=1`.

Do not use `--no-verify` to bypass the git hooks. If a hook stops with an error,
repair the problem and commit again.

## Workflow

1. Make sure that the git hooks are installed on this repository instance
   (`./scripts/install-git-hooks.sh --check`). If they are not installed, start
   `./scripts/install-git-hooks.sh`.
2. Start `git status`, and put only the files for this change in the git index.
3. Examine the staged diff with `git diff --staged`.
4. Complete the pre-commit checklist in [AGENTS.md](../../../AGENTS.md). For
   state documents, refer to the [state-management
   skill](../state-management/SKILL.md).
5. Write the commit message to a temporary file (for example
   `build/commit-msg.txt`) and pack and validate it with `./scripts/env.sh
   check-commit-msg --fix build/commit-msg.txt`. Repair any format errors before
   you commit so a message error does not repeat the full `pre-commit` run.
   Remove the temporary file after the commit succeeds.
6. Make a commit with the identity command in the Identity section (`-F
   build/commit-msg.txt`). The `pre-commit` and `commit-msg` hooks start
   automatically.
7. Do not push without clear approval from the human.

## Versions and releases

- Obey [Semantic Versioning](references/semver.md). If the project has a build
  configuration, keep the version only there. If the project has no build
  configuration, keep the version in one file (for example `CHANGELOG.md` or a
  `VERSION` file).
- Tag releases as `vX.Y.Z`. Move the content of `## [Unreleased]` in
  [CHANGELOG.md](../../../CHANGELOG.md) into the new version section (refer to
  the [keepachangelog skill](../keepachangelog/SKILL.md)).

## Branches

- Branch protection is on for the default branch (usually `main`). Make your
  changes on topic branches that start from it.
- Squash-merge into the default branch. The squashed message must obey
  Conventional Commits.
