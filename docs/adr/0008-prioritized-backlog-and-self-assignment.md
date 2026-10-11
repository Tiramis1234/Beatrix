# ADR-0008: Prioritized backlog and self-assignment

- **Status:** Accepted
- **Date:** 2026-10-11
- **Issue:** #15

## Context

The course runs the project in Scrum: the backlog is ranked into must / should / could, every task is estimated with Planning Poker (1, 2, 3, 5, 8, 13, 20, 40, 100) to compute Velocity, and has a time estimate with a rationale. Until now issues carried none of this, and only the owner assigned work, so contributors waited for assignments instead of pulling the most important task.

## Decision

- Every issue template starts with required **Priority** (`Must`, `Should`, `Could`), **Size** (Planning Poker), **Estimate** (hours), and **Estimate rationale** fields.
- The project board has matching **Priority**, **Size**, and **Estimate** fields. Velocity of a sprint is the sum of **Size** of the issues that reached **Done** in it.
- Contributors finish the issues assigned to them, then self-assign the unassigned **Todo** issue with the highest priority (ties: higher in the Todo column). This changes the assignment rule of [ADR-0005](0005-roles-and-pre-push-checks.md); the rest of ADR-0005 still applies, and the owner still creates issues.

## Alternatives Considered

- **Owner assigns everything** — keeps the owner as a bottleneck and does not match the pull-based Scrum flow the course expects.
- **Numeric priority (P0–P3)** — does not map to the must / should / could categories the course uses.
- **Fields only on the board** — invisible when reading the issue; the issue body is what agents and contributors read first.

## Consequences

- Velocity can be read straight from the board.
- The owner must fill in the fields in both the issue and the board; they can drift if only one is updated.
- Two contributors may try to take the same issue at once; whoever assigns first keeps it.
