---
status: testing
phase: 22-retail-admission-and-first-guest-instruction
source: [22-VERIFICATION.md]
started: 2026-12-11T00:00:00Z
updated: 2026-12-11T00:00:00Z
---

## Current Test

number: 1
name: Owner-held retail ROM reaches its first IPL3 instruction
expected: |
  `T64_RETAIL_ROM=<path> sh scripts/check-retail-boot.sh` exits 0 and the
  receipt's compact line contains `"admission":"ok"`, `"retired":true`,
  `"first_tick":1`, and `"entry_pc":2747269184` (0xA4000040).
awaiting: user response

## Tests

### 1. Owner-held retail ROM reaches its first IPL3 instruction
expected: `T64_RETAIL_ROM=<path> sh scripts/check-retail-boot.sh` exits 0 and the receipt's compact line contains `"admission":"ok"`, `"retired":true`, `"first_tick":1`, and `"entry_pc":2747269184` (0xA4000040).
result: [pending]

## Summary

total: 1
passed: 0
issues: 0
pending: 1
skipped: 0
blocked: 0

## Gaps
