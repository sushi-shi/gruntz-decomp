# Graphics, sound and the engine libraries

What a player or a level maker can notice. Each statement is marked `Retail bug:` in the source.

## Pictures

- **A line of text that is too long for the screen is not cut off but goes on at the left edge, one
  pixel lower.** The part that stands out over the edge is added to the clip and not taken away.
  `FontRenderer::DrawGlyphRun`, `src/Font/FontRenderer.cpp`
- **A word that is wider than its text box is drawn as its first letter, again and again, until the
  box is full.** The loop that breaks such a word never takes the letter off it.
  `FontRenderer::DrawWrapped`, `src/Font/FontRenderer.cpp`
- **A picture at the right edge of the view loses its last visible column, and one at the left edge
  its last row.** The clip names the last pixel, and these branches stop in front of it.
  `CDDrawShadeBlit::BlitCopyForward`, `src/ShadeBlit/DDrawShadeBlit.cpp`
- **A picture that is wider than the view is drawn past its right edge.** The branch for the left
  side does not look at the right one.
  `CDDrawShadeBlit::BlitCopyForward`, `src/ShadeBlit/DDrawShadeBlit.cpp`
- **An object that a level maker sets to mirrored stands one pixel too far right.** The rows begin in
  the column behind the picture.
  `CDDrawShadeBlit::BlitCopyMirrored`, `src/ShadeBlit/DDrawShadeBlit.cpp`
- **A mirrored object that is drawn translucent shows the background from two pixels further left.**
  The copy of the background is taken from the wrong place.
  `CDDrawShadeBlit::ConvertRowMirrored`, `src/ShadeBlit/DDrawShadeBlit.cpp`
- **A mirrored object that fades has the strength of whatever was drawn from the same picture
  before.** Only the blit that does not mirror hands the strength over.
  `CImage::BlitShadeMirror` and its two neighbours, `src/Wap/CImage.cpp`
- **An object that is both mirrored and upside down shows the wrong half when a side is cut off.** The
  clip is counted from the wrong side.
  `CImage::BlitShadeMirrorInvert`, `src/Wap/CImage.cpp`
- **When the screen closes to black in a circle, bits of the picture stay to the right of the middle
  until the end.** The rows outside the circle are cleared by pixels where bytes are wanted, so in
  16-bit color only their left half goes black.
  `CFaderLight::RenderFrame`, `src/FaderMgr/FaderLight.cpp`
- **The game can crash when another program takes the screen while it draws.** A surface that is lost
  gives no memory to draw to; several drawing functions do not ask, and the answer that it was
  restored is thrown away.
  `CDDrawShadeBlit::BlitCopyForward`, `src/ShadeBlit/DDrawShadeBlit.cpp`;
  `CDirectDrawSurface::RestoreSurface` and `ShadeRect`, `src/DDrawMgr/DIRSURF.cpp`
- **With `BrightnessPercent` under `[Menu]` in the attribute file set to 100, the background of the
  menu and the credits comes out in wrong colors.** 100 percent asks for the level behind the last one
  of the blending tables. Without the entry the game takes 50.
  `CDirectDrawSurface::ShadeRect`, `src/DDrawMgr/DIRSURF.cpp`
- **In 256 colors no screenshot is saved.** The bitmap writer wants a palette, and the only caller has
  none to give.
  `CDirectDrawSurface::SaveBmp8`, `src/DDrawMgr/FileImage.cpp`; `SaveScreenshot`,
  `src/Gruntz/Tools.cpp` (the caller is not marked)

## Files of a level maker

- **A level whose map is smaller than the view shows garbage or crashes.** The view is pushed to a
  negative position, and tiles are read from in front of the map.
  `CPlane::UpdatePlaneViewRect`, `src/Wwd/Plane.cpp`
- **A plane whose tiles are not square is drawn wrong.** The height of a row is worked out from the
  width of a tile.
  `CPlane::SetTileSize` and `InitGeometry`, `src/Wwd/Plane.cpp`
- **A plane that takes its tile size from its pictures crashes the game when the picture set is
  missing.** The set that was not found is used all the same.
  `CPlane::Read`, `src/Wwd/Plane.cpp`
- **A BMP whose width is no multiple of 4 comes out slanted, and so does a PCX of odd width.** The
  filling at the end of the rows is taken for pixels.
  `CDirectDrawSurface::InitBmp` and `InitPcx`, `src/DDrawMgr/FileImage.cpp`
- **A palette taken from a BMP has the wrong colors.** The color table is read twice, and the second
  time it is the start of the picture.
  `CDDPalette::LoadBmp`, `src/DDrawMgr/DIRPAL.cpp`
- **A run-length coded PID without a palette of its own crashes the game in 16-bit color.** Its colors
  are looked up in the palette it does not have.
  `CDDrawShadeBlit::Build`, `src/ShadeBlit/DDrawShadeBlit.cpp`
- **An animation file without a single step crashes the game.** The first step is used without asking
  whether there is one.
  `CAniAdvanceCursor::SetAnimation`, `src/Wwd/AniAdvanceCursor.cpp`

## Sound and music

- **A voice file that was saved with extra information in front of the sound is not played.** Chunks
  that the reader does not know are not stepped over.
  `SoundStream::ParseWave`, `src/Dsndmgr/DSndMgSR.cpp`
- **A voice file with another rate or sample size than the first one plays too fast, too slow or as
  noise.** The game has two voice buffers, and each keeps the format of the first file it played.
  `StreamVoice::SetSource`, `src/Dsndmgr/DSndMgSR.cpp`
- **A sound whose buffer another program has taken stays silent.** The answer of DirectSound is
  compared away before it is looked at, so the buffer is never restored.
  `CDirectSoundBuffer::Play`, `src/Dsndmgr/DSndMgr.cpp`
- **A sound that fades can jump a little louder first.** The volume is read back in whole decibels, so
  95 percent counts as 100.
  `ConvertVolumeToPercent`, `src/Dsndmgr/DSndMgr.cpp`
- **Music that was paused can start again after a screen fades.** The fade pauses the music and resumes
  it. A pause of music that stands still is not counted, so that one resume starts it.
  `CMidi::Pause`, `src/MidiMgr/Midi.cpp`

## Saved games, movies and the window

- **After a saved game is loaded, animations that had come to their end do their last step once more,
  with its sound.** The state is read and then set back.
  `CAniAdvanceCursor::Deserialize`, `src/Wwd/AniAdvanceCursor.cpp`
- **When the window is closed during a movie, the game goes on without a window and has to be ended
  by force.** The movie player takes the message that ends the game out of the queue.
  `CSmackMgr::Play`, `src/SmackMgr/SmackMgr.cpp`
- **A command line of 128 characters or more can crash the game at the start.** It is copied into a
  shorter block without a test.
  `CGameApp::Init`, `src/Wap32/GameApp.cpp`
