# Offline Teacher licensing

## On the Teacher PC

Select the license or trial status in the top right of the classroom. The dialog refreshes its countdown about once per second. It shows the installation ID, publisher verification key IDs when configured, and signed organization, license type and validity dates where applicable. All deadlines are UTC.

1. Select **Export activation request**. The `.kreq` contains a format identifier and a random installation ID. Send that file privately to the authorized issuer.
2. Receive a signed `.klic` for that installation. Use **Import signed license** and check the organization, license kind and actual deadline.
3. To renew, use the same installation ID and a later issuance timestamp. An accepted import replaces the current license immediately, including when the new license starts in the future or has a shorter duration. Test on a separate Windows account to protect an existing activation.

| Entitlement | New exam or new Student |
| --- | --- |
| Trial | Allowed for 72 hours from first initialization. No trial grace. |
| Standard license | Allowed from the signed start through the last licensed UTC day plus seven days of grace. |
| Test license | Allowed for 1 to 1,440 whole minutes starting at issuance. No grace. |
| Future, expired, unverified or clock warning | Blocked. Check the clock, installation and signed file. |

Each entitlement allows up to ten admitted peers. Teacher checks when admitting new pairings and restored sessions, at startup, on import and during use. An admitted exam may finish after expiry, including authenticated recovery for those peers. Disconnect revokes a peer. End exam clears all admissions. Exiting ends the exam even when pairing approvals remain eligible for same-sign-in recovery. An exam kept running can outlast expiry. Renewal does not authorize input or replace pairing credentials.

## For the publisher

Keep issuer tools on a controlled workstation. The application packages contain neither issuer executables nor private keys. `KarizmiKeygen.exe` opens the GUI. `KarizmiLicenseIssuer.exe` opens the same interface without arguments and also provides a CLI. The build places these in `karizmi\build\release`. Use only disposable material for development.

**First setup**. Generate one Ed25519 pair using separate, new output filenames in an access-controlled directory. Choose and confirm a unique passphrase of 12 to 256 printable ASCII characters. The passphrase unlocks the encrypted PKCS#8 private `.pem`. The public `.hex` contains 64 hexadecimal characters. Prefer a long randomly generated passphrase stored separately. Back up the encrypted private file, matching public file, key ID and build records offline. Test restoration privately. The passphrase cannot be retrieved from the build.

**Build and issue**. Build Teacher and the issuer together using `-LicensePublicKeyFile` with the public file. A build without a configured key can bootstrap key generation and run a trial. It cannot activate Teacher. A configured issuer checks the full derived public key against the compiled current key. Use **Check signing key** and compare the displayed ID with Teacher's **Current verification key ID**. IDs help identify files. Verification uses the actual public keys.

In the issuing view, select the matching encrypted private file, the customer's request, organization, dates and a new output file. Type the passphrase. Select **Test license (no grace)** and enter minutes only for a test. Choose **Issue / renew license**. Payment verification and the expiry date are the publisher's responsibility. Time begins at issuance for tests, even before delivery. Send only the resulting license to the customer.

The same operations are available in interactive PowerShell. These examples assume a publisher working directory with the tool, a private storage directory and a disposable activation request. Use new filenames and actual authorized dates. Private passwords are entered at the console.

```powershell
.\KarizmiLicenseIssuer.exe check-key .\private.pem
.\KarizmiLicenseIssuer.exe issue .\private.pem .\Teacher.kreq "Example School" 2027-06-30 .\renewal.klic 2027-01-01
.\KarizmiLicenseIssuer.exe issue-test .\private.pem .\Test.kreq "Example Lab" 5 .\test.klic
```

For an intentional first setup or rotation only, `.\KarizmiLicenseIssuer.exe keygen .\new-private.pem .\new-public.hex` creates a new pair. Each generation produces a different key even if the passphrase is identical. It does not update any existing executable.

## Authorized rotation and revocation

1. Preserve the current public verification file and record which customers need its continued acceptance. Generate a replacement pair only with explicit publisher authorization. An ordinary renewal reuses the existing pair.
2. For an overlap, compile the replacement public key as current and exactly one approved old key using `-PreviousLicensePublicKeyFile`. Rebuild and deploy the matched Teacher and issuer. The previous key verifies existing v1 standard and v2 standard or test licenses. Only the current signing key is accepted for new issuance by a configured issuer.
3. Check a previously issued license, a fresh renewal and a wrong-key rejection on isolated test installations, including after restart. Never add a key supplied inside a customer license.
4. After migration, omit the previous key and rebuild. For a compromised key, omit it immediately and reissue affected licenses. A previous public key remains trusted for any otherwise valid signature while configured. There is no online revocation list or trusted cutoff for old issuers. Old disconnected builds keep their old trust configuration.

| Message | What to do |
| --- | --- |
| Cannot unlock signing key | Check the selected encrypted file, passphrase and backup. A damaged file may also fail decryption. |
| Signing key mismatch | Decryption succeeded. The selected key belongs to a different pair. Use the matching private file or follow authorized rotation. Generating more pairs repeats the mismatch. |
| Signature invalid | Verify both build IDs and retrieve an unmodified file signed by a trusted key. An active license does not cause this error. |
| Wrong installation | Export the request from the target account and reissue for that ID. |
| Older or conflicting renewal | Use a later UTC issue second. The identical current file may be imported again. |
| Stored license rejected | If the protected identity is intact, export the same request and import a newer trusted renewal. A removed signer cannot silently restore trial access. |
| Protected storage or clock error | Correct Windows time and account access. Preserve state for diagnosis. Contact the publisher if replacement activation is needed. |

## Storage and limits

Teacher keeps local identity, trial start, last UTC observation, issuance watermark and accepted license under `%LOCALAPPDATA%\Karizmi\Licensing`, with user DPAPI and restricted permissions. Preserving this directory across reinstall preserves identity. Switching accounts or losing the state may require reissue. Corrupt or foreign protected state blocks admission. Invalid imports leave the prior activation in place. The process advances effective time using a monotonic baseline. Rollback beyond five minutes relative to observed time blocks new admissions until corrected.

Offline licensing cannot guarantee enforcement against an administrator, clock or snapshot manipulation, binary changes, key theft or a destroyed installation record. It cannot find out whether an invoice was paid, deactivate an offline device immediately or prevent redistribution. No files are deleted on expiry. Activation does not restrict recipients' GPL rights or remove obligations to provide corresponding source. Have proposed commercial terms reviewed before distribution.
