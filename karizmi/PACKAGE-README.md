# Karizmi EMS for Windows x64

This is a development preview for authorized classroom use. Extract the entire role folder. Retain its notices and support files. Update Teacher and Student together, including any installed service copy. A test build with disposable verification keys cannot activate real institutional licenses. Test in an isolated Windows account.

1. Check the package digest against a trusted manifest. Read the security guidance in `SECURITY.md` and [classroom instructions](CLASSROOM.md).
2. Run `KarizmiStudent.exe` on the supervised computer. Read the notice, accept only if authorized and open Student from the tray. Keep `vnchooks.dll` beside it. [Service installation](SERVICE.md) is optional.
3. Run `KarizmiTeacher.exe` on the supervisor's computer. Check [License status](LICENSING.md). Approve **Set up exam connection** on each PC if authorized.
4. Select the discovered device, enter its current code and confirm the same phrase on both screens. Verify View Only and a fresh image. Monitoring is unavailable while a frame is stale.
5. Use **Disconnect** or **End exam** to revoke. Exiting alone preserves same-sign-in recovery eligibility.

Read [technical details](TECHNICAL-SPECIFICATION.md), [third-party notices](THIRD-PARTY-NOTICES.md) and the GPL in `LICENSE`. Obtain the matching source archive and build instructions alongside the binaries. The [project repository](https://github.com/AKKarizmi/Karizmi-EMS) tracks development.
