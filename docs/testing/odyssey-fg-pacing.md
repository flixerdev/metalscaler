# Odyssey standalone frame generation · 26 December 2026

The revised host reached Discovery Tour in Attika. The diagnostic run produced **zero generated displays** in 1,201 consecutive warmed submissions. The three timed pairs also produced zero. The live acceptance gates remain open.

The [presentation follow-up](fg-coordinated-presentation.md) joins the rejected submissions to eventual display timestamps and isolates spare contention in a standalone Metal test.

## Configuration and controls

Apple M4, 16 GB, macOS 27.2, archived CrossOver Preview build 20261211, DXMT, Odyssey build 17083392. The isolated prefix used Low AA, 100% pixel density, SDR, VSync and the frame cap disabled. The game window measured 1920 × 1080 on a 144 Hz display with a 3840 × 2160 backing surface. The INI refresh field read 60 Hz. The window check supplied the actual display mode. Ubisoft overlay was disabled through the launcher.

The pinned Wine loader, graphics modules, ReShade proxy and observer were checked against the lab hashes and loaded paths. The submission bridge loaded on the first activation. The off control retains the same host and real-present instrumentation. A separate stock launch without the host remains necessary for native attribution. A marker enables the observer’s stock scene submission. No temporal replacement ran. The host accepted 1920 × 1080 color and required 1608 × 904 depth and motion. The camera stayed fixed while characters and lighting moved.

## Untimed diagnostic

Verbose Wine tracing changes timing. This run is excluded from paired performance comparisons. The selected interval covered submissions 5000–6200 after first activation. All 1,201 real requests returned positive presentation times. There were no reversed callbacks, duplicate callbacks or GPU failures in this interval. Peak pending reservations reached one.

| Outcome | Count |
| --- | ---: |
| Deadline rejected before encoding | 1,104 |
| Reservation busy | 25 |
| No optional drawable | 4 |
| Reset | 7 |
| Encoded and then skipped at completion | 61 |
| Generated requests and displays | 0 |

Eligible submissions totalled 1,194 after excluding resets. The completion log combines late and invalidated pairs. Across the entire launch, 20 real callbacks reported zero time, including the first activation transition. These count as missing displays. The off loading segment and activation transition are excluded from the steady sample. A zero timestamp still delivers a callback. A callback that never arrives remains an open recovery case.

The stop marker produced a drain with one callback and one reservation pending, followed by zero GPU operations, callbacks, reservations and acquisitions. The game process exited after a menu quit. ReShade reported an inconsistent D3D11 device reference count during teardown. The guest exit code was unavailable. The isolated server was stopped separately and the stock DLLs and INI matched the archived hashes.

## Process attribution

Wine process and thread IDs are hexadecimal and specific to this launch. Steam process 0020 launched Odyssey 0580. Ubisoft launcher 05a4 subsequently started Odyssey 090c. On thread 0910 an unhandled write fault occurred at kernelbase.dll + 0x112973 before any FG input. Ubisoft started Odyssey 0924, which reached gameplay. The lightweight timing launch repeated the same fault offset in a separate launch process.

After the game exited, Steam process 0020 thread 0200 reported a write fault at steamclient64.dll + 0x10ef244. The trace then recorded 182 access violations at ntdll.dll + 0xcd5f4, with falling stack pointers. Wine reported a stack overflow at ntdll.dll + 0xb4e58 and failed exception setup at ntdll.dll + 0xdd6dc. The last address differed from the early launch fault by 0x4cad69, matching the archived signature. The two faults belong to different processes. This identifies the owner of the observed shutdown stack. The original trigger, the impact of instrumentation and the ownership of earlier runs remain open.

## Measurement method

Run three alternating 30-second off/on pairs in the same warmed view, with a short settling interval after each toggle. Check the foreground window, display mode and settings before, during and after capture. Retain every attempted trace and its exclusion reason. Match the displayed surface, present request, presented handler and drawable callback by order, identity and clock agreement. Reject missing displays, ambiguous joins and unbracketed interior midpoints. Count real and generated swaps separately. Divide the number of intervals by the elapsed time between the first and last matched displays. Report median and nearest-rank P95 and P99 in milliseconds. Use GPU active interval unions per real display interval and distinguish these from command-buffer elapsed time. Record real and optional acquisition waits separately.

Input latency requires a monotonic input event and an independently identified first visible real response, with marker uncertainty. Hook-to-display time measures only the presentation path.

## Three 30-second pairs

The first off trace reached its recording limit. Stopping the capture wrapper to switch to lightweight timing interrupted trace finalization. Xcode rejected the export with a missing template error. This attempt is excluded. The six subsequent windows use positive drawable presentation timestamps on the host's monotonic clock. They lack an independent surface join. The camera remained fixed in Attika with the eagle idle animation, changing light and passing NPCs. Each window had matching foreground and display checks at the start, midpoint and end. The observer logged each toggle. Eight seconds of settling preceded each window.

| Window | Real displays | Generated | Real FPS | Display intervals P50 / P95 / P99 (ms) | Zero timestamps |
| --- | ---: | ---: | ---: | --- | ---: |
| Off 1 | 1,465 | 0 | 48.84 | 20.43 / 21.92 / 24.60 | 1 |
| On 1 | 1,391 | 0 | 46.34 | 21.47 / 23.19 / 27.83 | 0 |
| Off 2 | 1,462 | 0 | 48.72 | 20.28 / 22.07 / 28.15 | 0 |
| On 2 | 1,389 | 0 | 46.38 | 21.47 / 23.26 / 27.54 | 0 |
| Off 3 | 1,448 | 0 | 48.24 | 20.43 / 22.15 / 26.94 | 0 |
| On 3 | 1,386 | 0 | 46.20 | 21.17 / 23.06 / 27.54 | 1 |

Real and combined intervals coincide because the host requested no generated displays. Pairs 1 and 3 fail display coverage. Pair 2 has complete callback coverage and fails midpoint yield and P95. All three real rates stayed within 10% of control. Real FPS fell by 4.2–5.1%. Across the full timing launch, 28,076 real requests returned 28,076 callbacks, including 44 zero timestamps. There were no reversed or duplicate displays in these windows. Frame counts use presentation time. Submission counts and zero timestamps use hook time, so boundaries can differ by a frame.

| Window | Real drawable wait | Optional wait | GPU command-buffer span | Hook to real display |
| --- | --- | --- | --- | --- |
| Off 1 | 3.83 / 5.91 / 7.26 | — | 1.82 / 2.08 / 11.76 | 45.18 / 47.49 / 50.62 |
| On 1 | 11.23 / 12.68 / 15.63 | 0.04 / 0.07 / 0.34 | 0.77 / 3.68 / 12.73 | 25.65 / 27.56 / 32.42 |
| Off 2 | 3.87 / 5.67 / 6.78 | — | 1.79 / 2.08 / 11.72 | 44.99 / 47.40 / 49.33 |
| On 2 | 11.26 / 12.91 / 15.81 | 0.03 / 0.07 / 0.11 | 0.70 / 11.72 / 12.82 | 26.14 / 29.04 / 48.85 |
| Off 3 | 3.66 / 6.25 / 8.85 | — | 1.82 / 2.16 / 11.86 | 45.11 / 48.70 / 54.71 |
| On 3 | 11.03 / 12.51 / 15.61 | 0.03 / 0.07 / 0.12 | 0.85 / 2.86 / 12.34 | 25.89 / 28.26 / 33.74 |

Values are P50 / P95 / P99 in milliseconds. The GPU span covers the presenting command buffer. Stage-specific GPU cost is unavailable. The real drawable wait increased before the hook, so the shorter hook-to-display interval cannot establish a latency improvement. Input monitoring and event posting were unavailable. There is no synchronized input-to-visible-response sample.

## Why the candidate missed the target

The three on windows contained 4,165 submissions. Eleven resets left 4,154 eligible pairs. The host logged 4,094 deadline rejections, 40 missing optional drawables, nine busy reservations and 11 encoded pairs skipped at completion. Yield was **0 of 4,154** against a 95% target. The peak reservation count was one.

For 4,083 deadline rejections the previous real callback had yet to appear in the log at submission. By completion, 4,093 had a positive previous presentation time. Replaying the midpoint against the recorded completion time leaves only 107 feasible cases even with zero additional interpolation work. This is an optimistic timing bound. The log cannot establish exact lock acquisition order. Moving the decision to completion alone would leave the large majority of pairs late.

The earlier prototype matched 142 real and 139 generated displays in a 4.76-second direct trace during a camera turn. Its 29.79 real FPS and 58.83 combined FPS describe that run. Differences in scene, timing and evidence prevent a performance ranking. The archived trace measured 4.72 ms median interpolation GPU activity per real display interval. The revised candidate failed to reproduce the midpoint yield in this view.

The timing launch reached zero pending work during menu exit after the initial two-second drain check failed. The diagnostic launch also drained and its Steam launch command returned 0. The game disappeared and the Steam launch command returned 1. ReShade again logged a device reference count warning. The lightweight log recorded no stack overflow. Both isolated deployments were restored and verified against stock hashes. Clean shutdown, missing-handler recovery and input latency remain open. Keep Scale70 and combined modes gated.
