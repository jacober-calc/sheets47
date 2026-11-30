# Sheets47 0.1.0 — copyright and third-party notices

Copyright © 2026 Eric James. Original Sheets47 application code, graphics,
and documentation are distributed under the [MIT license](LICENSE).
Third-party components retain the licenses and notices listed below.

| Component | Copyright holder / terms | Retained notice |
| --- | --- | --- |
| Spreader | Eugene Gershnik; BSD-3-Clause | [License](third_party/spreader/LICENSE) |
| Ryu & Ryu Printf adaptations in Spreader | Ulf Adams, copyright 2018; Boost Software License 1.0, as selected by Spreader | [Acknowledgments](third_party/spreader/Acknowledgments.md) |
| The Map Macro | William Swanson, 2012; public-domain dedication | [Acknowledgments](third_party/spreader/Acknowledgments.md) |
| sys_string | Eugene Gershnik; BSD-3-Clause | [License](third_party/sys_string/LICENSE) |
| UTF-8 decoder portions in sys_string | Björn Höhrmann, 2008–2010; MIT | [Additional notices](third_party/sys_string/ADDITIONAL-NOTICES.txt) |
| intrusive_shared_ptr | Eugene Gershnik; MIT | [License](third_party/intrusive_shared_ptr/LICENSE.txt) |
| Additional selected header copyrights | Eugene Gershnik, 2020–2023 (sys_string), 2004 and 2023 (intrusive_shared_ptr) | [String notices](third_party/sys_string/ADDITIONAL-NOTICES.txt), [pointer notices](third_party/intrusive_shared_ptr/ADDITIONAL-NOTICES.txt) |
| DMCP5 SDK | SwissMicros; BSD-3-Clause, with its NOMAS statement | [License and NOMAS statement](third_party/dmcp5/LICENSE) |
| QR interface header retained with the SDK | Richard Moore and Project Nayuki, 2017; MIT | [Header notice](third_party/dmcp5/QR-NOTICE.txt) |
| Generated Bison parser skeleton | Free Software Foundation; GPL-3.0-or-later with the Bison parser exception | [Parser notice](third_party/spreader/PARSER-NOTICE.txt) |
| Selected GCC, libstdc++, libgcc, and newlib runtime portions | Their respective authors; applicable runtime exceptions and individual notices | [Complete supplied runtime notices](third_party/arm-runtime/LICENSES.txt) |
| Liberation Sans and DejaVu Sans Mono subsets in the PDF guide | Google / Red Hat; SIL Open Font License 1.1. Bitstream; Vera permission notice, with DejaVu changes in the public domain | [Document font notices](third_party/document-fonts/LICENSES.txt) |

Original per-file copyright and license notices are preserved. The source
snapshots identify their exact upstream revisions and checksums in `UPSTREAM.md`
and `SNAPSHOT.json`. Modifications to selected sources are described in
`PATCHES.md`, with retained patches and before/after checksums.

Binary distributions include the project license and a `licenses/` directory
containing the notices above. The supplied runtime notice file covers the
complete distribution from which the selected runtime portions originate;
its inclusion does not mean that all components listed there are part of
Sheets47. The runtime exception and the Bison parser exception are preserved.
They do not replace the licenses on independently written application code.

The application glyphs, worksheet graphics, and release layouts are original
Sheets47 material. Application screenshots reproduce Sheets47's own display
output. No calculator firmware, manufacturer artwork, or calculator font package
is distributed with this application.

SwissMicros and DM32 identify their respective products and owners. Sheets47
is an independent application. Manufacturer endorsement or support is not
implied. The SDK's original NOMAS statement is reproduced without alteration.
