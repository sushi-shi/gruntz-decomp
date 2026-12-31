# Runtime DLLs

[nix/runtime.nix](../../nix/runtime.nix) pins the Miles and Smacker DLLs, shared by
the reconstruction flake and the standalone source export. The dev shell exposes
their directory as `GRUNTZ_RUNTIME`; the runtime package contains `MSS32.DLL`
and `SMACKW32.DLL`.

The toolchain has no import library for either DLL.
[implib.py](../../scripts/gruntz/graph/implib.py) writes both from the pinned
DLLs' export tables ([the format](../../scripts/gruntz/tool/import_library.py))
and checks every name and hint retail imports against them.

The SFMAN32 source in the flake is currently guarded by an availability flag and
an unpinned placeholder. Do not substitute an arbitrary same-named DLL: the API
must match Miles' use. Enabling it requires a reviewed source and content hash,
not removing the guard or weakening the fetch check.

`gruntz play` is the runtime entry point; consult its help for candidate versus
retail mode. Do not treat a successful link as a successful runtime check.
The standalone export provides `nix run path:.`; see [source export](../tooling/clean-source.md).
Generated installations and fetched binaries belong outside `docs/`.

Previous download searches and hashes are recoverable through Git history.
The flake, not a duplicated prose inventory, defines what is actually packaged.
