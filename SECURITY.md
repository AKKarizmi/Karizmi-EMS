# Security and responsible use

Karizmi EMS is a development preview for authorized educational monitoring. Use an approved lab or classroom, disclose what the teacher can see and control, and obtain the required permission before pairing. Restrict access to trained staff. Use dedicated exam accounts and close unrelated applications. Review local policy for notice, accessibility, handling of student data and retention before deployment.

## Report a security issue privately

1. Use [GitHub private vulnerability reporting](https://github.com/AKKarizmi/Karizmi-EMS/security/advisories/new) if enabled. Otherwise ask the [maintainer](https://github.com/AKKarizmi) for a private channel through a minimal [issue](https://github.com/AKKarizmi/Karizmi-EMS/issues). Leave technical details out of that public request.
2. Include the affected revision and package SHA-256, role, Windows version, impact and minimal steps on disposable test machines. Share only redacted diagnostics. Never attach real student images, device names, addresses, pairing codes, confirmation phrases, licenses, registry exports, private keys or passphrases.
3. Coordinate disclosure after reproduction and remediation. No response deadline or independent security certification is implied. The current development revision is the review target. Support for historical builds is unconfirmed.

## Security boundaries

- Discovery uses IPv4 broadcast and unicast. A device name, address, instance identifier and port can be observed or spoofed. Compare the complete six-word phrase in person on both devices. Reject unexpected prompts even if a name is familiar.
- The eight-digit code supports SRP-6a. The transcript contributes to a TLS 1.3 external PSK. Pairing requires confirmation on both devices. Screen and input use a separate authenticated TLS connection. The custom protocol composition still requires independent review.
- A new or recovered viewer starts in View Only. Teacher must request permission and receive Student's capability acknowledgement. The initial consent covers this capability. There is no additional human prompt on each toggle. The Student tray menu and window show status and offer Disconnect.
- During outages monitoring is unavailable. Same-sign-in recovery authenticates the reserved peer. Closing a viewer or exiting an application does not revoke its stored approval. Use Disconnect or End exam, check both devices, and sign out after the exam. An offline peer may need local revocation. If Windows cannot remove an approval, sign out before reopening.
- The volatile approval store uses the user token's Windows authentication identifier, ACLs and user-scoped DPAPI. The persistent Teacher licensing state is separate. Treat the user account, administrators and endpoint integrity as trusted. A compromised account, machine snapshots and modified executables fall outside these protections.
- Pairing attempts, message sizes and queues have limits. Local traffic can still delay discovery or deny service. The application cannot enforce institutional membership or prevent unauthorized distribution through offline licensing.

## Deployment checklist

Keep both roles at the same reviewed version. Verify hashes against a trusted source and keep the optional service in its administrator-protected installation directory. Limit enrollment and Windows administrator rights. Disable unnecessary services through approved IT procedures. Run the user applications without elevation. Approve the dedicated helper only after checking its executable and prompt.

Use an isolated, managed IPv4 classroom network with peer traffic permitted. Keep Windows Firewall, Defender and managed policy enabled. Never port-forward the classroom ports. Review existing inbound rules. Check for stale rules after crashes, power loss or relocation. Stop monitoring before changing installation paths. Use the packaged service scripts only from a verified package.

Discovery names, retained thumbnails and operational diagnostics may be sensitive. The runtime keeps a bounded recovery trace. Crash dumps, packet captures, screenshots and debug output can contain private data. Collect the minimum necessary with authorization, protect access and erase diagnostics according to institutional retention policy. Keep signing tools separate from customer PCs. Report suspected key compromise privately and replace affected builds and licenses.
