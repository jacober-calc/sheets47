# Local changes

`lib/inc/sys_string/impl/platform.h`: permit an explicitly selected
`SYS_STRING_USE_GENERIC=1` on an otherwise unidentified platform. Upstream already
selects the portable generic string implementation above its platform dispatch,
but unconditionally rejects bare-metal targets at the final branch. The generic
storage uses standard C++ facilities; no Unix platform is impersonated and no
new OS services are provided. The device build defines this option explicitly.

`lib/src/unicode_mappings.cpp` (30 November 2026): with an explicitly selected
`SYS_STRING_ASCII_ONLY=1`, the generated Unicode case-mapping and character-
property tables are replaced by their ASCII subset: A-Z and a-z map to each
other for upper case, lower case and case folding, the ASCII property bits are
the same values the full tables give, and the whitespace list is unchanged.
Sheets47 0.1.0 accepts only printable ASCII text, and no exposed function can
create other characters, so results are identical; the image is about 27 KiB
smaller. A host check compared all three mappings and the property bits for
every ASCII character against the full tables. Remove the option before
accepting non-ASCII text. Both host and device builds define it, so tests run
the same configuration. The generated section is unchanged inside `#else`.

The original file checksums remain in SNAPSHOT.json; all original license and
copyright text remains intact.
