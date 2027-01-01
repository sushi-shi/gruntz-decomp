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

## Dsndmgr

The May 1998 debug build of this library (`softsound.dll`) agrees with retail
report line for report line up to line 661 of `DSNDMGR.CPP`; after that
retail's 8-bit option shifts it by 18, 35, 36 and 70 lines. Every helper is a
call there, which gives the following.

- **The list of a sample's instances is a class of its own** (measured: all of
  `dsndmgr`, `dsndmgsr`, `dsmstrm` stays exact and the other readers of the
  header do not move). `m_instances` is not a `CLTList<SoundBufferNode>`: the
  debug build calls `InsertFirst`, `InsertLast` and `Delete` of the list with
  the buffer, and each calls an accessor of the buffer that returns its node
  (`this + 0x44`). In `DirectSoundBuffer.h`:

  ```cpp
  class SoundInstanceList : public CBaseList {
  public:
      SoundBufferNode* GetFirst() {
          return static_cast<SoundBufferNode*>(CBaseList::GetFirst());
      }
      void InsertFirst(CDirectSoundBuffer* buffer) {
          CBaseList::InsertFirst(buffer->GetInstanceNode());
      }
      ...
  };
  ```

  with `GetInstanceNode()` in `CDirectSoundBuffer`, `SoundInstanceList
  m_instances;` in `SoundSample`, the five calls of `DSndMgr.cpp` passing the
  buffer, and `??1SoundInstanceList@@QAE@XZ` on the `RVA_COMPGEN` of 0x135ba0.
- **`SoundDevice.h`: `m_reserved` is `DSCAPS m_dscaps`.** The unread span after
  `m_device` is 0x60 bytes, exactly `sizeof(DSCAPS)`, and the surviving
  DirectX 8 sound system, which took functions over from this library, keeps
  a `DSCAPS m_dscaps` of its own. Inferred: no build reads it.
- **Names in `DirectSoundBuffer.h` that say the wrong thing.** What is called a
  sample count and a sample rate is bytes and bytes per second: `CreateBuffer`
  sets them from the buffer's size and from `nAvgBytesPerSec`, and the duration
  is their quotient. `m_sampleCount` is `m_bufferBytes`, `m_sampleRate` is
  `m_bytesPerSecond`, `m_baseSampleRate` is `m_baseBytesPerSecond`, and their
  accessors follow. `DDrawSubMgr.cpp` reads the first as the memory a sound
  takes.
- **`SoundStream::InitializeDevice` and `ShutdownStreams`** are `Init` and
  `Term`: they wrap `CDirectSoundMgr::Init` and `Term`, renamed in this lane
  after the library's stream class, whose two Shogo quotes.
  `DDrawSurfaceMgr.cpp` calls them.
- **Typed times**: `u32` for `TickVolumeRamps`, `TickStreams`,
  `m_lastRampTickMs` and the duration of `RampVolumeTo`. The debug build
  compares them unsigned; the callers are in the game, so the decorated names
  move. `Tick`, `PrimeBuffer` and `Init` of the stream and the ramp are done.
- **`LoadSample(RiffWaveHeader*)` and `ReloadRiff`** take a `void*`: the parser
  steps a `DWORD` pointer and is the DirectX SDK's `DSParseWaveResource` nearly
  word for word. With it the casts of `LoadSampleFile`, `ReloadFile` and of the
  three loaders in `DDrawSubMgr.cpp` go away, and `RiffWave.h` with them.
  Measured for the parser only, which is declared so now.
- **Spelling**: `BOOL` for the results and flags declared `i32` and `b32` in
  `DirectSoundBuffer.h`, `SoundDevice.h`, `SoundStream.h`, `SoundTask.h`,
  `StreamFeeder.h` and `StreamVoice.h`. The definitions say `BOOL`, `TRUE` and
  `FALSE` now, as the surviving source does. Same type, same bytes.
- **`SOUND_LOAD_8BIT`** stands in `DSndMgr.cpp` because only it tests the bit.
  The three callers in `DDrawSubMgr.cpp` pass 0 for it and 0x100ea for the
  buffer flags: `DSBCAPS_GETCURRENTPOSITION2 | DSBCAPS_CTRLDEFAULT |
  DSBCAPS_STATIC | DSBCAPS_LOCSOFTWARE`.
- **`filelength`**: `exact-link.md` counts three unsigned objects fewer than
  retail and names three old CRT spellings that would add them. In this file it
  is `_filelength(_fileno(file))`, twice. Spelled `filelength`, the referent
  takes the old name, which the comparison would report; not tried.

## MidiMgr

The debug build of this library (`midimgr\Midi.cpp` and `MidiMgr.cpp` in the
Gruntz launcher) is another revision: it plays through MCI command strings and
keeps the sequences in an array as well. Order of functions, slots, counters
and most bodies are the same. Its assertions are not taken over: where it
asserts `IsValid()`, the revision in the game returns instead, so nothing says
which of them were left.

- **`MidiSequence` is `CMidi`** (inferred: `Midi.cpp` holds it as `Dib.cpp`
  holds `CDib`, and the two libraries are by one hand). Users outside the lane:
  `CreditsState.cpp` (6), `GruntzMgr.cpp` (1), `Play.h` (2).
- **`CMidiMgr::Initialize` and `Shutdown` are `Init` and `Term`** (inferred).
  The debug `Init` begins with the three assertions of `CDibMgr::Init`:
  `!IsValid()`, the instance, the window. `Init` has one caller in
  `GruntzMgr.cpp`; `Term` has only the destructor in `MidiMgr.h` and was left
  to go with it. `IsValid` of both classes, and `Init`, `InitRes` and `Term`
  of the sequence, are applied.
- **`Init` of the sequence is two overloads**, which explains the vtable:
  the slot of the buffer version stands before the file version's, the bodies
  the other way round, and cl 5.0 reverses the slots of overloads declared
  together. Declared file first and both called `Init`, our vtable is retail's.
  For the manager's `LoadFile`, `LoadBuffer` and `RegisterSequence` the same
  style suggests three overloads of `AddMidi` (`CDibMgr::AddDib` has five);
  nothing tests it.
- `m_midiAvailable` is read by `VideoConfig.cpp` itself (3 sites): an accessor
  `IsEnabled()` beside `SetEnabled()` would hide it.

## DinMgr2

`DirectInputMgr.h` is in no lane's list; twenty-one sources include it, so only
the declaration of `ReportError` was changed here. Together the next three were
compiled in all of them: every function of the library stays exact, no best
score falls anywhere, and `CGruntzMgr::Setup` rises from 99.17 to 99.41.

- **The edge helper is an inline member, not a macro.** In place of
  `UPDATE_BUTTON_EDGE`, in `CInputDevice`:

  ```cpp
  void UpdateButtonEdge(u32 bit) {
      if (m_heldButtons & bit) {
          if (m_buttonLatch & bit) {
              m_pressedButtons &= ~bit;
          } else {
              m_buttonLatch |= bit;
          }
      } else {
          m_buttonLatch &= ~bit;
      }
  }
  ```

  called as `UpdateButtonEdge(IDX(INPUT_BUTTON0))`. Retail's keyboard `Poll`
  tests button 7 against a register that still holds 0x80 from the key tests.
  The macro puts the constant in the instruction; a parameter, like the block
  with a local `bit` that stands in `KeyboardDevice.cpp` for it now, does not.
  With the member that block goes away and the twelve calls are alike.
- **Inline destructors**: `~CKeyboardDevice` (0x133300), `~CJoystickDevice`
  (0x133460), `~CMouseDevice` (0x1334f0) and `CGameDevice::ResetState`
  (0x1332c0) belong in the class bodies. They stand in retail's `DinMgr2`
  object behind every plain function, among the deleting destructors and the
  header's other inlines, and not in the objects of their own classes.
- **`DinJoystickEnumFn`**, the union around the callback, has no user any more:
  `DinEnumJoystickCallback` has the type `EnumDevices` takes.
- **Typed flags**: `DirectInputCreateFlags` for `m_flags`, both
  `m_createFlags`-style members and the `flags` parameters; the casts at each
  `HAS` go away. `GruntzMgr.cpp` passes them.
- **Return types**, same bytes: `b32` for every `i32` result of the library's
  classes except `GetDeviceInfo` and its like; the definitions say so already.
- **`CDirectInputMgr::ReadAll`** polls the keyboard and the mouse and clears
  the joysticks: `PollKeyboardAndMouse`. `GruntzMgr.cpp` and `Play.cpp` call it.
- **Two unread spans have the size of an SDK type**: `m_padc` of `CInputDevice`
  is 0x10 bytes before the device information, a `GUID`; `m_pad2b8` of
  `CMouseDevice` is 0x10 bytes, a `DIMOUSESTATE`. Leads, no build reads them.
- `CInputDeviceGroup::Poll()` and `IsPressed()` of `cleanup-menus.md` and
  `cleanup-states.md` cannot have their bodies in `InputDeviceGroup.h`, which
  only names `CGameDevice`: declare them there and define them in
  `DirectInputMgr.h` behind that class.

## All four libraries

- **Objects without function packaging.** In `NetMgr.cpp`, `DinMgr2.cpp` and
  `MidiMgr.cpp` retail has every inline function behind the last plain one; in
  `DSndMgr.cpp` they stand between the plain functions, where cl emits them.
  That is what a library built without `/Gy` leaves. `/O2` implies `/Gy` in our
  flags. A lead for the exact link, not tried.
- **`config/lithtech_lineage.tsv`**: the rows `dsndmgr-sample-lock`, `-unlock`,
  `-setcurrentposition` and `dsndmgr-sys-createbuffer` keep "the name and
  argument order"; the parameter types and names are taken as well now. Of the
  other libraries nothing survives as source: `runtime/kernel/net/src/netmgr`
  is a later packet router of the same name (`do-not-take` in the ledger), and
  no `DinMgr`, `MidiMgr` or `DSndMgr` file is in any tree of
  `monolith-sources.tar.zst`.
- **`docs/oracles/README.md`, "Surviving source"**: in the archive at hand the
  folders under `github/` hold 121 compiled files (`.lib`, `.dll`, `.exe`) and
  no source text. Every source tree, the game trees too, is in
  `monolith-sources.tar.zst` beside the archive folder.
- **`config/exact/link-marks.tsv`**: the four `bss` rows of `dinmgr2error` and
  `dsnderr` can go. The flags are initialised now and lie in retail's order
  under any name.
