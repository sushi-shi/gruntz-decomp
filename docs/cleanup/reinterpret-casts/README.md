# Reinterpret-cast contracts

This directory reviews every `reinterpret_cast` in `src/` and `include/`,
including repaired and retained unsafe boundaries.
**111 expressions remain**, each with a row in
[the inventory](#every-remaining-expression). They stand on typed seams of their
own: an interface of Windows, DirectX or MFC, a byte stream of a file or a
packet, the integer payload of a retail signature, or a surviving Monolith text.
The [const-cast review](../const-casts/README.md) separately records all ten
remaining const casts.

Each family page records our code and actual source/destination declarations,
ownership and allocation, why the conversion exists, Git introduction and
later changes, pinned GitHub witnesses, and safety limits. Repeated expressions
are counted individually. A successful compile or a matching instruction does
not prove alignment, type accessibility, lifetime, bounds or call compatibility.
A cast being accepted by the present declarations does not prove those
declarations describe the original program.

## Repaired and retained contracts

- [Typed maps](typed-maps.md): MFC's maps write the caller's own pointer through
  its `void*` or `CObject*` output reference, as retail's stores show; two integer
  IDs are keys of a pointer map.
- [Byte streams](byte-streams.md): waves, images, palettes and command packets.
- [ZTools callbacks](ztools-callbacks.md): teardown and traversal keep the
  surviving library's two type-erasing function-pointer casts; the typed
  adapters that replaced them changed retail's code and were withdrawn.
- [Palette key](palette-key.md): an optional string is a `const char*` parameter,
  not an integer justified by a reconstruction-generated symbol.
- [SoundFont](soundfont-callbacks.md): the requested vendor interface is 1.0;
  its slot is `ClearLoadedBank`, not the 1.01 pathname callback. The SDK query
  still writes into pointer storage through `DWORD*`, a retained aliasing hazard.
- [Integer payloads](integer-payloads.md): the `long` of the `Archive` family
  carries an object, and two action IDs stand in pointer-valued slots. The cursors
  of the booty screen no longer compare addresses as integers.
- [DirectDraw](directdraw-sentinel.md): a flag in the place of a GUID, the output
  slot of `QueryInterface`, and a factory function as the context of a callback.
- [Save slots](save-bytes.md): both casts are gone; the page keeps the contract of
  the transform.
- [Targeting coordinates](trigger-coordinates.md): real `LONG` parameters
  replace the incompatible `int` argument-slot views and remove both casts.
- [World records](world-records.md) and [shade pixels](shade-pixels.md)
  retain their reviewed casts and explain the changes needed to remove them.

A cast may be necessary for the current declarations or instruction shape
without being required by the SDK or safe under the C++ object model.
The family pages separate those cases. Known unsafe behavior is explicitly
retained in several places to preserve the reconstruction's matching shape;
this is not a complete UB repair, malformed-WWD parser audit, or census of
equivalent conversions hidden behind unions or `void*` detours.

## Every remaining expression

The code links locate each occurrence; the family page supplies the symbol,
contract and provenance. Source line numbers can move.

| Code | Current expression | Contract |
| --- | --- | --- |
| [include/Gruntz/ActRegistry.h:11](../../../include/Gruntz/ActRegistry.h#L11) | `reinterpret_cast<i32>(g_actIds.lookup(key))` | [integer-payloads](integer-payloads.md) |
| [include/Gruntz/ActRegistry.h:15](../../../include/Gruntz/ActRegistry.h#L15) | `reinterpret_cast<i32*>(id)` | [integer-payloads](integer-payloads.md) |
| [include/Gruntz/WapSerializationInline.h:49](../../../include/Gruntz/WapSerializationInline.h#L49) | `reinterpret_cast<CDynamic*>(object)` | [integer-payloads](integer-payloads.md) |
| [include/Utils/FreeNodePool.h:55](../../../include/Utils/FreeNodePool.h#L55) | `reinterpret_cast<Node*>(static_cast<char*>(payload) - m_linkOffset)` | [node-pool](node-pool.md) |
| [include/Utils/MapTyped.h:9](../../../include/Utils/MapTyped.h#L9) | `reinterpret_cast<void*&>(out)` | [typed-maps](typed-maps.md) |
| [include/Utils/MapTyped.h:12](../../../include/Utils/MapTyped.h#L12) | `reinterpret_cast<void*&>(out)` | [typed-maps](typed-maps.md) |
| [include/Utils/MapTyped.h:28](../../../include/Utils/MapTyped.h#L28) | `reinterpret_cast<void*&>(out)` | [typed-maps](typed-maps.md) |
| [include/Utils/MapTyped.h:32](../../../include/Utils/MapTyped.h#L32) | `reinterpret_cast<void*&>(out)` | [typed-maps](typed-maps.md) |
| [include/Utils/MapTyped.h:37](../../../include/Utils/MapTyped.h#L37) | `reinterpret_cast<void*>(id)` | [typed-maps](typed-maps.md) |
| [include/Utils/MapTyped.h:37](../../../include/Utils/MapTyped.h#L37) | `reinterpret_cast<void*&>(out)` | [typed-maps](typed-maps.md) |
| [include/Wwd/DynamicMgrLookupInline.h:12](../../../include/Wwd/DynamicMgrLookupInline.h#L12) | `reinterpret_cast<void*>(o->GetObjectId())` | [typed-maps](typed-maps.md) |
| [include/ZTools/ztools.h:325](../../../include/ZTools/ztools.h#L325) | `reinterpret_cast<dtorf_t>(dtf)` | [ztools-callbacks](ztools-callbacks.md) |
| [include/ZTools/ztools.h:337](../../../include/ZTools/ztools.h#L337) | `reinterpret_cast<stvf_t>(vf)` | [ztools-callbacks](ztools-callbacks.md) |
| [include/ZTools/ztools.h:413](../../../include/ZTools/ztools.h#L413) | `reinterpret_cast<char*>(ZVEC_NO_SCRATCH_ADDRESS)` | [ztools-identities](ztools-identities.md) |
| [include/ZTools/ztools.h:390](../../../include/ZTools/ztools.h#L390) | `reinterpret_cast<u32*>(const_cast<u32**>(&_body))` | [Mutable bitset accessor](../const-casts/ztools-bitset-body.md) |
| [src/DDrawMgr/DDRAWMGR.cpp:83](../../../src/DDrawMgr/DDRAWMGR.cpp#L83) | `reinterpret_cast<LPVOID*>(&m_device)` | [directdraw-sentinel](directdraw-sentinel.md) |
| [src/DDrawMgr/DDRAWMGR.cpp:147](../../../src/DDrawMgr/DDRAWMGR.cpp#L147) | `reinterpret_cast<LPVOID>(factory)` | [directdraw-sentinel](directdraw-sentinel.md) |
| [src/DDrawMgr/DDRAWMGR.cpp:747](../../../src/DDrawMgr/DDRAWMGR.cpp#L747) | `reinterpret_cast<DirectDrawFactoryFn>(context)` | [directdraw-sentinel](directdraw-sentinel.md) |
| [src/DDrawMgr/DIRPAL.cpp:525](../../../src/DDrawMgr/DIRPAL.cpp#L525) | `reinterpret_cast<LOGPALETTE*>(&sysPal)` | [byte-streams](byte-streams.md) |
| [src/DDrawMgr/FileImage.cpp:265](../../../src/DDrawMgr/FileImage.cpp#L265) | `reinterpret_cast<char*>(&bmf.bfType)` | [byte-streams](byte-streams.md) |
| [src/DDrawMgr/FileImage.cpp:328](../../../src/DDrawMgr/FileImage.cpp#L328) | `reinterpret_cast<char*>(&bmf.bfType)` | [byte-streams](byte-streams.md) |
| [src/DDrawMgr/FileImage.cpp:412](../../../src/DDrawMgr/FileImage.cpp#L412) | `reinterpret_cast<char*>(&bmf.bfType)` | [byte-streams](byte-streams.md) |
| [src/DDrawMgr/FileImage.cpp:772](../../../src/DDrawMgr/FileImage.cpp#L772) | `reinterpret_cast<u8*>(dwords)` | [byte-streams](byte-streams.md) |
| [src/DDrawMgr/FileImage.cpp:883](../../../src/DDrawMgr/FileImage.cpp#L883) | `reinterpret_cast<u8*>(dwords)` | [byte-streams](byte-streams.md) |
| [src/Dsndmgr/DSndMgr.cpp:770](../../../src/Dsndmgr/DSndMgr.cpp#L770) | `reinterpret_cast<i16*>(sourceAudio)` | [byte-streams](byte-streams.md) |
| [src/Dsndmgr/DSndMgr.cpp:779](../../../src/Dsndmgr/DSndMgr.cpp#L779) | `reinterpret_cast<i16*>(sourceAudio + audioBytes1)` | [byte-streams](byte-streams.md) |
| [src/Dsndmgr/DSndMgr.cpp:1174](../../../src/Dsndmgr/DSndMgr.cpp#L1174) | `reinterpret_cast<RiffWaveHeader*>(bytes)` | [byte-streams](byte-streams.md) |
| [src/Dsndmgr/DSndMgr.cpp:1306](../../../src/Dsndmgr/DSndMgr.cpp#L1306) | `reinterpret_cast<RiffWaveHeader*>(data)` | [byte-streams](byte-streams.md) |
| [src/Dsndmgr/DSndMgr.cpp:1579](../../../src/Dsndmgr/DSndMgr.cpp#L1579) | `reinterpret_cast<DWORD*>(reinterpret_cast<u8*>(pdw) + dwLength - sizeof(dwType))` | [byte-streams](byte-streams.md) |
| [src/Dsndmgr/DSndMgr.cpp:1579](../../../src/Dsndmgr/DSndMgr.cpp#L1579) | `reinterpret_cast<u8*>(pdw)` | [byte-streams](byte-streams.md) |
| [src/Dsndmgr/DSndMgr.cpp:1593](../../../src/Dsndmgr/DSndMgr.cpp#L1593) | `reinterpret_cast<WAVEFORMATEX*>(pdw)` | [byte-streams](byte-streams.md) |
| [src/Dsndmgr/DSndMgr.cpp:1596](../../../src/Dsndmgr/DSndMgr.cpp#L1596) | `reinterpret_cast<u8*>(pdw)` | [byte-streams](byte-streams.md) |
| [src/Dsndmgr/DSndMgr.cpp:1604](../../../src/Dsndmgr/DSndMgr.cpp#L1604) | `reinterpret_cast<DWORD*>(reinterpret_cast<u8*>(pdw) + ((dwLength + 1) & ~1))` | [byte-streams](byte-streams.md) |
| [src/Dsndmgr/DSndMgr.cpp:1604](../../../src/Dsndmgr/DSndMgr.cpp#L1604) | `reinterpret_cast<u8*>(pdw)` | [byte-streams](byte-streams.md) |
| [src/Gruntz/AdvancedOptions.cpp:39](../../../src/Gruntz/AdvancedOptions.cpp#L39) | `reinterpret_cast<LPARAM>(hIcon)` | [win32-procedures](win32-procedures.md) |
| [src/Gruntz/BattlezDlg.cpp:124](../../../src/Gruntz/BattlezDlg.cpp#L124) | `reinterpret_cast<WNDPROC>(GetWindowLongA(editHwnd, GWL_WNDPROC))` | [win32-procedures](win32-procedures.md) |
| [src/Gruntz/BattlezDlg.cpp:125](../../../src/Gruntz/BattlezDlg.cpp#L125) | `reinterpret_cast<LONG>(BattlezMapComboEditProc)` | [win32-procedures](win32-procedures.md) |
| [src/Gruntz/BattlezDlg.cpp:316](../../../src/Gruntz/BattlezDlg.cpp#L316) | `reinterpret_cast<LPCTSTR>(lParam)` | [win32-procedures](win32-procedures.md) |
| [src/Gruntz/CommandMgr.cpp:326](../../../src/Gruntz/CommandMgr.cpp#L326) | `reinterpret_cast<u16*>(data)` | [byte-streams](byte-streams.md) |
| [src/Gruntz/CommandMgr.cpp:329](../../../src/Gruntz/CommandMgr.cpp#L329) | `reinterpret_cast<u8*>(words)` | [byte-streams](byte-streams.md) |
| [src/Gruntz/CommandMgr.cpp:344](../../../src/Gruntz/CommandMgr.cpp#L344) | `reinterpret_cast<u16*>(data)` | [byte-streams](byte-streams.md) |
| [src/Gruntz/CommandMgr.cpp:348](../../../src/Gruntz/CommandMgr.cpp#L348) | `reinterpret_cast<u8*>(words)` | [byte-streams](byte-streams.md) |
| [src/Gruntz/CommandMgr.cpp:358](../../../src/Gruntz/CommandMgr.cpp#L358) | `reinterpret_cast<u16*>(data)` | [byte-streams](byte-streams.md) |
| [src/Gruntz/CommandMgr.cpp:361](../../../src/Gruntz/CommandMgr.cpp#L361) | `reinterpret_cast<u8*>(words)` | [byte-streams](byte-streams.md) |
| [src/Gruntz/CommandMgr.cpp:376](../../../src/Gruntz/CommandMgr.cpp#L376) | `reinterpret_cast<u16*>(data)` | [byte-streams](byte-streams.md) |
| [src/Gruntz/CommandMgr.cpp:380](../../../src/Gruntz/CommandMgr.cpp#L380) | `reinterpret_cast<u8*>(words)` | [byte-streams](byte-streams.md) |
| [src/Gruntz/Config_Audio.cpp:105](../../../src/Gruntz/Config_Audio.cpp#L105) | `reinterpret_cast<HWND>(lParam)` | [win32-procedures](win32-procedures.md) |
| [src/Gruntz/Config_Audio.cpp:150](../../../src/Gruntz/Config_Audio.cpp#L150) | `reinterpret_cast<HWND>(lParam)` | [win32-procedures](win32-procedures.md) |
| [src/Gruntz/CustomWorldDialog.cpp:102](../../../src/Gruntz/CustomWorldDialog.cpp#L102) | `reinterpret_cast<HWND>(lParam)` | [win32-procedures](win32-procedures.md) |
| [src/Gruntz/FortressLogic.cpp:1129](../../../src/Gruntz/FortressLogic.cpp#L1129) | `reinterpret_cast<CDynamic*>(obj)` | [integer-payloads](integer-payloads.md) |
| [src/Gruntz/MultiStartDlg.cpp:89](../../../src/Gruntz/MultiStartDlg.cpp#L89) | `reinterpret_cast<WNDPROC>(GetWindowLongA(editHwnd, GWL_WNDPROC))` | [win32-procedures](win32-procedures.md) |
| [src/Gruntz/MultiStartDlg.cpp:90](../../../src/Gruntz/MultiStartDlg.cpp#L90) | `reinterpret_cast<LONG>(MultiMapComboEditProc)` | [win32-procedures](win32-procedures.md) |
| [src/Gruntz/MultiStartDlg.cpp:98](../../../src/Gruntz/MultiStartDlg.cpp#L98) | `reinterpret_cast<LPCTSTR>(lParam)` | [win32-procedures](win32-procedures.md) |
| [src/Gruntz/MultiStartDlg.cpp:608](../../../src/Gruntz/MultiStartDlg.cpp#L608) | `reinterpret_cast<LPARAM>(buffer)` | [win32-procedures](win32-procedures.md) |
| [src/Gruntz/SF.cpp:84](../../../src/Gruntz/SF.cpp#L84) | `reinterpret_cast<SFMANAGER*>(GetProcAddress(g_sfDll, "SFManager"))` | [soundfont-callbacks](soundfont-callbacks.md) |
| [src/Gruntz/SF.cpp:93](../../../src/Gruntz/SF.cpp#L93) | `reinterpret_cast<PDWORD>(&g_sfDevice)` | [soundfont-callbacks](soundfont-callbacks.md) |
| [src/Gruntz/SerialObjectFactory.cpp:368](../../../src/Gruntz/SerialObjectFactory.cpp#L368) | `reinterpret_cast<long>(payload)` | [integer-payloads](integer-payloads.md) |
| [src/Gruntz/Utils.cpp:205](../../../src/Gruntz/Utils.cpp#L205) | `reinterpret_cast<CREATESNAPSHOT>(GetProcAddress(hKernel, "CreateToolhelp32Snapshot"))` | [win32-procedures](win32-procedures.md) |
| [src/Gruntz/Utils.cpp:211](../../../src/Gruntz/Utils.cpp#L211) | `reinterpret_cast<PROCESSWALK>(GetProcAddress(hKernel, "Process32First"))` | [win32-procedures](win32-procedures.md) |
| [src/Gruntz/Utils.cpp:217](../../../src/Gruntz/Utils.cpp#L217) | `reinterpret_cast<PROCESSWALK>(GetProcAddress(hKernel, "Process32Next"))` | [win32-procedures](win32-procedures.md) |
| [src/Gruntz/Utils.cpp:295](../../../src/Gruntz/Utils.cpp#L295) | `reinterpret_cast<CREATESNAPSHOT>(GetProcAddress(hKernel, "CreateToolhelp32Snapshot"))` | [win32-procedures](win32-procedures.md) |
| [src/Gruntz/Utils.cpp:301](../../../src/Gruntz/Utils.cpp#L301) | `reinterpret_cast<MODULEWALK>(GetProcAddress(hKernel, "Module32First"))` | [win32-procedures](win32-procedures.md) |
| [src/Gruntz/Utils.cpp:307](../../../src/Gruntz/Utils.cpp#L307) | `reinterpret_cast<MODULEWALK>(GetProcAddress(hKernel, "Module32Next"))` | [win32-procedures](win32-procedures.md) |
| [src/Logic/UserLogic.cpp:55](../../../src/Logic/UserLogic.cpp#L55) | `reinterpret_cast<CDynamic*>(object)` | [integer-payloads](integer-payloads.md) |
| [src/NetMgr/NetMgr.cpp:251](../../../src/NetMgr/NetMgr.cpp#L251) | `reinterpret_cast<CNetService*>(itemData)` | [net-records](net-records.md) |
| [src/NetMgr/NetMgr.cpp:362](../../../src/NetMgr/NetMgr.cpp#L362) | `reinterpret_cast<CSession*>(itemData)` | [net-records](net-records.md) |
| [src/NetMgr/NetMgr.cpp:409](../../../src/NetMgr/NetMgr.cpp#L409) | `reinterpret_cast<LPDPSESSIONDESC2>(descriptionBytes)` | [net-records](net-records.md) |
| [src/ShadeBlit/DDrawShadeBlit.cpp:160](../../../src/ShadeBlit/DDrawShadeBlit.cpp#L160) | `reinterpret_cast<PidHeader*>(data)` | [byte-streams](byte-streams.md) |
| [src/ShadeBlit/DDrawShadeBlit.cpp:599](../../../src/ShadeBlit/DDrawShadeBlit.cpp#L599) | `reinterpret_cast<u16*>(dst)` | [shade-pixels](shade-pixels.md) |
| [src/ShadeBlit/DDrawShadeBlit.cpp:600](../../../src/ShadeBlit/DDrawShadeBlit.cpp#L600) | `reinterpret_cast<u16*>(src)` | [shade-pixels](shade-pixels.md) |
| [src/ShadeBlit/DDrawShadeBlit.cpp:1090](../../../src/ShadeBlit/DDrawShadeBlit.cpp#L1090) | `reinterpret_cast<u16*>(dst)` | [shade-pixels](shade-pixels.md) |
| [src/ShadeBlit/DDrawShadeBlit.cpp:1094](../../../src/ShadeBlit/DDrawShadeBlit.cpp#L1094) | `reinterpret_cast<u16*>(g_scratch)` | [shade-pixels](shade-pixels.md) |
| [src/ShadeBlit/DDrawShadeBlit.cpp:1105](../../../src/ShadeBlit/DDrawShadeBlit.cpp#L1105) | `reinterpret_cast<u16*>(dst)` | [shade-pixels](shade-pixels.md) |
| [src/ShadeBlit/DDrawShadeBlit.cpp:1115](../../../src/ShadeBlit/DDrawShadeBlit.cpp#L1115) | `reinterpret_cast<u16*>(dst)` | [shade-pixels](shade-pixels.md) |
| [src/ShadeBlit/DDrawShadeBlit.cpp:1117](../../../src/ShadeBlit/DDrawShadeBlit.cpp#L1117) | `reinterpret_cast<u16*>(src)` | [shade-pixels](shade-pixels.md) |
| [src/ShadeBlit/DDrawShadeBlit.cpp:1118](../../../src/ShadeBlit/DDrawShadeBlit.cpp#L1118) | `reinterpret_cast<u16*>(g_scratch)` | [shade-pixels](shade-pixels.md) |
| [src/ShadeBlit/DDrawShadeBlit.cpp:1141](../../../src/ShadeBlit/DDrawShadeBlit.cpp#L1141) | `reinterpret_cast<u16*>(dst)` | [shade-pixels](shade-pixels.md) |
| [src/ShadeBlit/DDrawShadeBlit.cpp:1143](../../../src/ShadeBlit/DDrawShadeBlit.cpp#L1143) | `reinterpret_cast<u16*>(g_scratch)` | [shade-pixels](shade-pixels.md) |
| [src/ShadeBlit/DDrawShadeBlit.cpp:1231](../../../src/ShadeBlit/DDrawShadeBlit.cpp#L1231) | `reinterpret_cast<u16*>(dst)` | [shade-pixels](shade-pixels.md) |
| [src/ShadeBlit/DDrawShadeBlit.cpp:1236](../../../src/ShadeBlit/DDrawShadeBlit.cpp#L1236) | `reinterpret_cast<u16*>(&g_scratch[(count - 1) * sizeof(u16)])` | [shade-pixels](shade-pixels.md) |
| [src/ShadeBlit/DDrawShadeBlit.cpp:1247](../../../src/ShadeBlit/DDrawShadeBlit.cpp#L1247) | `reinterpret_cast<u16*>(dst)` | [shade-pixels](shade-pixels.md) |
| [src/ShadeBlit/DDrawShadeBlit.cpp:1259](../../../src/ShadeBlit/DDrawShadeBlit.cpp#L1259) | `reinterpret_cast<u16*>(dst)` | [shade-pixels](shade-pixels.md) |
| [src/ShadeBlit/DDrawShadeBlit.cpp:1260](../../../src/ShadeBlit/DDrawShadeBlit.cpp#L1260) | `reinterpret_cast<u16*>(src)` | [shade-pixels](shade-pixels.md) |
| [src/ShadeBlit/DDrawShadeBlit.cpp:1262](../../../src/ShadeBlit/DDrawShadeBlit.cpp#L1262) | `reinterpret_cast<u16*>(&g_scratch[(count - 1) * sizeof(u16)])` | [shade-pixels](shade-pixels.md) |
| [src/ShadeBlit/DDrawShadeBlit.cpp:1289](../../../src/ShadeBlit/DDrawShadeBlit.cpp#L1289) | `reinterpret_cast<u16*>(dst)` | [shade-pixels](shade-pixels.md) |
| [src/ShadeBlit/DDrawShadeBlit.cpp:1292](../../../src/ShadeBlit/DDrawShadeBlit.cpp#L1292) | `reinterpret_cast<u16*>(&g_scratch[(count - 1) * sizeof(u16)])` | [shade-pixels](shade-pixels.md) |
| [src/ShadeBlit/DDrawShadeBlit.cpp:1388](../../../src/ShadeBlit/DDrawShadeBlit.cpp#L1388) | `reinterpret_cast<u16*>(dst)` | [shade-pixels](shade-pixels.md) |
| [src/ShadeBlit/DDrawShadeBlit.cpp:1392](../../../src/ShadeBlit/DDrawShadeBlit.cpp#L1392) | `reinterpret_cast<u16*>(g_scratch)` | [shade-pixels](shade-pixels.md) |
| [src/ShadeBlit/DDrawShadeBlit.cpp:1406](../../../src/ShadeBlit/DDrawShadeBlit.cpp#L1406) | `reinterpret_cast<u16*>(dst)` | [shade-pixels](shade-pixels.md) |
| [src/ShadeBlit/DDrawShadeBlit.cpp:1408](../../../src/ShadeBlit/DDrawShadeBlit.cpp#L1408) | `reinterpret_cast<u16*>(src)` | [shade-pixels](shade-pixels.md) |
| [src/ShadeBlit/DDrawShadeBlit.cpp:1409](../../../src/ShadeBlit/DDrawShadeBlit.cpp#L1409) | `reinterpret_cast<u16*>(g_scratch)` | [shade-pixels](shade-pixels.md) |
| [src/ShadeBlit/DDrawShadeBlit.cpp:1467](../../../src/ShadeBlit/DDrawShadeBlit.cpp#L1467) | `reinterpret_cast<u16*>(dst)` | [shade-pixels](shade-pixels.md) |
| [src/ShadeBlit/DDrawShadeBlit.cpp:1472](../../../src/ShadeBlit/DDrawShadeBlit.cpp#L1472) | `reinterpret_cast<u16*>(&g_scratch[(count - 1) * sizeof(u16)])` | [shade-pixels](shade-pixels.md) |
| [src/ShadeBlit/DDrawShadeBlit.cpp:1487](../../../src/ShadeBlit/DDrawShadeBlit.cpp#L1487) | `reinterpret_cast<u16*>(dst)` | [shade-pixels](shade-pixels.md) |
| [src/ShadeBlit/DDrawShadeBlit.cpp:1488](../../../src/ShadeBlit/DDrawShadeBlit.cpp#L1488) | `reinterpret_cast<u16*>(src)` | [shade-pixels](shade-pixels.md) |
| [src/ShadeBlit/DDrawShadeBlit.cpp:1490](../../../src/ShadeBlit/DDrawShadeBlit.cpp#L1490) | `reinterpret_cast<u16*>(&g_scratch[(count - 1) * sizeof(u16)])` | [shade-pixels](shade-pixels.md) |
| [src/Wap/ImageSetMgr.cpp:23](../../../src/Wap/ImageSetMgr.cpp#L23) | `reinterpret_cast<CObject*&>(out)` | [typed-maps](typed-maps.md) |
| [src/Wap/ImageSetMgr.cpp:28](../../../src/Wap/ImageSetMgr.cpp#L28) | `reinterpret_cast<CObject*&>(out)` | [typed-maps](typed-maps.md) |
| [src/Wwd/DynamicMgr.cpp:886](../../../src/Wwd/DynamicMgr.cpp#L886) | `reinterpret_cast<long>(object)` | [integer-payloads](integer-payloads.md) |
| [src/Wwd/DynamicMgr.cpp:1027](../../../src/Wwd/DynamicMgr.cpp#L1027) | `reinterpret_cast<long>(object)` | [integer-payloads](integer-payloads.md) |
| [src/Wwd/DynamicMgr.cpp:1057](../../../src/Wwd/DynamicMgr.cpp#L1057) | `reinterpret_cast<long>(obj)` | [integer-payloads](integer-payloads.md) |
| [src/Wwd/FrontPage.cpp:32](../../../src/Wwd/FrontPage.cpp#L32) | `reinterpret_cast<GUID*>(DDCREATE_EMULATIONONLY)` | [directdraw-sentinel](directdraw-sentinel.md) |
| [src/Wwd/Plane.cpp:116](../../../src/Wwd/Plane.cpp#L116) | `reinterpret_cast<const unsigned long*>(blockBase + pd->m_tilesOffset)` | [world-records](world-records.md) |
| [src/Wwd/Plane.cpp:538](../../../src/Wwd/Plane.cpp#L538) | `reinterpret_cast<const PlaneObjectRecord*>(recordCursor)` | [world-records](world-records.md) |
| [src/Wwd/WorldMgr.cpp:139](../../../src/Wwd/WorldMgr.cpp#L139) | `reinterpret_cast<WwdHeader*>(InflateMainBlock(header, buffer, size))` | [world-records](world-records.md) |
| [src/Wwd/WorldMgr.cpp:152](../../../src/Wwd/WorldMgr.cpp#L152) | `reinterpret_cast<char*>(hdr)` | [world-records](world-records.md) |
| [src/Wwd/WorldMgr.cpp:154](../../../src/Wwd/WorldMgr.cpp#L154) | `reinterpret_cast<const WwdPlaneHeader*>(block + header->m_planesOffset)` | [world-records](world-records.md) |
| [src/Wwd/WorldMgr.cpp:167](../../../src/Wwd/WorldMgr.cpp#L167) | `reinterpret_cast<WwdTileDescTable*>(block + header->m_tileDescriptionsOffset)` | [world-records](world-records.md) |
| [src/Wwd/WorldMgr.cpp:1288](../../../src/Wwd/WorldMgr.cpp#L1288) | `reinterpret_cast<const Bytef*>(src)` | [world-records](world-records.md) |
| [src/ZTools/ZDVecRealloc.cpp:47](../../../src/ZTools/ZDVecRealloc.cpp#L47) | `reinterpret_cast<i32>(p)` | [ztools-identities](ztools-identities.md) |
| [src/ZTools/errclass/ehsrch.cpp:16](../../../src/ZTools/errclass/ehsrch.cpp#L16) | `reinterpret_cast<long>(dl[slot].object)` | [ztools-identities](ztools-identities.md) |
| [src/ZTools/errclass/ehsrch.cpp:16](../../../src/ZTools/errclass/ehsrch.cpp#L16) | `reinterpret_cast<long>(o)` | [ztools-identities](ztools-identities.md) |

## Maintaining the review

Run `rg -n 'reinterpret_cast' src include` and count expressions, not just
lines: one line can contain two conversions. The rows stand in the order of the
paths, `include/` first; `git ls-files src include` gives it. Update the inventory and the
corresponding contract when adding, changing or removing a site. Keep repaired
sites documented where they explain the replacement contract; do not make a
vanished cast look like an unreviewed omission.

Follow `git blame` through moves and mechanical sweeps with the introducing
diff or `git log -S`. Separate a vendor declaration, related-family source,
a target-specific ABI convention, and an inferred game signature. Source
lineage adoption decisions stay in [the ledger](../../../config/lithtech_lineage.tsv).
Pin GitHub code examples to full commits and explain whether they establish
the actual contract or merely illustrate similar usage. None is an automatic
safety exemption.
