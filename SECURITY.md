# Security Policy

## Scope

RadishOS is experimental. Security-sensitive areas include boot handoff, memory management, privilege boundaries, device access, DMA, IPC, capabilities, and build/release tooling.

## Reporting a vulnerability

Do not publish exploit details, proof-of-concept code, or sensitive reproduction steps in a public issue or pull request.

Use GitHub's private vulnerability reporting / Security Advisories for this repository if that feature is enabled. If private reporting is unavailable, do not disclose the issue publicly; request a private contact channel from the repository maintainers.

No dedicated security email address or guaranteed response-time commitment has been established yet. Do not infer one.

## Report contents

Where safe, include:
- affected commit, branch, or release;
- affected component and configuration;
- impact and preconditions;
- minimal reproduction information;
- logs with secrets and personal data removed;
- any known mitigation.

Allow maintainers reasonable time to investigate and coordinate a fix before public disclosure.

## Project security posture

- A passing build is not a security audit.
- The absence of an IOMMU does not provide hardware DMA isolation.
- Do not describe a component as isolated unless the relevant enforcement mechanism is implemented and tested.
- Security claims must identify their threat model, assumptions, and evidence.
