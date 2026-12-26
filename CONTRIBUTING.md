# Contributing to RadishOS

## Project status

RadishOS is experimental and under active development. The current milestone is M1. The freestanding canary is a T1/T2 build-pipeline artifact, separate from the Limine higher-half kernel and its BIOS/UEFI boot tests.

Before proposing changes:
1. Read `AGENTS.md` and the relevant specifications under `docs/spec/`.
2. Read `docs/adr/README.md` and any relevant ADR.
3. Check the current milestone and open work.
4. Keep changes scoped, reproducible, and documented.

## Branch and pull request policy

- `main` is protected. Changes must be proposed through a pull request.
- Do not force-push or delete protected branches.
- Keep pull requests focused and describe motivation, scope, risks, tests, and known limitations.
- Resolve review conversations before merging.
- Preserve linear history; use squash or rebase merging.
- Do not mark a test as passing unless its command, environment, exit code, and relevant output are recorded.

The current GitHub ruleset requires a pull request, linear history, and resolved review conversations. It blocks branch deletion and non-fast-forward updates. It currently requires **zero approving reviews** and has no required status checks. These settings are recorded as observed configuration, not as a claim that review approval is technically enforced.

## Three review outcomes

The project uses the three review outcomes approved by the project founder and formalized in ADR 0015:

- **Approve:** the change is acceptable within the reviewed scope.
- **Request changes:** actionable corrections are required before integration.
- **Comment:** observations or questions that do not by themselves constitute approval or a blocking request.

A review must distinguish blocking findings from suggestions. Approval does not waive tests, security requirements, or milestone acceptance criteria. A comment is not an approval.

## Required pull request content

Every non-trivial pull request should include:
- purpose and scope;
- linked issue/task or rationale for standalone work;
- files and architectural areas affected;
- ADRs created or changed;
- commands executed and exact results;
- tests not run and why;
- compatibility, security, and rollback considerations.

## Changes to architecture

Do not turn an agent recommendation, review consensus, or implementation convenience into an approved architectural decision. Record proposals as Proposed and request founder approval where required. Existing founder-approved decisions must retain their exact scope.

## Generated files and dependencies

Do not commit build output, generated images, local logs, or machine-specific files unless a tracked specification explicitly requires them. New third-party code or tools must be documented in `THIRD_PARTY.md`.

## Current limitations

Original RadishOS contributions are distributed under BSD-2-Clause as stated in `LICENSE` and ADR 0016. Contributors must ensure they have the right to submit their contributions under that license. Third-party materials retain their own licenses and must be documented in `THIRD_PARTY.md`.
