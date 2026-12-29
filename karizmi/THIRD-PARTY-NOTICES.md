# Third-party software in Karizmi EMS

Karizmi EMS incorporates the [UltraVNC project](https://github.com/ultravnc/UltraVNC). Copyright © 2002–2025 UltraVNC Team Members and other contributors as identified in the source files. Retain all original file notices. Karizmi-specific integration changes include build flags, engine adapters, authenticated RFB transport, classroom UI, service and licensing. The repository and packages include the GNU GPL v3 text. Many files specify GPL-3.0-or-later. Check each component's own notices before conveying the combined work.

| Input | Version or source | Notice location in the packages |
| --- | --- | --- |
| UltraVNC viewer, capture engine, RFB, hooks and retained components | Modified upstream source | `LICENSE` and original notices in corresponding source |
| Botan | 3.14.1, BSD-2-Clause | `Botan-LICENSE.txt` |
| bzip2 | 1.0.8, port revision 6 | `third-party-licenses/bzip2/copyright` |
| libjpeg-turbo | 3.1.4.1 | `third-party-licenses/libjpeg-turbo/copyright` |
| liblzma from XZ Utils | 5.8.3 | `third-party-licenses/liblzma/copyright` |
| libsodium | 1.0.22 | `third-party-licenses/libsodium/copyright` |
| minizip-ng | 4.1.0 | `third-party-licenses/minizip-ng/copyright` |
| zlib | 1.3.1 | `third-party-licenses/zlib/copyright` |
| Zstandard | 1.5.7 | `third-party-licenses/zstd/copyright` |

The list covers static port inputs and includes transitive notices even when the linker omits unused code. The original copyright and license files govern. The build manifest and source archive record the dependency baseline, source hashes, port recipes and patches. Retained components such as LZO, omnithread, RDR and embedded resources need a final inventory against each release link and resource map.

Supply the exact modified sources, required build scripts and applicable dependency materials with the release. Retain corresponding source access for recipients of each version. Review compiler runtime redistribution terms, upstream file-specific licensing, resource rights and any installation-information obligations with qualified counsel. The offline activation feature grants no exemption from applicable GPL obligations. This inventory is a release aid and carries no legal certification.
