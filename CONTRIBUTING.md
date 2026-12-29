# Contributing to Karizmi EMS

Read the [architecture](karizmi/TECHNICAL-SPECIFICATION.md), [security model](SECURITY.md) and [build instructions](BUILD-KARIZMI.md). Discuss public, non-sensitive improvements in [issues](https://github.com/AKKarizmi/Karizmi-EMS/issues). Report suspected security issues privately.

1. Work from a clean checkout. Keep upstream attribution and limit engine changes to the verified integration need.
2. Preserve mutual confirmation, visible Student status, local Disconnect, authenticated transport, View Only on recovery and single-target input. Explain any protocol or storage compatibility change.
3. Add a positive and negative regression for the affected boundary. Use disposable keys, test profiles and synthetic data. Keep customer files, issued licenses, dumps and personal identifiers outside Git.
4. Run `python karizmi/tools/check_repository.py`, `git diff --check` and the applicable [test matrix](karizmi/TESTING.md). Review newly tracked paths. Do not exercise privileged changes on shared computers.
5. In a pull request, describe the observed failure, affected roles, fix, reproducible commands, Windows toolset, actual results and outstanding physical checks. Separate historical evidence from new runs.

For distribution changes, include dependency versions, source checksums, attribution and corresponding-source instructions. Avoid automatic publication or use of production credentials in CI.
