# Stock DXMT temporal validation Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Decide whether Odyssey can use stock DXMT with a safe native fallback.

**Architecture:** Keep the existing observer and native passes. Compare saved inputs in game-free D3D11 processes before a shadow-only consumer test.

**Tech Stack:** Python, NumPy, D3D11, NGX, MetalFX, CrossOver Preview.

**Spec:** [Replay and migration gates](../../research/2026-12-27-stock-dxmt-temporal.md).

## Global constraints

Use the existing isolated lab. Pause FG3 scheduler development. Keep visible routing disabled until correctness gates pass. Keep private captures, binaries and observer code local. Preserve the private reference and verify rollback after each run.

## Review focus

- Missing or truncated packet must fail the size and continuity checks.
- Loading animation must be distinguished from tracked world motion.
- Handle recreation must be tested separately from a new device.
- A missed clear must never authorize an earlier output.
- A missed composite must preserve the native draw and subsequent history.

## Tasks

- [x] Verify both 24-packet sets and replay manifests. Compare fresh audit output with saved logs and verify the four stock hashes. Commit the recovery report.
- [x] In the lab, compare per-pixel errors against local color gradients, depth edges and motion. Check the peak against the same location in adjacent frames. Identify missing motion coverage before any game launch.
- [x] Trace the pinned NGX dispatch and cache key. Use separate devices for A and B in a new replay executable. Compare five uninterrupted and alternating A frames byte for byte. Test a same-context handoff with and without reset. Commit evidence before proceeding.
- [x] Test current-frame ownership with a separate diagnostic target. Compare full RGBA against native plus HUD for invalid, skipped, missing, duplicate and partial submissions. Require exact recovery on reset.
- [ ] At the live SDR consumer, record t85, t86, RT1/2, draw count and history continuity. Keep the original draw on every failure.
- [ ] Only after the correctness gates pass, compare matched native, stock and private paths. Record copies and conversions individually and use three alternating 30-second pairs. Commit the decision and update the handoff.

## Interrupted capture and motion audit

- [x] Verify the interrupted clone against the stock backups and archive its deployment. Check the Preview Wine refresh separately from DXMT.
- [x] Split the archived pans by signed dominant displacement. Compare decoded motion with camera reprojection at measured depth and at the far plane. Test sign, scale and jitter on identical pixels.
- [x] Collect a bounded 1128×640 gameplay burst with the native draw intact. Check loaded modules, packet lengths, consecutive epochs, signed motion and RT1/2 continuity. Restore the clone and verify hashes before analysis.
- [x] Join live SDR submission to the captured inputs. Check native RT0 against next-frame history and distinguish pre-draw snapshots from written outputs.
- [x] Use the captured HUD in the stock replay. Check protected faults, opaque pixels, reset recovery and scene alignment.
- [x] Exercise the new offscreen routine in the game-free host after the live run stalled before capture.
- [x] Compare the two diagnostic launches with the successful observer and two stock controls.
- [x] Confirm repeatable stock gameplay with a delayed launch request. Test the proxy alone and the known observer. Verify the 24-frame burst and rollback.
- [ ] Run the capture-only diagnostic and verify the actual SDR target format and post-draw history.
- [ ] Test an isolated live NGX shadow on the same immediate context with execution-derived rejection. Keep the original draw and compare full native RGBA on failures.
