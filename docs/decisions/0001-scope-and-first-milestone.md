# ADR 0001: Audit existing paths before implementing a scaler

- **Status:** Accepted for the research phase
- **Date:** 2026-12-14

## Context

The initial concept was a general-purpose macOS upscaling and frame-generation layer for Windows games. That framing assumed the main missing piece was a spatial scaler and a generic place to attach it.

Prior-art review found that DXMT already documents MetalFX spatial scaling on its D3D10/11 output swapchain. A separate FSR4 Native macOS project documents replacement of a particular D3DMetal temporal-scaler path used by supported DLSS integrations. OptiScaler demonstrates interface substitution where a game already provides a supported upscaler interface. These mechanisms cover different cases and do not establish a common extension point for all games.

## Decision

The first milestone is an evidence-backed audit of the target game/backend path, beginning with DXMT's existing scaling option. No new injector, graphics hook, algorithm, or settings app will be claimed or started until the audit identifies a concrete unmet requirement and a reversible integration seam.

A standalone MetalFX experiment remains an option when it answers a defined question that cannot be answered through the existing DXMT path, such as a resource-format or pass-cost question.

## Consequences

- The project may conclude that the existing backend meets the target need; that is a valid result.
- Product scope may narrow to a compatibility/profile layer or an upstream contribution instead of duplicating a scaler.
- Frame generation remains later research because it requires temporal inputs and presentation scheduling that final-image capture does not provide.
- All findings need pinned software versions and reproducible configuration details.
- The current C++ library remains a scaffold; it does not imply the decision has been technically validated on the target game.

## Revisit when

Revisit this decision after a documented test on the target game identifies a behavior that cannot be obtained through the existing backend configuration, and after the proposed hook's ownership, synchronization, fallback, and restore semantics are understood.
