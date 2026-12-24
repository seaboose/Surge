# DLL versions and coverage limits for the native collector

Surge measures ranges declared by its owned DLL. A versioned manifest binds the
module fingerprint, x64 layout, checked ranges, and executable exclusions.
Approval applies to that complete manifest and exact module build.

The parser rejects unsupported versions, malformed or overlapping declarations,
writable executable sections, and loader fixups touching checked ranges. The
owned DLLs disable incremental linking. The parser does not discover arbitrary
optimized C++ function boundaries or follow export jump thunks.

Legacy case and approval formats remain readable. A legacy approval does not
authorize a new versioned manifest. A changed module or coverage declaration
requires a fresh review and explicit approval before collection can use it.

The collector can miss changes outside the selected ranges or between samples. A compromised collector could also produce fabricated local evidence. These fixture results cannot estimate detection accuracy during ordinary play.

Build prerequisites and collection commands are in [native/README.md](../native/README.md).
The separate validation kit contains the compatibility matrix, controlled
scenarios, and historical results for their identified source versions.
