# Conventions

## Principles

- Do not overengineer. Choose the simplest complete solution.
- Implement only what the current requirements justify.
- Complete every feature end to end, including integration,
  error handling, tests and relevant documentation.
- No placeholders, incomplete paths, fake implementations or
  promises of future functionality.
- Do not leave required work behind TODOs or follow-up tasks.
- Report blockers and incomplete work honestly.
- Keep code, documentation and communication simple and direct.

## Code

- Follow existing xv6 patterns and formatting.
- Prefer descriptive names and symbolic constants.
- Keep functions focused and changes small.
- Comment non-obvious decisions and invariants.
- Validate inputs and handle errors explicitly.
- Respect memory boundaries, ownership and locking rules.
- Avoid unnecessary dependencies and unrelated refactoring.

## Compatibility

- Work only on Module 17.
- Use the instructor-approved xv6 revision.
- Preserve existing behavior and public interfaces.
- Keep the module independent of other groups' implementations.
- Use module-specific names to avoid collisions.
- Keep shared-file edits localized.
- Coordinate syscall numbers and shared definitions when integrating.
- Avoid assumptions about syscall ordering or other modules.
- Preserve changes made by other contributors.

## Git

Use `type(scope): message` for commits, PR titles and merge subjects.

- Use lowercase types and scopes.
- Use the imperative mood.
- Keep subjects concise, preferably within 72 characters.
- Omit trailing punctuation.
- Keep each commit focused on one logical change.

Types: `feat`, `fix`, `test`, `docs`, `refactor`, `perf`,
`style`, `build`, `chore`, `revert`.

Examples:

```text
feat(kernel): track per-process syscall counts
fix(proc): initialize syscall counters
test(sysstat): verify process isolation
docs(readme): document build instructions
chore(repo): initialize project structure
```

## Collaboration

- Branch from an up-to-date `main`.
- Use `type/short-kebab-case-description` for branch names.
- Prefer pull requests for all changes.
- Direct pushes to `main` are allowed only for very small,
  non-conflicting changes.
- Keep PRs focused and complete.
- Explain the change, its purpose and verification.
- By default, open the PR, share its link and stop there.
- Merge only when the user explicitly asks. Once requested, review the
  final diff, verify required checks and merge without asking again.
- Use the PR title as the merge commit subject.
- Never force-push to `main`.

## Verification

- Define observable success criteria before implementation.
- Test normal behavior, boundaries and failures.
- Run relevant regression tests.
- Verify that existing behavior remains intact.
- Record expected and actual results separately.
- State which checks were skipped and why.
- Never claim success without evidence.

## Documentation

- Document implemented behavior and current limitations.
- Update documentation alongside relevant changes.
- Explain important decisions and trade-offs.
- Attribute external sources and AI assistance.
- Record actual contributions.

## Repository hygiene

- Use LF line endings.
- Keep generated artifacts and personal settings out of Git.
- Never commit credentials or private documents.
- Review staged changes before committing.
