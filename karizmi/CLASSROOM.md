# Running a classroom exam

## Before the exam

Use approved Windows 10 or 11 x64 machines on one IPv4 classroom LAN. Keep the complete role folders on disk and update any installed Student service copy. Check system clocks, Windows account, institutional permissions and Teacher license status. Use a short rehearsal before admitting students. Keep other personal applications closed.

1. Start Student. The local user reads and accepts the notice. Open Student from the tray to see its status and current eight-digit code. Unused codes expire after five minutes.
2. Start Teacher and use **Set up exam connection** on both computers. Review the UAC prompts. **Rule configured** means Windows reported the intended rules. **Connection tested** follows authenticated communication.
3. Use **Scan now** or wait for the next five-second scan. Discovered computer names remain unverified. Select the correct device, enter all eight digits including leading zeros and choose **Pair selected**.
4. Compare all six words on the intended PCs and confirm on both before the deadline. Decline on any mismatch. A name alone is insufficient. Repeated wrong codes trigger a cooldown.
5. Check that the tile shows a fresh image and **View only**. Repeat for up to ten seats. The device list and the reserved student tiles have different lifetimes.

## During the exam

Double-click a tile for the detailed viewer. Right-click for full screen, session details, control, recovery or Disconnect. **Ctrl+Alt+F12** toggles viewer full screen. **Ctrl+Shift+F12** requests or releases control for the focused viewer. Check the correct student before acting. Only one student can be controlled at a time. Wait for **CONTROL ON**. If permission is unavailable, respect Student restrictions.

Closing the detailed viewer returns to the grid and releases control. Closing either main window keeps it in the tray. Student can check monitoring status, open the window, disconnect or exit. A hidden viewer can still receive thumbnails.

## Interrupted connections

A **STALE** image is historical. Monitoring is interrupted. Recovery can continue for the exam while a valid reservation exists. It returns to View Only. **Reconnect now** schedules an earlier retry or restarts a stuck connected transport. It cannot restore a revoked approval.

| Symptom or stage | Action |
| --- | --- |
| No discovery replies | Check both setups, protocol versions, active IPv4 addresses and peer isolation on the access point. Wait for adapter configuration, then scan again. |
| R011 or R105 | Check local setup, helper and firewall policy. If an adapter has just changed, wait for a usable address. |
| R020 or R021 | Wait for the reserved instance on the current LAN. A previously saved address may have become unreachable. |
| R030 through R040 | Teacher is connecting and checking the saved authorization. A matching discovery label cannot authenticate the peer. |
| R050 through R090 | Access, encrypted screen transport and approval rotation are being prepared. Verify a new frame before relying on the tile. |
| R100, R101, R103 or R110 | Inspect redacted recovery stages on both computers. R103 alone cannot identify which side lost an approval. Repeated retries have a ten-second maximum backoff. |
| Student shows a fresh code while Teacher retries | Check for a new Windows sign-in or lost approval. Disconnect the obsolete tile. If necessary release the other reservation locally, select the current Student and complete new mutual confirmation. |

Do not share codes, registration data, screenshots or unredacted logs in public issues. Network switching and repeated reconnects still require physical classroom acceptance.

## End the exam

Choose **Disconnect** for one device or **End exam** for all Teacher reservations. Verify both sides. An unreachable device may retain a reservation until locally disconnected or signed out. Use **Remove access** on Student to close its temporary access and disconnect. Explicit **Exit** stops monitoring and requests cleanup while keeping valid approvals within this Windows sign-in. A new exam after relaunch requires a valid entitlement. Sign out on shared PCs.
