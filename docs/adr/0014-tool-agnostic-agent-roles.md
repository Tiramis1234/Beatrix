# ADR-0014: Tool-agnostic agent roles

- **Status:** Accepted
- **Date:** 2026-10-30
- **Issue:** #72

## Context

The team uses different AI tools: Claude Code, OpenCode and Codex. Each supports subagents, but in its own format and directory (`.claude/agents/*.md`, `.opencode/agents/*.md`, `.codex/agents/*.toml`). We want the same split of work in every tool: one agent clarifies the issue and plans, one implements test-first, one independently checks the Definition of Done. Keeping three copies of each role in sync by hand would drift quickly.

## Decision

- We define three roles once, in `docs/agents/`: PM (read-only; audits the issue, collects questions, drafts the plan), Programmer (implements the approved plan with TDD; no push or PR) and Quality gate (read-only; returns PASS or FAIL against the Definition of Done).
- Each tool gets a thin wrapper per role that holds only tool-specific settings (name, description, permissions) and tells the agent to follow the role file.
- Write access is limited in the wrapper where the tool allows it: tool lists in Claude Code, `permission` rules in OpenCode. Codex inherits sandbox and approval settings from the parent session, so there the limits are instructions only.
- AGENTS.md links to `docs/agents/` so any agent, including tools without wrappers, can use the roles by reading the file.

## Alternatives Considered

- **Full role text in every wrapper** — works even if an agent skips reading the linked file, but three copies per role drift apart.
- **Claude Code only** — half the team uses other tools and would follow a different process.
- **Generating wrappers with a script** — extra tooling for six small files; revisit if more tools or roles are added.

## Consequences

- A role changes in one place; wrappers only change when a tool's format changes.
- Wrappers depend on the agent actually reading the role file; if a tool turns out to skip it, the role text has to be inlined for that tool.
- Tool formats are young and change often; wrappers may need updates when OpenCode or Codex change their agent config.
- Codex agents cannot be made read-only per agent; a careless prompt can still let PM or Quality gate edit files there.
