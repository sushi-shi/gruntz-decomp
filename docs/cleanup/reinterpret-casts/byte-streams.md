# Records inside byte streams: waves, images and command packets

Twenty-five expressions read or write a typed value at a place in a stream of
bytes that the program does not own as an object of that type: a file read
into a buffer, a network packet, a system record with a variable tail. World
files have [a page of their own](world-records.md), pixel rows
[another](shade-pixels.md).

## Waves: ten sites in `DSndMgr.cpp`

| Function | Expression | Why |
| --- | --- | --- |
| `CDirectSoundMgr`, load and reload of a wave file | `reinterpret_cast<RiffWaveHeader*>(bytes)`, `...(data)` | the whole file was read into a `new u8[]` buffer; the callee parses the RIFF header |
| the 16-bit to 8-bit copy of a sample | `reinterpret_cast<i16*>(sourceAudio)`, `reinterpret_cast<i16*>(sourceAudio + audioBytes1)` | the data chunk holds 16-bit samples, the two parts of a locked buffer are bytes |
| `ParseWaveChunks` | `reinterpret_cast<DWORD*>(reinterpret_cast<u8*>(pdw) + ...)`, twice, two expressions each | tags and lengths are words, a RIFF length counts bytes |
| `ParseWaveChunks` | `reinterpret_cast<WAVEFORMATEX*>(pdw)`, `reinterpret_cast<u8*>(pdw)` | the cursor stands on the chunk's own data |

The walk of `ParseWaveChunks` ends at the length the file names, not at the
length that was read. A chunk of odd length is followed by a padding byte, so
the cursor stays on even addresses; word alignment is not guaranteed by the
format, and x86 does not ask for it.

## Images and palettes: seven sites

| Place | Expression | Why |
| --- | --- | --- |
| `FileImage.cpp`, the three writers of a BMP | `reinterpret_cast<char*>(&bmf.bfType)` | `strcpy` of `"BM"` into the 16-bit type and the first byte of `bfSize`, which is set afterwards: the spelling of the surviving `CDib::Save8` |
| `FileImage.cpp`, the two readers of a PID | `reinterpret_cast<u8*>(dwords)` | the packed bytes follow the eight header words, as in the surviving `CDib::InitPid` |
| `CDDrawShadeBlit::LoadFromFile` | `reinterpret_cast<PidHeader*>(data)` | the whole file was read into a `new u8[]` buffer |
| `ClearSystemPalette` in `DIRPAL.cpp` | `reinterpret_cast<LOGPALETTE*>(&sysPal)` | a `LOGPALETTE` declares one entry, `LogPal256` the same header with 256 |

None of the readers compares a length of the header with the length of the
file. The byte views need no alignment; the word reads of the PID start at the
head of the allocation.

## Command packets: eight sites in `CommandMgr.cpp`

`In` and `Out` of `CGruntzSingleCommand` and `CGruntzMultiCommand` read and
write four bytes, then two or three 16-bit words, then the rest in bytes. Each
of the four functions has a second pointer for the words,
`reinterpret_cast<u16*>(data)`, and goes back with
`reinterpret_cast<u8*>(words)`. Retail keeps the second pointer in a register
of its own. The words start at offset four of a packet that lies anywhere in
the message, so their alignment is that of the message.

**Disposition:** retain all of them. A reader that copies each field out of
the stream would remove the casts and change the code; nothing in the binaries
asks for one.
