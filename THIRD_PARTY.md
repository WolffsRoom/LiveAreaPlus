# Third-party provenance

- File Manager feat/liveareaplus fefc4a7 (December 14, 2026), plus reviewed local installer revisions. GPL notices in LICENSE.FileManager and source files. Related VitaShell and Better Homebrew Browser references are retained in source comments.
- Wolff's Store 1.3.14 beta resident, with LiveAreaPlus-derived HTTPS and data queue components. GPL notices in LICENSE.LiveAreaPlus.
- ScePaf-RE dependency headers and native import declarations for the finalization dialog, copied from File Manager. See third_party/paf/PROVENANCE.md. No proprietary SDK or firmware binary redistributed.
- Mbed TLS 3.6.8: third_party/mbedtls-3.6.8.tar.bz2 includes source and licenses; archive SHA-256 bc54b818e87f49c0b3281dd85d24adaede0e63b4e822e3fbd49c005a38b9595b.
- miniz: third_party/miniz/LICENSE.
- Mozilla CA data: third_party/cacert, MPL-2.0. tls/trust_bundle.c embeds the same PEM bytes; see upstream-sha256.txt and LICENSE-MPL-2.0.txt.
