# Proposals of the devices lane

Nothing here is applied. "Measured" means the change was made in the lane's
tree, the named units were compiled, and it was taken out again.

## NetMgr

- **`NetMgr.h`, one line out**: `extern b32 g_validateProviders;`. The flag is
  the file static `s_listAllProviders` of `NetMgr.cpp` now and the declaration
  has no definition. With it, the parameter of `EnumServiceProviders` is
  `listAll`: the callback tries each provider when the flag is false.
- **`NetMgr.h` declares a static function**: `static BOOL __stdcall
  NetEnumProviderCallback(...)` gives every including file an undefined static.
  Its place is the top of `NetMgr.cpp`, its only user.
- **Inline destructors** (measured: every function of `netmgr`, `netmgrnodes`,
  `multi`, `multimgr`, `multistartdlg` keeps its score). `~CNetProviderNode`
  (0x179340), `~CSession` (0x1793b0), `~CPlayer` (0x179420) and
  `CNetProviderNode::ProviderName` (0x179300) belong in their class bodies in
  the header. Retail keeps them behind every plain function of the object,
  between the three deleting destructors, where only inline functions stand.
  `CSession::GetName` (0xb76a0) and `CPlayer::GetFriendlyName` (0xba170), which
  `Multi.cpp` defines, are accessors of the same classes and of the same kind.
- **What the library's own header holds.** The statements that reported from
  `c:\proj\incs\netmgr.h` are `CNetMgr` inlines, and the node classes are
  emitted by `NetMgr.cpp` and `NetMgrNodes.cpp`. So: `CNetProviderNode`,
  `CSession`, `CPlayer`, `CNetMgr` with its inline cursors, `GetMessageCount`
  and `ReceiveMessage`, and the two kinds of `NetProviderFindKind.h`.
  Everything else in `NetMgr.h` (the packets, `CMultiPlayer`, `CMultiMgr`,
  `GruntRec`, `ActiveWait`, `g_localVersion`, ...) is the game's: no file of the
  library names it.
- **Return types** in `NetMgr.h`, same bytes: `b32` for `InitializeFromProvider`,
  `Initialize`, `RemovePlayer`, `RemovePlayerById`, `RemoveSessionListing`,
  `GetCaps`, `GetPlayerCaps`, `CSession::Initialize`, `CPlayer::Initialize` and
  the five `Is...Provider` of `NetProviderNode.h` (the definitions say so
  already); `HRESULT` for `EnumServiceProviders`, `EnumerateSessions`,
  `EnumerateAllPlayers`, `EnumerateSessionPlayers`, `Send`, `SendEx`,
  `SendById`, `Receive`, `BroadcastFrom`, which return DirectPlay's result;
  `CNetProviderNode*` and `CSession*` for `ReadProviderSelection` and
  `ReadSessionSelection`, which return the selected node. No caller reads the
  last two. `HRESULT` changes the decorated names, the others do not.
- **`g_code` and `g_szCode`** (read by `Multi.cpp`): `g_netErrorCode` and
  `g_szNetErrorName`, the last error the network manager reported.
- **`g_szMsg` is free.** The external of that name was the message text of
  `NetMgrReportError.cpp`, a file static now. It was the objection to `g_szMsg`
  for `g_msgScratch` in `gruntz-mgr.md`.
- `NETCONN_GENERIC` (5) of `NetConnectionType.h` stands where the library's
  kind 5 is Engage. `MultiStartDlg.cpp` uses it for "none of the four", so it
  keeps its name unless another use turns up.
