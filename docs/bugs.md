# Bugs in the original game

[Project documentation](README.md) | [Source markers](matching/comment-markers.md)

The source keeps the original game's mistakes and marks each one with a
comment that starts `Retail bug:`. This page lists the ones you can notice
while playing or making levels. To see the rest:

```sh
grep -rn "Retail bug:" src include
```

## Gruntz, toolz and powerupz

- **A selection with Ctrl can crash the game.** If you hold Ctrl and drag a
  frame over a grunt that is selected already, it is selected a second time.
  When it dies, only one of the two goes, and your next order follows the
  other one to no grunt at all. (`SelectGrunt`,
  [GruntMgr.cpp](../src/Gruntz/GruntMgr.cpp))
- **A ghost that takes another powerup stays transparent.** Only the end of
  the ghost itself makes a grunt solid again, and that never comes then.
  (`GiveItem`, [Grunt.cpp](../src/Gruntz/Grunt.cpp))
- **A ghost can become solid too early.** Anything that gives the grunt its
  colour again also takes the transparency away. (`SetColor`,
  [Grunt.cpp](../src/Gruntz/Grunt.cpp))
- **The sign above a grunt shows the wrong powerup** when it takes a second
  one before the first has run out. (`CreatePowerupSprite`,
  [Grunt.cpp](../src/Gruntz/Grunt.cpp))
- **The sound of a powerup stops for good** when its grunt leaves the view. It
  does not start again when the grunt comes back. (`PostprocessState`,
  [GruntBehavior.cpp](../src/Gruntz/GruntBehavior.cpp))
- **Walking gruntz hardly ever say anything.** The game wants a whole number
  of seconds on a clock that grows by the length of a frame, and that happens
  only by chance. (`Moving`,
  [GruntBehavior.cpp](../src/Gruntz/GruntBehavior.cpp))
- **A grunt ready to strike does not turn.** In this stance it keeps looking
  the old way, although it already faces the new one. (`SetDirection`,
  [Grunt.cpp](../src/Gruntz/Grunt.cpp))
- **A grunt with a toy picks the animation that does not fit** in the time it
  has left. Two cases are exchanged. (`SetUsingToy`,
  [GruntBehavior.cpp](../src/Gruntz/GruntBehavior.cpp))
- **Boomerangs fly through gruntz.** While a grunt that was hit before is in
  the way, the ones behind it are not hit. (`ScanTargets`,
  [Projectile.cpp](../src/Gruntz/Projectile.cpp))
- **Nobody gets the kill when a grunt blows itself up.** The explosion names
  its player, but the grunt's own death does not. (`UsingBomb`,
  [GruntBehavior.cpp](../src/Gruntz/GruntBehavior.cpp))
- **The resurrection spell works further to the left and up** than to the
  right and down. The puddles on the last two sides of its area stay where
  they are. (`RessurectGruntzInRadius`,
  [GruntMgr.cpp](../src/Gruntz/GruntMgr.cpp))
- **The view keeps following a grunt that is no longer selected** if you
  select something else or nothing while the camera is tied to it.
  (`DeselectAllGruntz`, [GruntMgr.cpp](../src/Gruntz/GruntMgr.cpp))
- **Losing a piece of the warp stone can cost you another one.** If its
  carrier dies while the piece is still flying to the status bar, the last
  piece of an earlier level is taken away in its place. (`LostWarpStone`,
  [GruntMgr.cpp](../src/Gruntz/GruntMgr.cpp))
- **Hazards do nothing in the first column and the first row of the map.** The
  search for a grunt in their area starts one tile outside the map, and there
  it ends at once. (`FindGruntInArea`,
  [GruntMgr.cpp](../src/Gruntz/GruntMgr.cpp))

## The computer players

- **They start a chase on a way they cannot walk.** The first way towards an
  enemy can go over spikes, switches and water: what has to be avoided is
  handed over in the wrong place. (`PursueNearbyEnemy`,
  [BattlezAttackStep.cpp](../src/Gruntz/BattlezAttackStep.cpp))
- **They get the next item at once** after a tool that was waiting in the
  queue. The clock for the next one is not started. (`Update`,
  [CompConAI.cpp](../src/Gruntz/CompConAI.cpp))
- **All their defenders get a brick at the same time,** although no more than
  two gruntz are to carry one. (`GiveRandomResource`,
  [CompConAI.cpp](../src/Gruntz/CompConAI.cpp))
- **They always send the same idle grunt.** The game draws a random one and
  then begins with the first all the same. (`PickRandomIdleUnit`,
  [CompConAI.cpp](../src/Gruntz/CompConAI.cpp))
- **They walk to one tile, not around it.** The game draws two random numbers
  for the place and throws them away. (`RerouteIdleUnit`,
  [CompConAI.cpp](../src/Gruntz/CompConAI.cpp))
- **They do not use the lower part of a map that is higher than wide.** The
  rows are held against the width. (`ClaimTilesAround`,
  [CompConAI.cpp](../src/Gruntz/CompConAI.cpp))
- **They can send a grunt to a switch that it cannot reach.** The way is
  searched with the tool of the grunt that asks for help.
  (`SendTeammateToSwitch`, [CompConAI.cpp](../src/Gruntz/CompConAI.cpp))
- **A new route can freeze the game.** When a grunt of theirs changes its way,
  the loop that gives back the old one never moves on. (`RouteUnitToGoal`,
  [CompConAI.cpp](../src/Gruntz/CompConAI.cpp))
- **Their defenders stay where a chase ends.** The way back to the post is
  found and then deleted. (`StepDefenderUnit`,
  [BattlezDefenderStep.cpp](../src/Gruntz/BattlezDefenderStep.cpp))
- **Their thieves can steal nothing** and never try again. This happens when
  the victim loses its tool while the thief is on its way. (`UpdateToolThief`,
  [GruntToolThiefStep.cpp](../src/Gruntz/GruntToolThiefStep.cpp))
- **Brick layers and diggers see less to the right and down.** The last column
  and row of their radius are left out. (`UpdateBrickz`, `UpdateShovelz`,
  [GruntBrickzStep.cpp](../src/Gruntz/GruntBrickzStep.cpp),
  [GruntShovelzStep.cpp](../src/Gruntz/GruntShovelzStep.cpp))
- **Defenders, thieves, diggers and brick layers do not cry out** when an
  enemy comes, unless one is near them from the start. (`UpdateDefender`,
  `UpdateToolThief`, `UpdateToyThief`,
  [GruntDefenderStep.cpp](../src/Gruntz/GruntDefenderStep.cpp),
  [GruntToolThiefStep.cpp](../src/Gruntz/GruntToolThiefStep.cpp),
  [GruntToyerStep.cpp](../src/Gruntz/GruntToyerStep.cpp))

## Battlez and multiplayer

- **Curses never end in multiplayer.** The random colours of the gruntz stay
  until the end of the game, and the music of the level does not come back
  after a shaking screen or random colours. (`DrawGameFrame`,
  [Multi.cpp](../src/Gruntz/Multi.cpp))
- **A megaphone works for the wrong player.** It starts the machine of the
  player at each computer, whoever has picked it up. (`GiveItem`,
  [Grunt.cpp](../src/Gruntz/Grunt.cpp))
- **The winner does not celebrate.** The fourth player's warlord does, and
  only if that player is still in the game. (`Update`,
  [GruntMgr.cpp](../src/Gruntz/GruntMgr.cpp))
- **Who enters a fortress depends on the order of the players.** One grunt of
  the owner at the entrance keeps out every player behind the owner in the
  list, but none in front. (`Idle`,
  [FortressLogic.cpp](../src/Gruntz/FortressLogic.cpp))
- **Mixed starting places tear a team apart.** Gruntz that stand on the map
  and warp stone pads are left out, so they belong to another player than the
  fortress beside them. (`RandomizePlayerAssignments`,
  [Play.cpp](../src/Gruntz/Play.cpp))
- **You can give one chip to several gruntz in multiplayer,** if you click
  quickly and a little beside them. (`OnLButtonDown`,
  [Play.cpp](../src/Gruntz/Play.cpp))
- **The page of statistics shows the wrong flags** as soon as two players have
  captured one: every player gets the sum. The warp stone victory is counted
  for the next player, and for the fourth one as a tool.
  (`CountAllFlagCaptures`, `Update`,
  [StatsMgr.cpp](../src/Gruntz/StatsMgr.cpp),
  [GruntMgr.cpp](../src/Gruntz/GruntMgr.cpp))
- **Accents at the end of a chat message are cut off.** The game takes the
  letters for spaces. (`SendChatMessage`,
  [Multi.cpp](../src/Gruntz/Multi.cpp))
- **A long chat message can crash the game,** yours or somebody else's.
  (`AppendEditLine`, [Multi.cpp](../src/Gruntz/Multi.cpp))
- **A percent sign in the name of a custom level** stops the other players
  from finding it. (`SendGameSettings`, [Multi.cpp](../src/Gruntz/Multi.cpp))
- **A multiplayer game without other human players has no music.**
  (`WaitForOtherPlayers`, [Multi.cpp](../src/Gruntz/Multi.cpp))
- **A damaged or foreign packet can crash the game.** The length it names and
  the number of the player in it are believed. (`ProcessMsg`,
  `ProcessMessage`, [MultiPlayer.cpp](../src/Gruntz/MultiPlayer.cpp),
  [MultiMgr.cpp](../src/Gruntz/MultiMgr.cpp))
- **The window before a multiplayer game can stay open and dead** after the
  session has ended. (`OnUpdate`,
  [MultiStartDlg.cpp](../src/Gruntz/MultiStartDlg.cpp))
- **You cannot change your own name in the Battlez window.** "Human" is the
  first choice of your own list and is taken for "none". (`DoDataExchange`,
  [BattlezDlg.cpp](../src/Gruntz/BattlezDlg.cpp))
- **The Battlez window can offer a level that it cannot start.** This happens
  when the custom level you used last is gone. (`DoDataExchange`,
  [BattlezDlg.cpp](../src/Gruntz/BattlezDlg.cpp))

## Levels and the editor's data

- **Levels of more than 121 tiles can crash the game.** They have no minimap,
  and a click in the middle of its place divides by zero. (`Draw`,
  [MiniMap.cpp](../src/Gruntz/MiniMap.cpp))
- **The right and the lower edge of the minimap** lead to a tile outside the
  level. (`ScreenPointToCell`, [MiniMap.cpp](../src/Gruntz/MiniMap.cpp))
- **A checkpoint with a full list of 24 switches never opens,** and neither
  does a trigger with several switches. (`IsEverySwitchDown`,
  [TileTriggerSwitchLogic.cpp](../src/Gruntz/TileTriggerSwitchLogic.cpp))
- **A trigger under a giant rock changes into the wrong tile.** Its tile is
  read from the place with row and column exchanged. (`AddObjects`,
  [Play.cpp](../src/Gruntz/Play.cpp))
- **A guard point of a player above 3** is not skipped. It takes the flag of
  the guard point in front of it. (`AddObjects`,
  [Play.cpp](../src/Gruntz/Play.cpp))
- **An object that falls into a hole makes a splash.** Rocks and other things
  from an object dropper do not vanish there as a projectile does.
  (`Dropping`, [ObjectDropper.cpp](../src/Gruntz/ObjectDropper.cpp))
- **Rolling balls destroy one kind of arrow.** The arrow that sends a grunt on
  in its own direction crumbles into water under a ball. The other arrows do
  nothing. (`StepOnTile`, [GruntMgr.cpp](../src/Gruntz/GruntMgr.cpp))
- **The water in the first column does not notice new bridges and holes.** A
  grunt with a spring is let over it, or stopped at it, as it was before the
  change. (`ComputeCellFlags`, [Brickz.h](../include/Gruntz/Brickz.h))
- **A UFO looks like a rain cloud after its first stop.** (`Pause`,
  [HazardLogic.cpp](../src/Gruntz/HazardLogic.cpp))
- **The title of a custom level can be wrong.** It is cut at the first dot of
  the whole path, so a folder with a dot in its name is shown instead. A
  percent sign or a very long path can crash the game. (`DrawLevelInfoText`,
  [Play.cpp](../src/Gruntz/Play.cpp))
- **A conversion or a deathtouch under a rock makes the game stop for a
  moment** when it is taken. Its pictures are not loaded with the level.
  (`LoadRequiredCharacterAssets`, [Play.cpp](../src/Gruntz/Play.cpp))

## Saved games

- **"Game Quickloaded successfully." comes too early.** A quick load shows it
  before it has started, and also when it fails. (`DoQuickLoad`,
  [GruntzMgr.cpp](../src/Gruntz/GruntzMgr.cpp))
- **The sounds are too loud or too soft after loading.** Only the looping ones
  take the volume of the saved game. (`Load`,
  [GruntzMgr.cpp](../src/Gruntz/GruntzMgr.cpp))
- **The window about a saved game keeps the computer busy** when there is no
  picture of the level. (`SaveMgr_InfoDlg`,
  [SaveGameDialogs.cpp](../src/Gruntz/SaveGameDialogs.cpp))

## Menus and the status bar

- **The options turn your volumes down.** Music and scroll speed cannot be
  higher than 91 there, sound and voices not higher than 71. If they are, a
  look at the options and OK is enough to lower them. (`InitScrollBar`,
  [Config_Audio.cpp](../src/Gruntz/Config_Audio.cpp))
- **The choice of effects is forgotten.** At every start the game reads the
  setting for high detail in its place. (`Setup`,
  [GruntzMgr.cpp](../src/Gruntz/GruntzMgr.cpp))
- **The default settings leave "disable movies" as it is.** (`ResetDialog`,
  [AdvancedOptions.cpp](../src/Gruntz/AdvancedOptions.cpp))
- **A toy in the small menu beside a grunt can light up without working.** The
  place that answers the click is two pixels higher and four further to the
  left. (`GetAction`, [ActionOptions.cpp](../src/Gruntz/ActionOptions.cpp))
- **The button of a question on the status bar stays lit** if the mouse goes
  straight to another button. (`OnMouseMove`,
  [GruntzStatusBar.cpp](../src/Gruntz/GruntzStatusBar.cpp))
- **Goo is lost in the well.** What you bring while the well is still rising
  takes the place of what was flowing in. (`AddWellGoo`,
  [GruntzStatusBar.cpp](../src/Gruntz/GruntzStatusBar.cpp))
- **Going back through the players goes forward,** and behind the fourth one
  the status bar shows gruntz that do not exist. (`CycleMultiplayerPlayer`,
  [GruntzStatusBar.cpp](../src/Gruntz/GruntzStatusBar.cpp))
- **A click on the face in the chat box reaches the level** when the status
  bar is on the left. (`HitTest`, [ChatBox.cpp](../src/Gruntz/ChatBox.cpp))
- **"World Completed!" appears for a single level** if you switch to another
  program and back on the page with your results. (`UpdateText`,
  [BootyState.cpp](../src/Gruntz/BootyState.cpp))
- **Old cheats come back.** A cheat with a last month works again in every
  later year until that month. (`AddButeCheatz`,
  [CheatMgr.cpp](../src/Gruntz/CheatMgr.cpp))
- **NOMOVIES and LOAD: on the command line do nothing.** A long name after
  LOAD: can even crash the game. (`Setup`,
  [GruntzMgr.cpp](../src/Gruntz/GruntzMgr.cpp))

## Graphics, sound and the engine libraries

- **The picture can stay broken after you switch back to the game.** If one
  attempt to restore the graphics fails, the game never tries again.
  (`RestoreGameGraphics`, [GruntzMgr.cpp](../src/Gruntz/GruntzMgr.cpp))
- **The background of a level jerks behind the camera.** It moves only in
  steps of its own, and what the camera does between two of them is lost.
  (`ScreenPos_Update`, [ScreenPos.cpp](../src/Gruntz/ScreenPos.cpp))
- **The loading bar and the messages miss their last column and row.**
  (`LayerBlitFrame`, [Tools.cpp](../src/Gruntz/Tools.cpp))
- **The stars in the menu twinkle without a pause.** The random time between
  two of them is put where nobody reads it. (`Wait`,
  [VisualAndMarkerLogic.cpp](../src/Gruntz/VisualAndMarkerLogic.cpp))
- **Ambient sound is silent at 6 to 15 percent** and can be heard at 1 to 5.
  (`SetVolume`, [AmbientSound.h](../include/Gruntz/AmbientSound.h))
- **Some ambient sounds are missing for a while** after the sound has been
  switched on, or the game comes back from another screen. (`Update`,
  [AmbientSoundMgr.cpp](../src/Gruntz/AmbientSoundMgr.cpp))
- **Powerups hum with the sound switched off.** (`StartLoopingPowerupSound`,
  [Grunt.cpp](../src/Gruntz/Grunt.cpp))
- **A voice that is set to 0 percent is still heard,** one time in 101.
  (`PlayGruntVoice`, [VoiceMgr.cpp](../src/Gruntz/VoiceMgr.cpp))
