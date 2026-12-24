# Bugs in the original game

Mistakes in the original exe itself, collected as the list of fixes for the `enhanced` branch. The source in `recon/` and
`master` keeps them: do not fix them there. Mistakes of the reconstruction do not belong in this file, and a
note that the exe disproves is taken out.

Collected on 2026-12-23 from the whole-tree review of 2026-12-08, the recon notes, the fixes already made in `enhanced`
and earlier sessions.

**Evidence.** Unless an entry says otherwise it was read from the exe's code or data, and nobody has seen it go wrong in a
running game. "Seen" means seen in a run of the original, "reported" means that the user saw it there.

**Before fixing one:** check that it can happen and that the fix does not change handling, AI or race results by accident.
Many entries in part 2 change the balance of the game, so each is a decision, not only a correction.

**Contents**

1. Already fixed in `enhanced`
2. Gameplay, AI and weapons
3. Menus, HUD, text and input
4. Memory: past the end, uninitialised, leaked
5. Engine, sound, network and threads
6. Null pointers
7. The rest of the review's notes
8. CRI library
9. Not settled

**Not fixed yet, and seen:** the jets' afterburner flames in race 0,2 strobe unless the game runs at a steady 60 fps (or about 24).
Seen with the original's timing in our build; the original itself was not tested. See `docs/UncappedFrameRate_Status.md` in
`enhanced`.

Parts 2 to 5 are the readable list. Parts 6 to 8 hold the review's notes, so many mistakes
appear in both. Of its 351 notes, 17 turned out not to be bugs of the original and are not listed.

## 1. Already fixed in `enhanced`

| Bug | Where | Evidence | Commit |
|---|---|---|---|
| A stunt input sticks and plays on the next jump: the copy leaves out the current ramp index (+0x8C), so a stunt queued at a transform is never cleared | `SlBarrelRoll::CopyFrom` 0x004B5BD0 | reported | ba23ed2 |
| A stunt queued in a drifting plane keeps its turned direction | plane stunts | code | 9d939a4 |
| Lens flare size and brightness follow the resolution | `SeLensFlareNode.cpp` | reported | 87549a8 |
| Lens flare drawn away from the sun until its matrix updates | `SeLensFlareNode.cpp` | code | 91b1ca4 |
| Lens flare flickers or hides when the GPU is more than a frame behind: an answer not back yet counts as hidden | `SeLensFlareNode.cpp` | seen in `enhanced` only | 12bc5fd |
| With vsync off the 60 fps cap runs at about 55, and the game slows down with it | present limiter | measured in our build | 5cc1657 |
| Ambient occlusion shows a checkerboard with motion blur off: its blur follows the motion blur setting | SSAO task | reported | b8926e0 |
| Stale shadows on trees and walls in the split-screen countdown | world shadow split | code | 8a61bad |
| `modellevel` 1 and 2 do the same | `GameDataLoader` | code | 13ce2cc |
| `waterlevel` and `texturelevel` do nothing | settings | code | 0e8e144 |
| `<refresh>` is read and never used | settings | code | 59d24af |
| A change of only the alpha reference is never sent | render states | code | 3145707 |
| The first scene is overexposed | tone mapping | code | 0991d92 |
| The render thread waits 2 to 6 ms a frame for the GPU to read the luminance | `SlSceneTonalBloomColourGradingTask.cpp` | measured in our build | 16f8b6c |
| Menus flash white when the GPU is two or more frames behind | tone mapping | seen in `enhanced` only | d7fef94 |
| Null writes while the graphics device is lost: `Lock` gives no memory and many callers write anyway | texture, vertex and index streams | seen in `enhanced` only | cc41bb1 |
| `WaterManager::AllocTask` has no lock, though two threads write tasks | `WaterManager` | seen in `enhanced` only | cc41bb1 |
| Water buffers freed while the water thread may still draw with them | `Water13Renderable_OnUnregisterData` | seen in `enhanced` only | cc41bb1 |
| Crash at 0x00817BD5 while booting: a finished file read with no resource entry stores `m_failed` through null. A rare race: crashes at 0.40, 0.48 and 0.55 s, then no hit in some 40 runs | `ResourceLoadEvent::OnEvent` 0x00817B30 | **seen** | `ResourceHandlerGeneric.cpp` |
| Camera name copies 32 bytes whatever its length | `SlCameraBase` 0x004BE684 | code | `SlCameraBase.cpp` |
| Division by 0 with an occluder size of 0 | `SeInstanceLensFlareNode::TestOcclusion` 0x00533840 | code | `SeLensFlareNode.cpp` |
| Heap overflow when a friends leaderboard brings back more than 101 rows | `NetBoardsReadFriends::OnEntriesDownloaded` 0x004ED190 | code | 2026-12-23, "fix first" |
| Null read when a network message names a racer that is not there | `Race_GameTypeBarriers::BarrierCollision` 0x007AA85E | code | 2026-12-23, "fix first" |
| A lobby name over 55 characters from another machine is written past its buffer, in the whole read and in the single property's | `NetMatchOptionsState::Read` 0x004709D6 and its property read | code | 2026-12-23, "fix first" |
| Taking a point off a spline moves too many bytes, past the array | `SeInstanceSplineNode::OnChildRemoveFromGraph` 0x00572C40 | code | 2026-12-23, "fix first" |
| Tilt picks a negative spawn point. One sent by an original host is ignored too | `Race_GameTypeTilt::HostUpdate` 0x007943CB, `Spawn` | code | 2026-12-23, "fix first" |
| The loop over a peer's players never ends | `RankedMatchSort::RankSort` 0x00817C97 | code | 2026-12-23, "fix first" |
| The reaction count reaches 9 for an array of 8 | `RacerReactionService::RequestReaction` 0x007C0DA1 | code | 2026-12-23, "fix first" |
| Null write when a fifth peer joins a party | `NetParty::OnNewPeer` 0x004863DB | code | 2026-12-23, "fix first" |
| The results' stickers are compared with memory nobody wrote: the racer with the highest value is now taken. With more than five new stickers the pick never ran and entry 0xFFFFFFFF was read (seen in the source only, not checked against the exe) | `RewardProcessing::FindInterestingStuff` 0x008C2668 | code | 2026-12-23, "fix first" |
| The chapter unlock waits for the animation of a name nobody wrote | `cWorldTourChapterSelect::PreUpdate` | code | 2026-12-23, "fix first" |
| Positions 3 to 5 index tables of 3 rows. That row is hidden and `Update` passes on only left and right, so no way to reach it was found; `Navigate` and the touch areas no longer allow it | `cMatchMakingMenu::Navigate` 0x0085FB10 | code | 2026-12-23, "fix first" |
| Light-set blending: the update changes a `std::map` that the render thread searches, with no lock on the update's side | `LightSetInfo::ForceLightSet` 0x00865740, `UpdateLightSetAnims` 0x008659C0 | code | 2026-12-23, "fix next" |
| The lobby's search for a free track never tries the last one and hangs if only that is free. It now also ends when no track is free, by letting recent ones in | `cLobby::GenerateNextPlayListIndexes` 0x00842CF5 | code | 2026-12-23, "fix next" |
| Heap overflow when the menu texture list shrinks from over 1024 entries | `t2DSysMap::ReAlloc` 0x004A1833 | code | 2026-12-23, "fix next" |
| The mini map's noise draws from the gameplay random numbers on the render thread. It has its own now | `MiniMapInstance.cpp` | code | 2026-12-23, "fix next" |
| A brake distance is stored with no test of the capacity | `CarRollingRoad::DoRollingRoad` 0x004D8D42 | code | 2026-12-23, "fix next" |
| Menu titles with many spaces overflow the stack | `cMenuHelper::SetDetails` 0x0074D0C9 | code | 2026-12-23, "fix next" |
| `used[10]` is indexed by the caller's count | `HUDObject_NameTagGroup::SetParams` 0x00713616 | code | 2026-12-23, "fix next" |
| Division by 0 in Versus with no AI racers. The rounds now wait for an opponent, so with none the race has no rounds | `Race_GameTypeVersus::InitVersusRacers` 0x007698E0 | code | 2026-12-23, "fix next" |
| A tilt sensor's name is the format string of a `sprintf` with no limit | `SlTiltSensor_Platform::StoreSensorProperty` 0x0061584A | code | 2026-12-24, "clear intent" |
| A car index equal to the list's size gets through | `RaceApp_FrontEndManager::UpdateMenu_StartGame` 0x00660FF0 | code | 2026-12-24, "clear intent" |
| A touch batch is read as far as there are touches held, and the wrong touch's flags are used | `SlTouchPad_Platform::UpdateTouchDatabase` 0x0061312B | code | 2026-12-24, "clear intent" |
| Touch slots 10 to 14 of arrays of 10 | `SlTouchPad_Platform` 0x00612B3A, 0x006128E0 | code | 2026-12-24, "clear intent" |
| A format that ends in `%` is read past its end | `SlStringT::IntSprintf` 0x00604624 | code | 2026-12-24, "clear intent" |
| The Reaction row of the animation table has no end mark and runs on into the next row | `AnimationManager::CreateAnimStateDefsFor` 0x007D3D10 | code | 2026-12-24, "clear intent" |
| The water's ring of 256 quads has no test for full. It is a list now, visited each time it is full | Water quad visitor 0x00464BD6 | code | 2026-12-24, "clear intent" |
| The index wraps on an empty axis | `SAPEndPointArray::InsertManySpaces` 0x00433FD3 | code | 2026-12-24, "clear intent" |
| Unregistering resource data uses the next chunk's offset and reads a header past the last chunk | `SlResourceDatabase_UnregisterData` 0x006274D1 | code | 2026-12-24, "clear intent" |
| A second reward scene of an array of one | `GameState_ShowRewardEarned::OnUpdate` 0x00822722 | code | 2026-12-24, "clear intent" |
| Half of the random picks are before the candidates, and none to pick from divides by 0 | `Race_GameTypeKnockout::GetNextVictimId` 0x00796907 | code | 2026-12-24, "clear intent" |
| "No marker" is used as a segment index | `RacerPlaneUpListener::Update` 0x007D39CD | code | 2026-12-24, "clear intent" |
| Stream -1 is read when nothing plays | `GameEffectAnimation::Update` 0x007D88E0 | code | 2026-12-24, "clear intent" |
| Weapon icon -1 reads the word before the table | `HUDObject_NameTag` | code | 2026-12-24, "clear intent" |
| A place of -1 indexes the podium table | `CRacerView::Update` 0x008C1223 | code | 2026-12-24, "clear intent" |
| Up to 32 route segments are read with no wrap | `NovicePilotsAid::GetRouteMarkers` 0x007D4CD0 | code | 2026-12-24, "clear intent" |
| Index equal to the count gets through | `GameEffectsManager::SetScreenPortalValue` 0x006EAD50, `TriggerScreenSplash` | code | 2026-12-24, "clear intent" |
| The same | `GameDatabase`, the racer by its index 0x006D9460 | code | 2026-12-24, "clear intent" |
| A cell past the grid | `SeGiInstanceVolume::WorldPositionToGridIndex` 0x005123A0 | code | 2026-12-24, "clear intent" |
| `size() - 1` wraps on an empty list | `cCharacterSelectMulti::UpdateStats` 0x00849E78, `cPartyPlayNoneGPTrackSelect` 0x0086C330 | code | 2026-12-24, "clear intent" |
| No test of the track index | `cSingleRaceTrackSelect::SetTrackNewToFalse` 0x008794B0, `cPartyPlayTrackSelect`, `cTimeAttackSelect`, `cLoadingScreen::OverrideTAInfoOffline` 0x008DAE40 | code | 2026-12-24, "clear intent" |
| The time attack menu takes a downloaded track's cell for the track: the mirrored version shows the next track's island, or reads past the list | `cTimeAttackSelect::GetSelectedTrack` 0x00873B80 | code | 2026-12-24, found in the re-check |
| The leaderboard goes on with record -1 | `cTimeAttackSelect::LeaderboardUpdate` 0x00875870 | code | 2026-12-24, "clear intent" |
| Entry -1 when there are no racers | `Race_GameTypeRace::UpdateCurrentPositions` 0x00763FE0 | code | 2026-12-24, "clear intent" |
| Taking an entry out reads one past the last and skips the next | `DrawEventsOnScreen::Update` 0x0080E564 | code | 2026-12-24, "clear intent" |
| Level 3 of 3 effects | `WeaponEffect_IceCannon` 0x007F4FFC | code | 2026-12-24, "clear intent" |
| A string assigned or joined to a part of itself reads the buffer after it is freed | `SlStringT::IntAssign` 0x0060342F, `IntConcat`, `SetSubString` 0x00604022 | code | 2026-12-24, "clear intent" |
| One of two deleted window lists keeps its pointer | `SeWindowManager::DestroyActiveWindows_Task` 0x0055DFA4 | code | 2026-12-24, "clear intent" |
| Goes on after destroying itself | `SlDecompBatch_MuxFile::Event` 0x00418570 | code | 2026-12-24, "clear intent" |
| An array is freed as a single object | `cTimeAttackSelect::SetupSpectreMetaData` 0x00872762 | code | 2026-12-24, "clear intent" |
| With no vertices the box is stack rubbish | `SlCollShapeConvex::UpdateAABB` 0x00436ED0 | code | 2026-12-24, "clear intent" |
| Members are sent or used unset | `NetMessage_EvadeWeapon` 0x007FB350, `NetMessage_RacerEvent` 0x007079F0, `NetMessage_RacerCollision`, `PursuitVehicle`, `AudioQueueEntry` | code | 2026-12-24, "clear intent" |
| After a skipped start marker, distances and nodes go to different pairs | `LightSetInfo::InitLightSetAnims` 0x008664F0 | code | 2026-12-24, "clear intent" |
| The render thread reads the live camera for the vapour trails. It uses its own copy now | `SeInstanceNodeVapourTrail::GenerateVerts` | code | 2026-12-24, "clear intent" |
| Empty chain slots shift by -1 | `Race_GameTypeConga::ResetCounters` 0x00783DC3 | code | 2026-12-24, "clear intent" |
| A memory pool with no blocks is written without end | `SlMemoryManager_SmallBlockElement::Clear` 0x0041F001 | code | 2026-12-24, "clear intent" |
| Shifts by 32 and more | `SumoNetStats_SendNextTest` 0x00484689, `SlInputDevice` | code | 2026-12-24, "clear intent" |
| A struct and a pointer go to `%llx` in a log line | `SumoNetVoiceSteam.cpp` 0x004840D0 | code | 2026-12-24, "clear intent" |
| The transition's particles are tested by the flip's parent | `WeaponEffect_Flippy::StartTransitionPFX` 0x007D7980 | code | 2026-12-24, "clear intent" |
| Null pointers: 107 places | part 6 | code | 2026-12-24, "clear intent" |
| Film and sound library: 8 places | part 8 | code | 2026-12-24, "clear intent" |

## 2. Gameplay, AI and weapons

None of these is fixed in `enhanced`.

### Game modes

| Where | What is wrong | Likely fix |
|---|---|---|
| Drift Challenge, `ResetRacers` 0x0078F80C | Sets 0xC00 of the 0xC000 bytes of `m_passedGates[12][256]`: only the first three racers' gates are reset. | `sizeof(m_passedGates)` |
| Drift Challenge, `ScoringMoveService::HandleMessage` 0x007D035F | The third time bonus falls through to "golden axe captured" (0x007D06FF). | the missing `break` |
| Pursuit, `PopulateSetup` 0x00780901 | The exposed time range is `attackTimeMin - attackTimeMin`, always 0. | `attackTimeMax - attackTimeMin` |
| Pursuit, `MineCollisionRacer` 0x008953CC | Every touched mine is marked live, live or not. | set the bit in the live branch |
| World Tour, `WTChapterInfo::PopulateNode` 0x006D5FD8 | `IntCriteria1` is read five times, `IntCriteria2` to `5` never. | read each; check the data first |
| Capture the Chao, `InternalRayCast` 0x0076EB89 | Finds the hit at result `i` and returns the point of result 0. | `results[i].m_point` |
| Jet Set Tag, `ModeUpdate` 0x00778B5E | The nearest search compares height-weighted distances with an unweighted one. | keep the weighted distance |
| Jet Set Tag, `CreateEntities` 0x0077A331 | A tag marker takes its placement from the graffiti, not from itself. | the marker's own node, if it looks wrong |
| Fruit machine 0x006939E8 | Random picks use a signed char: half of them are negative and take its default case. | unsigned |
| Knockout, `UpdateLaps` 0x00795A90 | Sets `m_gameOverSent`, then tests it for 0: "game won" is never sent. | test before setting |
| Knockout, `UpdateMiniMapIcons` 0x00795B30 | The map pulse and the chase heading share one member. | a member of its own |
| Barriers, `AgeBarrier` 0x007AAA20 | A closing barrier scales from 0 to -1: it is mirrored, not shrunk. | `m_life - age` |
| Barriers, `SetupBarriers` 0x007AB500 | With more than three places the gap can be the middle one. | decide from the design |
| All-Stars Mechanic, `FixFault` 0x007AB950 | The weapons fault tests the steering fault's bit. | the weapons bit |
| Billy Hatchet, `OnPostIntegrate` 0x0079F110 | Stick X goes to "forward" and Y to "sideways" of `Ball::Move`. The names are guessed, so play it first. | maybe none |
| `RaceNetReplay::Rewind` 0x00701EA0 | Writes the earlier frame over the current one through a reference. | copy, or use a pointer |
| `RacerPlaneUpListener::Update` 0x007D39CD | Blending checks only the newer line's markers, and the older ones can be "none". | check both |
| `RacerCollisionListener` 0x007C4190 | The secondary game type's vehicle collision calls the primary's handler. | call the secondary's |
| `RacerCollisionResponseVehicleVehicle` 0x008D56DB | The second car's slowdown test uses the first car's clock. | `racerB` |
| `Racer::GetSlowdownStatMul` 0x006B84AB | A plane gets 1.0, and the plane curves go to modes past boat. | `== eDriveMode_Plane` |
| `Racer::OnMsg` 0x006C0AB9 | The electrify case compares with a hash it can never equal: time 1.0, severity 0. | the electrify hash |
| `Racer.cpp`, restore speed | The rudder's and the elevator's multipliers are swapped. | swap back; changes handling |
| `CarWheel::CalcTyreCurveAndForces` 0x004D3DE0 | The largest forward force uses the side friction, the largest side force the forward friction. | swap; changes handling |
| `RacerHandOfGod::UpdateRespotChecks` 0x007BC0B0 | Tests a speed (a square root) for `>= 0`, always true: the wrong-way timers are always cleared there. | a real threshold |

### AI

| Where | What is wrong | Likely fix |
|---|---|---|
| `BehaviourAIPlanePanza::UpdateSteeringTarget` 0x00833071, and the NiGHTS plane's | The route offset is multiplied by 0. (The NiGHTS version was not found by itself in the exe; it is probably folded into this one.) | a factor of 1, or leave out the term |
| `BehaviourAIPlaneTrack::UpdateSteering` | The flippy throttle factor is applied twice. | once |
| `BehaviourAIBoatArena` 0x00835313 | Point and racer targets fall through to "none" and are dropped. | the missing `break` |
| `BehaviourAICarArena` 0x00837FCA | The replan timer is set to 1.0 at every update and never runs down. | keep `left` until it runs out |
| `BehaviourAIBoatTrackLowLod::OnExit` | Calls the base class's `OnEnter` (0x008357E0). The car version calls `OnExit`. | `OnExit` |
| `NavRacingLineTracker` 0x004E2312, `cLobby` 0x00842CF5 | Random picks never take the last candidate. In the lobby the search may not end when only that one is free. | `% count` |
| `NavPath::GetNumNodes` | Always 0: the visitor never writes the count. | write it |
| `WeaponsBehaviourManager::Update` 0x00819A60 | The nearest human search stores a signed distance: one behind blocks all others. | `fabsf` |
| `AIProfile.cpp` | Shield and blast both read the "ShiledUse..." cells, and the UFO's times are the homing missile's (0x006FC589, 0x006FC61D). | read their own cells, if the sheet has them |

### Weapons

| Where | What is wrong | Likely fix |
|---|---|---|
| `WeaponTargetAquisition::IsBlockedForLockOn` 0x007F46F2, and the rocket's | `(mask & 0x40) == 1` is never true: all-star racers can be locked on to. | `!= 0` |
| Mine 0x0073AEC4, rocket 0x007DD780 | `(flags & 8) \| 0x200` is always true. | find the meant flags |
| `WeaponObject_Rocket::AllowCollision` 0x007DD58A | Both arms return 1: the speed threshold does nothing. | 0 in one arm |
| `WeaponLauncherManager::Update` 0x006F99A3 | Visits only the first `m_numPending` slots though removal leaves holes: a launch can be stuck. | visit all slots |
| `WeaponSetup_AllStar` | The all-star mine and blast never record their type or racer. | record for every kind |
| `WeaponEffect_Blast::UpdateEffect` 0x007F8260 | Uses the car's mass for boats and planes. | the current vehicle's |
| `WeaponObject_Shield::Update` 0x007E1D75 | The gloves' angle while drifting is worked out, then set to 0. | drop the store of 0 |
| `WeaponObject::ApplyFullWeaponEffect` 0x006C3EA0 | The hit direction is the racer's position. | a direction |
| `NetMessage_LaunchWeapon::SetParameters` 0x007FAEE0 | With no target the last target stays and is sent. | reset it |
| `TargetingSystem::IsBlockedBetween` 0x008B7BB0 | A hit up to 5 past the target counts as blocking, where 5 short of it looks meant. | `- 5` |

### Tuning data read wrongly

| Where | What is wrong |
|---|---|
| `stFrontEndExposedGlobals` 0x0068DFC0 | "StartSpeeed" goes into `m_postAnimationDelay`. |
| `BoostTypeDataStartLine::Serialise` 0x008B9316 | "AccelPressMax" goes into `m_accelPressMin`. |
| `HUDSetup::Serialise` 0x00803AE7 | "reticule_TargetSize" is read for the size and for the target size. |
| `AllStarSetup::Serialise` 0x006CF813, 0x006CF83C | "effectFadeOutSpeed" is read twice. |
| `BoatControlsSetup` 0x004BB7D2 | `ControlMapPower_WiiNunchuk` goes into the Wii Remote's slot. |
| `GameDatabase::UpdateLoading` 0x006E54E6 | The size of `VisualEffects.zml` overwrites that of the weapon effects. |
| `Track::InitPVS` 0x007353C4 | Never reads its file: no PVS is loaded. |

## 3. Menus, HUD, text and input

None of these is fixed in `enhanced`. Object and animation names are looked up by hash, so a wrong name does nothing,
silently. Compare with the menu files before correcting a name: the file may hold the same typo.

| Where | What is wrong |
|---|---|
| `cPartyPlayGameModeSelect` 0x00749125, `cMatchMakingMenu` 0x0085FC4C, `cPartyPlayNoneGPTrackSelect` 0x0086B449, `cPartyPlayMiniGameModeSelect` 0x0086DFB7 | "SLECT_RIGHT_END" for "SELECT_RIGHT_END". 14 uses in all, the others at 0x00749BDA, 0x00861140 and 0x0086F1D4. |
| `cOptionsController::SetupMenu` 0x008DD4D6 | "BUTON_POS_LOW" for "BUTTON_POS_LOW". |
| `cLobbyVote::SortOutHighlighters` 0x00870752 | "TRACK_VOTE\\\\HILITE_P2_1" and "_2" have two backslashes. |
| `cUnlockPopupHelper` 0x008BC690 | Shows the first character's picture for every unlocked character. |
| `cUnlockPopupHelper` 0x008BCF9C | Hides "CHAR_%d", but the objects are "CHARACTER_%d": unused slots stay. |
| `cPopupHelper` 0x00752AF9 | The end of the animation is its start ("ANIM_ON_START"). |
| `cPopupHelper` 0x007521EB | "OBJECT_%d_BOX" is passed as a `%s` argument, so `%d` stays in the name. |
| `ShinobiUI::UpdateDRC` 0x00790C9B | Hides player 3's mini map twice and player 4's never. |
| `cFriendsMenu::OverrideInfo` 0x0074E82D | From, start and end of an animation are all "ON". |
| `cCharacterSelectMulti` 0x00846908 | Tests "choosing a mod" twice. The second was probably "mod confirmed". |
| `cCharacterSelectMulti` 0x00851B48 | `virtualPad >= -1` is always true. Elsewhere it is `>= 0`. |
| `cFrontEndManager` 0x00694D95, 0x00694E18 | The winner pop-up's index is `player * 3` where the table steps by 5. |
| `cFrontEndManager` 0x00692669 | `% 100 == -1` is never true: the first pay-line branch is dead. |
| `cLoadingScreen` 0x008DB30E | Drops the mirrored staff ghost's racer and shows the other one. |
| `GameState_ShowResultsTimeAttack` 0x00827141 and the reward screen | The animation sequence is entered twice. |
| `cTimeAttackSelect::LeaderboardUpdate` 0x00875870 | With no record it goes on and asks for the ghost of record -1. |
| `cOptionsAudio::Finish` 0x008DEE80, `cOptionsController::Finish` 0x008DDA00 | Cancel and confirm do the same. |
| `PauseMenu::GetValue` 0x007251D0 | Masks with 0xFFFFF where the others use 0xFFFF. |
| `NovicePilotDetector` | "Revert" and "invert" toggle the same option. It may be meant. |
| `RacerMarkerService::UpdateNameTag` 0x00889D25 | The name tag's off-screen fade tests x twice and y never. |
| `HUDObject_GMTimer` | Tests the last time, not the new one: one frame late. |
| `CCallbackObject::Render` 0x0049C9E4 | Under a parent the corner colours are read as alpha, red, green, blue, not red, green, blue, alpha. |
| `Racer::OnMsg` 0x006C027D, 0x006C0D72 | The "disable" log line prints "Enable...". |
| `GameDatabase.cpp` | The failure text of the ReactionAnims sheet names "RacerVO" (from the source only). |
| `cFrontEndScene` | "Play_FE_Tile_Small" is listed twice. |
| `SlMouseTouchPad::UpdateTouchDatabase` 0x00619DE8 | A press takes its start y from the cursor's x. |
| `SlTouchPad_Platform` 0x00612ECA | Held time divides milliseconds by 1000000: 1000 times too short. |
| `SlTouchPad_Platform` 0x00612B3A | Accepts slots 0 to 14 for arrays of 10. |
| `SlKeyboard::GetKeyFriendlyName` 0x0061A63E, 0x0061A655 | The slash key is called "//", and International 2 to 4 share the names of other keys. |
| `SlGamepad::UpdateState` 0x00611E30 | An analogue test has an empty body: a clamp or store is missing. |
| `SumoPresence::Update` 0x0048D999 | `info == m_info;` compares where it should store: the presence data is never kept. |
| `SumoPlatformSupport.cpp` 0x0048D546 | The second test for "japanese" can never run. |

## 4. Memory: past the end, uninitialised, leaked

### Reads and writes past the end

| Where | What is wrong |
|---|---|
| `GameAudioManager::GatherResources` 0x006F4B81 | Lets surface 21 into arrays of 21. |
| `cFrontEndManager` 0x006934C2 | Reads `[1][6]` of a one-row table. |
| `SlFileProjectConfigLoader` 0x0060B590 | The terminator overwrites the last byte read, not the one after it. |
| `SlDebug_Format` 0x00605610 | One byte short: text is cut off. |
| `SumoFriendRecord` 0x0048E0BC | Copies 128 and 512 bytes from "NOT_SET". |
| `KSiffLoader`, `SlResourceDatabase` | Read the header of one chunk after the last. |
| `SlRenderer` `QueueFunctionTask` | Copies the payload's size rounded up. |

### Race end "lose" animation table: counts larger than the table

- **Where:** `AnimationStateRaceEndLose`, `Libraries/Race/Source/AnimationStateRaceEnd.cpp`, table
  `g_RaceEndLoseAnimHashes` (0x00BAB2B0; name guessed).
- **What:** the table has 11 entries. The constructor (0x0089EF90) and `UpdateAnimWeights` (0x0089F220) call
  `SetAnimTable` with the table and a count of 14. `OnEnter` (0x0089F190) passes 0x00BAB2D4, which is entry 9, with a
  count of 5, where 2 entries are left. Both counts go three words past the end.
- **What lies there:** the type descriptor of `AnimationStateRaceEnd` at 0x00BAB2DC: the address of the `type_info`
  vtable (0x00A5A694), 0, and the text `.?AV` (0x56413F2E).
- **Effect:** none found. Only `AnimationStateSelector::GetProbabilityStreamIndex` reads the table's entries. This state
  is made with `kSelectMode_Random` and its own `UpdateAnimWeights` picks from the stream list, so neither calls it. If it were
  called, a stray word would be compared with the streams' name hashes and match none.
- **In the source:** the counts 14 and 5 are kept, and the array holds the same three stray words as its last entries,
  so that the counts stay inside it.
- **Evidence:** read from the exe's code and data (2026-12-23); not observed in a running game.

### Leaked or freed wrongly

| Where | What is wrong |
|---|---|
| `GameDatabase::CleanUp` 0x006E5D66 | Frees 5 of the 6 versus characters and skips `m_RumbleData`. |
| `RaceHandler::ChangeNumberOfRacers` 0x006AAB29 | `delete[]` on memory from the game's allocator. |
| `SoundInput` 0x00488D89 | Every start makes a new ring buffer, and none is freed. |
| `NetCollidableList`, `cLicence`, `AIProfile` | The object array, the licence data and the zone lists are never freed. |
| `cCharacterLoader::Update` 0x008C97EB | One way back does not lower the count of pending loads. |

## 5. Engine, sound, network and threads

None of these is fixed in `enhanced`.

| Where | What is wrong |
|---|---|
| `NetParty::RemovePeer` 0x004862F2 | Lowers the count without moving the last peer into the hole: that peer is lost. |
| `SlCollisionRay` 0x00431364 | Uses `count != 0` as the number of cached hits, so only the first is used. |
| `SlCollisionRay` 0x00431A40, `SlCollisionRayGroup` 0x004C197A | Inserting a hit moves all results, not only the later ones: one is lost and one doubled. |
| `SlCollShapeBox::CreateBox(min, max, centre)` 0x0042C6D2 | Negative half extents. |
| `SlCollisionAlgorithmSphereTriangle` 0x0043DC51 | The nearest point on edge BC starts from A. |
| `SlModel_SkinVertices` 0x00427CA1 | All frame vectors of a vertex go to the same place. |
| `SlSceneTonalBloomColourGradingTask` 0x00633381 | `m_output` is overwritten: the FXAA choice does nothing there. |
| `SlSceneDeferredGIShadingTask` 0x0060E3B6 | The third GI vector is set to 0 every frame. |
| `SlSceneFogTask` 0x0064BFF0 | The two half angles come from different sources. |
| `VehicleModel` | The tank track's scroll never reaches the task that draws it. |
| `GameEffectBoat::Update` 0x00880270 | Points are packed, but read back by ripple number. |
| `SeInstanceNode::GetTimeStep` 0x00569014 | Without a parent it returns the time, not the step. |
| `SeDefinitionTimeLineEventNode` 0x00573780 | The end message's choices are added to the start message. |
| `SeWindowNode` 0x0054C343 | "Viewport_Right" is bound to the top. |
| `GameEffectDriftBoostParticles` 0x007F6685 | Tests for a kind of node that never occurs: affectors are never made. |
| Sound environment 0x004FA1A5 | Works out the strongest environment and does not store it. |
| `AudioOcclusionManager::Reset` 0x0080EA69 | Skips entry 0. |
| `SeLimbo::Empty` 0x00501570 | Skips the node after each one removed. |
| `RaceHandler::StopScenicCameras` 0x006AB797 | Tests a function's address: its call brackets are missing. |

**Threads.** The render thread reads some game memory without a lock: the entity visibility callback looks up the window's racer in
the live game. Read in the source, not seen to fail.

**Dead or harmless.** Thread priority "lowest" is never reached; `SecondaryScreenManager`, `Traffic` and the lobby's screen
width have branches that never run; `RacerEffects`, `SeMaterial`, `SeLight`, `SeParticleEmitter`, the trophy coins and the
Boost Challenge reaction do the same thing twice; `User.cpp` works out two awards and overwrites them; `RacerView`'s titles are
never read; the trail's draw count is 12 indices too long for each further segment, with no visible effect.

## 6. Null pointers

107 places read or write through a pointer that can be null. Most take the first racer, or racer `i`, when there are no
cars, or write to a buffer whose lock failed. Only `ResourceLoadEvent::OnEvent` was
seen to crash (part 1). Fix: test, then leave; done in `enhanced` on 2026-12-24 for all but the Panza spawner's.

About these tables:

- Line numbers are those of 2026-12-08. The function and the quoted code are the surer guide.
- **Evidence:** "read" = compared with the exe's code; "same code" = the event check found the function equivalent to the
  original's, this place not read by itself; "open" = not found in the exe.
- **`enhanced`:** "no" = its code is unchanged there; "?" = not compared, because the quoted code has changed or the file differs.

| Where | Note | Evidence | `enhanced` |
|---|---|---|---|
| `Animator.cpp:607`<br>`Animator::Create` 007B1130 | `definition` is 0 when SeNodeBaseFlag_DefinitionUnresolved is set (line 606), and `definition->GetName()` is called with no test | read | fixed |
| `Audio_AllStarMusic.cpp:265`<br>`AudioAllStarMusic::RequestStart` 00810210 | GetLeadingLocal() may return 0 (RequestStop checks it at line 135), but `leading->m_index` is dereferenced here without a check. | read | fixed |
| `BehaviourAIBoatArena.cpp:219`<br>`BehaviourAIBoatArena::UpdateSteeringTarget` 008352C0 | "Racer* const other" (line 218) is 0 when the index is out of range, but "other->GetPhysPosition()" is called on line 219 with no null test. | same code | fixed |
| `BehaviourAICarArena.cpp:257`<br>`BehaviourAICarArena::UpdateSteeringTarget` 00837F50 | `target = SlVec(other->GetPhysPosition());` dereferences `other`, which line 256 sets to 0 for an invalid index (`... ? 0 : RaceHandler::m_ppCar[index]`), with no null test. | read | fixed |
| `BehaviourRollingStartBoat.cpp:44`<br>`BehaviourRollingStartBoat::OnUpdate` 0082FF20 | `m_pBoostStart->Update();` in OnUpdate with no null test, while UpdateControls (line 65) and OnExit (line 134) test `m_pBoostStart`; `m_pBoostStart` is only set in OnEnter (line 107), so OnUpdate can run with it null (suspicion). | read | fixed |
| `BoatShadow.cpp:106`<br>`BoatShadowRenderable::Render` 008A3890 | `SlRenderState* const state = m_material->m_stateCount != 0 ? m_material->m_pStates : 0;` then `SlRenderStateManager::PushState(context, *state, 1);` dereferences it unchecked; the same unchecked `state->m_masks[0]` at line 445 (Create) when m_stateCount is 0 | same code | fixed |
| `CameoAttackerFollowTrack.cpp:160`<br>`CameoBehaviourAttackerFollowTrack::OnUpdate` 0082CEB0 | `CopyMatrix(world, animator->m_world)` dereferences `animator` (set from `held.Get()` at line 157) with no null test; the only null test on it is `if (animator != 0)` at line 170, and ResetAnimatorLocators line 89 treats the same pointer as nullable. **0082CFDD tests it, 0082CFEB reads it all the same.** | read | fixed |
| `cScoreBoards.cpp:192`<br>`ScoreBoardsBase::GetInfo` 008190A0 | GetInfo: for a board outside 0..2 `record` stays 0 (lines 179-190) and `record->m_globalRank` dereferences it; HasGameClip (line 226 `record->m_flags`) has the same null dereference | same code | fixed |
| `cStartGame.cpp:607`<br>`cStartGame::WorldTourStart` 008C4F10 | the loop sets table = 0 after every miss (line 607) and nothing checks it after the loop, so line 609 `maxAI = static_cast<unsigned int>(table->m_numberRounds);` dereferences null when no sheet name matches **008C51BB.** | read | fixed |
| `cTitleScreen.cpp:593`<br>`cTitleScreen::SelectInputDevice` 007542A0 | `menu->GetType()` on `g_InputDevicesByPad[other]` with no null test, while PreUpdate (lines 427-428) continues past null entries; line 583 has the same unguarded `SetKeyboard(0)` call. | same code | fixed |
| `cVerticalMenuHelper.cpp:838`<br>`cVerticalMenuHelper::SetOption` 0074C2E0 | SetOption calls m_pAreas->AddArea with no null test, while its Toggle and Slider branches test m_pAreas != 0 (lines 854, 870) (suspected null dereference) | read | fixed |
| `cVerticalMenuHelper.cpp:886`<br>`cVerticalMenuHelper::SetOption` 0074C2E0 | SetOption tests m_pTouchHelper but then calls m_pAreas->AddArea (line 889), so a set helper with no area list dereferences null (suspected) **0074C5DD.** | read | fixed |
| `cWorldTourSelectEvent.cpp:2164`<br>`cWorldTourSelectEvent::Setup3dScene` 00805A40 | `const unsigned int mode = chapter->m_nodes[...].m_pEvent->m_eventType;` dereferences m_pEvent with no null test; the guard at 2162 checks only m_islandType == Event and m_unlocked, while the same field is null-tested at 732 (`node->m_pEvent != 0`) and 1818 (`node->m_pEvent != 0`) **0080B935, in Update.** | read | fixed |
| `Doppelganger.cpp:222`<br>`Doppelganger::SetVisibility` 008D2EB0 | SetVisibility: the ternary yields 0 when i is past m_iNumCarsInRace (or m_ppCar is null), and line 225 then dereferences it unconditionally (`const unsigned int mask = racer->m_renderMask;`), so a null racer is read. | same code | fixed |
| `GameAudioManager.cpp:1785`<br>`GameAudioManager::Update` 006F3D80 | `sound->m_allowRetrigger = 0;` dereferences sound outside the `if (sound != 0)` block at 1779-1784 that guards the same pointer; a null manager crashes here. | read | fixed |
| `GameAudioManager.cpp:259`<br>`GameAudioManager::GetTrackMarker` 006EFDD0 | `return static_cast<Siff::NavData::NavWaypoint*>(0)->FindTrackMarker(type) != 0;` runs when link->m_pFrom is null and link->m_pTo is not; it calls FindTrackMarker on a null waypoint instead of on link->m_pTo, which the `if (link->m_pTo != 0)` at line 257 just checked. | same code | fixed |
| `GameCameraComponentElevation.cpp:103`<br>`RuCameraComponentElevationInstance::Update` 008B8960 | segment is tested for null at line 91 but segment->m_pLink is read unconditionally at lines 103 and 110 (suspected; holds only if GetCurrentSeg cannot return 0 there) | read | fixed |
| `GameConfig.cpp:291`<br>`GameConfig::AddTrack` 006A6CD0 | `g_GameModeHash = track->m_nameHash;` dereferences track, which is still 0 when neither the named track nor "DefaultTrack" is found (lines 277-289 only test the fallback). | read | fixed |
| `GameEffectDriftBoostParticles.cpp:163`<br>`GameEffectDriftBoostParticles::CreateEffect` 007F63A0 | systemDefinition is 0 when SeNodeBaseFlag_DefinitionUnresolved is set (lines 161-162) but `systemDefinition->m_flags &= ~kSystemDefinitionFlag_1;` dereferences it unconditionally | read | fixed |
| `GamePause.cpp:1428`<br>`PauseHandler::OnControllerOptionExit` 00726160 | OnControllerOptionExit stage != 0 dereferences g_ASNProfile with no null test (stage 0 at 1410 tests it) | read | fixed |
| `GamePause.cpp:599`<br>`PauseHandler::ShowControllerConfig` 00724470 | `racer->m_pUser->m_controlOptions.m_advanced` is read with no user null test (the test at 586 covers only the pointers branch) | read | fixed |
| `GamePause.cpp:759`<br>`PauseHandler::OnAudioOptionInit` 007248E0 | `m_pushToTalk = g_ASNProfile->m_pushToTalk;` dereferences g_ASNProfile before the null test at 761 (`if (g_ASNProfile != 0)`) | same code | fixed |
| `GameStateManageRaceEnd.cpp:213`<br>`GameState_ManageRaceEnd::OnUpdate` 0082BC70 | `if (RaceHandler::GetCar(i)->IsHumanControlled() && ...)` dereferences the GetCar result unguarded, while 237 (`Racer* const racer = RaceHandler::GetCar(i);` then `if (racer != 0)`) and 310 treat the same call as nullable | read | fixed |
| `GameStatePostResults.cpp:296`<br>`GameState_PostResults::OnExit`  | OnExit: g_ASNProfile->OnSave() has no null test; OnUpdate line 199 checks g_ASNProfile != 0 before use **00818542, shared with the online version.** | read | fixed |
| `GameStateShowRewardEarned.cpp:1228`<br>`GameState_ShowRewardEarned::OnUpdate` 00820F60 | `racer->m_experience` is used outside the `if (racer != 0)` block that starts at line 1203, and `racer` can be 0 from `RaceHandler::GetCar` (line 1202). **00822529.** | read | fixed |
| `GameStateShowSelectDifficulty.cpp:154`<br>`GameState_ShowSelectDifficulty::TouchMenu_AreaReleased` 008299C0 | and :165 dereference `g_ASNProfile->m_allStarClass` with no `g_ASNProfile != 0` test, while lines 74, 394 and 435 test g_ASNProfile before use (suspected: null when no profile is loaded) | read | fixed |
| `GenericWeaponEffect.cpp:283`<br>`GenericWeaponEffectSlot::Stop` 007D9A50 | Stop(): the guard at line 278 passes when effect == 0 but m_node is set, so `case kKind_Model: effect->m_linger = 2.0f;` (line 285) dereferences null | read | fixed |
| `ItemAllocation.cpp:154`<br>`ItemAllocation::GetNumActiveWeapons` 00491F40 | `Racer* racer = 0;` stays null when `i >= RaceHandler::m_iNumCarsInRace` or `m_ppCar == 0` (lines 155-158), and lines 160-162 then dereference it (`racer->m_services`) with no null test | read | fixed |
| `JumboMapHUD.cpp:223`<br>`JumboMapHUD::InitPlacingDisplay` 006A35C0 | InitPlacingDisplay: racer is 0 when the index is out of range, and racer->GetBigIconHash() at line 224 is dereferenced with no null test | read | fixed |
| `Race_GameType_Knockout.cpp:1062`<br>`Race_GameTypeKnockout::ShowMarkerIcon` 00797280 | `racer` is 0 when `RaceHandler::m_ppCar == 0` or the index is out of range, and `racer->GetPhysicsBody()` is then used with no test. | read | fixed |
| `Race_GameType_Overtake.cpp:680`<br>`Race_GameTypeOvertake::AddTime` 0077B020 | `racer = cond ? m_ppCar[i] : 0;` then line 681 `racer->m_statusController` with no null test, so a null car is dereferenced when m_ppCar is 0. Suspected. | read | fixed |
| `Race_GameType_Pursuit.cpp:331`<br>`Race_GameTypePursuit::ReadWeaponWaves` 0077FDF0 | column = worksheet->GetColumnByIndex(0) then column->GetInt(roundsName, 0) at line 333 dereferences it before the column != 0 test at line 338. | same code | fixed |
| `Race_GameType_Pursuit.cpp:543`<br>`Race_GameTypePursuit::ApplyRacerSlowdown` 00780430 | ApplyRacerSlowdown: car starts at 0 and stays 0 when the index test fails, then car->StartRacerSlowDown(...) at line 548 is called with no null test. | same code | fixed |
| `Race_GameType_Pursuit.cpp:954`<br>`Race_GameTypePursuit::Completed` 007810B0 | Completed: racer is null-checked at line 943 only for the sticker, but racer->IsDRCPlayer() (line 956) and RaceHandler::AddFinisher use it unconditionally. | read | fixed |
| `Race_GameType_PursuitSweeper.cpp:271`<br>`Race_GameTypePursuit::UpdateImpulses` 00893EB0 | UpdateImpulses: SlMat(shown->m_local) dereferences shown before the if (shown != 0) test at line 276 | read | fixed |
| `Race_GameType_PursuitSweeper.cpp:355`<br>`Race_GameTypePursuit::ImpulseCollisionRacer` 008947A0 | ImpulseCollisionRacer: car may be 0 (line 342 ternary yields 0 when m_ppCar is 0) but car->m_statusController is read at line 355 with no test | read | fixed |
| `Race_GameType_PursuitVehicle.cpp:1493`<br>`PursuitVehicle::SetStartPos` 008937D0 | `first` is 0 when there are no cars (line 1491 ternary yields 0), then `position = first->GetPhysPosition();` dereferences it with no test (possible; depends on callers) | read | fixed |
| `Race_GameType_RingRace.cpp:281`<br>`Race_GameTypeRingRace::AddRing` 00788990 | AddRing: car is 0 when m_ppCar is 0 or m_iNumCarsInRace <= 0 (the ternary yields 0), yet line 282 reads car->m_driveMode with no test | read | fixed |
| `Race_GameType_RingRace.cpp:467`<br>`Race_GameTypeRingRace::AddRingsBetween` 00789310 | AddRingsBetween: same pattern; car may be 0 (line 467 ternary) and line 468 reads car->m_driveMode unguarded | read | fixed |
| `Race_GameType_RingRace.cpp:866`<br>`Race_GameTypeRingRace::ModeUpdate` 00789F70 | ModeUpdate: startLine (lines 866, 870) and finishGate (lines 879, 883) are dereferenced with no null test; SetupRings creates them only when a definition is found, and line 874 tests first != -1 but not these pointers **0078A76D for the finish gate; the start line is the same code.** | read | fixed |
| `Race_GameTypeBarriers.cpp:372`<br>`Race_GameTypeBarriers::BarrierCollision` 007AA710 | `Racer* const racer = RaceHandler::GetCar(racerId);` is used at 373 (`racer->m_statusController`) with no null test; RaceEventInterface (226) and CheckBarrierHitByWeapon (150-151) both test GetCar for 0. **007AA85E.** | read | fixed |
| `Race_GameTypeBattle.cpp:253`<br>`Race_GameTypeBattle::UpdateCurrentPositions` 007A4270 | racer can be 0: line 249 sets it to 0 when m_ppCar is null or i is past m_iNumCarsInRace, but the HASH_BattleRace branch reads racer->m_pRacerStats (253) and racer->m_statusController (255, 263) and racer->m_pRacerStats (265) with no null test **007A4360 on; the test at 007A42BF belongs to the loop before.** | read | fixed |
| `Race_GameTypeBillyHatchet.cpp:1849`<br>`Race_GameTypeBillyHatchet::ModeUpdate` 007A07D0 | player (from line 1848) may be 0, since that line allows a 0 result, and player->m_bumped is read with no null test; ModeUpdate line 1661 tests the same value first **007A1272-007A1274.** | read | fixed |
| `Race_GameTypeItemCollect.cpp:401`<br>`Race_GameTypeItemCollect::UpdateCurrentPositions`  | racer is set to 0 when m_ppCar is null or i is out of range, and line 403 `positions[i].m_key = static_cast<float>(racer->m_pRacerStats->m_score);` dereferences it without a test | read | fixed |
| `Race_GameTypeJetSetTag.cpp:522`<br>`Race_GameTypeJetSetTag::RaceEventInterface` 007772B0 | `other` is left 0 when RaceHandler::m_ppCar is 0 or the index is out of range (lines 516-520) and `other->m_services.GetService(...)` is then dereferenced with no check | read | fixed |
| `Race_GameTypeJetSetTag.cpp:893`<br>`Race_GameTypeJetSetTag::ModeUpdate` 007787D0 | `first` is 0 when there are no cars (line 892), but `first->GetPhysPosition()` is called unguarded; line 1051 checks `first != 0` and line 1085 uses `first` unguarded too, so the null case is handled inconsistently | same code | fixed |
| `Race_GameTypePanza.cpp:166`<br>`Race_GameTypePanza::UpdateCurrentPositions`  | racer is 0 when RaceHandler::m_ppCar is 0 or i is outside m_iNumCarsInRace, and line 168 dereferences `racer->m_pRacerStats` with no test. | read | fixed |
| `Race_GameTypePanzaSpawner.cpp:60`<br>`Panza_WaveSpawner::CreateFromDataBase` 0089B080 | (also 174, 205) `static_cast<ExcelData*>(0)->GetWorksheet(sheet)` calls a non-static member through a null pointer (ExcelData.h:16-17; ExcelData.cpp:114 forwards through `this`). Undefined behaviour; works only by luck. | read | no |
| `Race_GameTypeShinobi.cpp:1109`<br>`Race_GameTypeShinobi::UpdateCurrentPositions` 0078FAE0 | CaptureRacer: racer (GetCar on line 1085) is used at lines 1109-1110 after the `if (racer != 0)` block closes at line 1108, with no null check | same code | fixed |
| `Race_GameTypeShinobi.cpp:1130`<br>`Race_GameTypeShinobi::CaptureRacer` 00791E00 | CaptureRacer: lastRacer is 0 when the ternary on line 1129 fails, then `lastRacer->HandleScoringMessage(...)` dereferences it | read | fixed |
| `Race_GameTypeShinobi.cpp:1315`<br>`Race_GameTypeShinobi::OnPostIntegrate` 007921C0 | ModeUpdate: target is 0 when the ternary on line 1314 fails, then `target->GetPhysPosition()` dereferences it | read | fixed |
| `Race_GameTypeTargetSmash.cpp:609`<br>`Race_GameTypeTargetSmash::ModeUpdate` 0077F5B0 | Eliminated: racer stays 0 when racerIndex is out of range (lines 604-608), then `racer->m_statusController.SetStatus(...)` dereferences it | read | fixed |
| `Race_GameTypeTargetSmash.cpp:661`<br>`Race_GameTypeTargetSmash::UpdateCurrentPositions` 007A2F70 | UpdateCurrentPositions: racer is 0 when m_ppCar is 0 or i is out of range (ternary on line 659), then `racer->m_pRacerStats->m_score` dereferences it | read | fixed |
| `Race_GameTypeTilt.cpp:477`<br>`Race_GameTypeTilt::HostUpdate` 00794310 | `holder` comes from RaceHandler::GetCar(m_bombHolder) at line 471 with no null test, then `holder->m_driveMode` is dereferenced at line 477 (and holder->GetPhysicsBody() at 479). | read | fixed |
| `Race_GameTypeTimeTrial.cpp:32`<br>`Race_GameTypeTimeTrial::UpdateGameOverCheck` 00763F80 | `racer` stays 0 unless `RaceHandler::m_ppCar != 0 && RaceHandler::m_iNumCarsInRace > 0` (lines 27-31), but line 32 `racer->m_pRacerStats->m_currentLap` dereferences it unconditionally. | same code | fixed |
| `RaceAppFrontEnd.cpp:1841`<br>`RaceApp_FrontEndManager::UpdateMenu_NetGame` 0065D9D0 | `GameDatabase::GetTrack("panzerdragoon")->m_networkId` (and 1842, 1843) dereferences the result with no null check, unlike the other GetTrack uses in the file | read | fixed |
| `RaceAppFrontEnd.cpp:2163`<br>`RaceApp_FrontEndManager::LoadConfiguredDemo` 0065EDD0 | `resource->m_data` is read with no null check on `resource` (from GetResource at 2158, called before the FileExists test at 2159) | read | fixed |
| `RaceAppFrontEnd.cpp:722`<br>`RaceApp_FrontEndManager::GetGameTypeName` 0065BE40 | `strcpy(name, "Unknown Mode");` runs when `name == 0` (the comment there says "writes through the null pointer") | read | fixed |
| `RaceDirector.cpp:284`<br>`RaceDirector::OnStop` 00767080 | OnStop calls SlPhysicsManager::ms_pConnectionListener->RemoveGroup with no null test, while ExposeValues (line 291) tests the same pointer for null first | read | fixed |
| `RaceHandler.cpp:2679`<br>`RaceHandler::PlayAnimationStream` 006ABEC0 | PlayAnimationStream calls `parent->IsA(...)` on `parent(node->GetParent().Get())` with no null test, while the comment says a node not under an animator is left alone. A null parent crashes. Suspected. | read | fixed |
| `RaceNetworkManager.cpp:1025`<br>`RaceNetworkManager::Update_InLobby` 0066E9F0 | `if (!me->IsLobbyReady())` dereferences `me` (from `match->GetMyPeer()` at line 1022) before the `me != 0` test at line 1034 (`if (me != 0 && Network_IsLobbyReady())`); a null peer would crash here. | read | fixed |
| `RacerLives.cpp:176`<br>`RacerLives::UpdatePanicStatus` 007BD790 | `other` is left 0 when RaceHandler::m_ppCar is null or i >= RaceHandler::m_iNumCarsInRace (lines 167-170), yet line 176 `other->GetPhysPosition()` dereferences it with no null test, and numRacers (line 163) comes from m_iNumActiveRacers, which is not checked against m_iNumCarsInRace | read | fixed |
| `RacerLives.cpp:518`<br>`RacerLives::OnNetMessage_LoseLife` 007BEA90 | ShowHearts dereferences m_hearts[i].Get() with no null test; InitialiseService line 396-398 leaves a slot null when the heart definition is not found, and RemoveAllHearts line 265-266 has the same unchecked dereference | read | fixed |
| `ResourceHandlerGeneric.cpp:27`<br>`ResourceLoadEvent::OnEvent` 00817B30 | `entry->m_failed = 1;` runs in the else branch of `if (entry != 0)` (lines 21-28), so it stores through a null pointer; the comment at lines 19-20 says the same | same code | fixed |
| `ScoringMoveService.cpp:1230`<br>`ScoringMoveService::OnMsg` 007CC970 | `if (stats->GetLapPosition(0) != 0)` is outside the `if (stats != 0)` block that opens at line 1214 (stats is re-read at 1213 and only null-checked there); a null stats pointer is dereferenced when the racer finished and stats is 0. | same code | fixed |
| `SeAnimatorLocator.cpp:315`<br>`SeInstanceAnimatorLocatorNode::OnMessage` 004F13A0 | `channel->ClearEnumValues()` dereferences channel, which is 0 when m_children.GetSize() is 0 (line 314), with no null test | read | fixed |
| `SeApp.cpp:507`<br>`SeApp::InitialiseRTTIObjects` 00505290 | manager can be 0 (the ternary at 506 yields 0 when the RTTI has no manager singleton) and is dereferenced at 507 (manager->m_pNextManager) with no test | read | fixed |
| `SeAttribute.cpp:188`<br>`SeAttribute::SetAttributePointer` 0050FC10 | suspected null dereference: line 186 `data = target;` is not guarded (only the copy at line 182 is), then line 188 `m_pValue = data->m_pValue;` dereferences target when FindExtraData returned 0 | same code | fixed |
| `SeAudio_Wwise_Environment_Node.cpp:396`<br>`SeAudio_Wwise_Environment_InstanceNode::UpdateListeners` 004FA080 | `if (definition == 0 && !definition->m_envName.IsEmpty())` dereferences a null definition; OnUpdate (lines 600-602) returns when definition == 0, so the test should be `\|\|`, not `&&` | read | fixed |
| `SeAudio_Wwise_Environment_Node.cpp:557`<br>`SeAudio_Wwise_Environment_InstanceNode::UpdateListeners` 004FA080 | the same `definition == 0 && !definition->m_envName.IsEmpty()` test in UpdatePatrons dereferences a null definition (should be `\|\|`) | read | fixed |
| `SeAudio_WwiseManager.cpp:428`<br>`SeAudio_WwiseManager::PrepareGameBank` 004F4920 | PrepareGameBank does "bank->m_bankFlags \|= 8" with no null test, while FindOrCreateBank can return 0 (line 402) and LoadGameBank tests for that (line 414). | read | fixed |
| `SeCubeMapRenderer.cpp:335`<br>`SeInstanceCubeMapRendererNode::UpdateFaceCamerasTask` 0056E070 | `windowCamera` is null-tested at 335 (`if (windowCamera != 0)`), but 339 `windowCamera->m_world.row[3] = m_world.row[3];` dereferences it unconditionally, so a window without a camera crashes. | same code | fixed |
| `SeMaterial.cpp:62`<br>`SeMaterialManager::RenderThreadUpdate` 0053EAA0 | `InterlockedDecrement(&material->m_refCount) == 0 && material != 0`: material is dereferenced before the null test in SlMaterial2_ReleaseRef. | read | fixed |
| `SeMessageManager.cpp:671`<br>`SeMessageManager::OnOpen` 0050EEC0 | `m_pListeners->clear();` has no null test: the constructor sets m_pListeners to 0 (line 630), and OnOpen returns 0 at line 647 (`if (m_pMemory == 0) { return 0; }`) before m_pListeners is created at line 653, so a failed OnOpen followed by OnClose dereferences null. | read | fixed |
| `SeParticleSystem.cpp:556`<br>`SeInstanceParticleSystemNode::SetMaterialConstants` 00525B60 | `data` is 0 when buffer is 0 (line 555 `buffer != 0 ? ... : 0`) yet `data->m_colourAdd` is written unconditionally; the same pattern at 569-572 (`data->m_clipNearStart = ...`) | read | fixed |
| `ServiceFactory.cpp:202`<br>`ServiceFactory::Create` 007F92E0 | `service->m_mask \|= 8;` runs with service still 0 when the hash matches no case (line 60 initialises it to 0, there is no default case); the comment at line 5 says an unknown hash gives no service, so this is a null dereference. | read | fixed |
| `SeTArray.h:152` | RemoveAtSwap tests `if (m_count == 0 \|\| m_ppItems != 0)` and then runs `m_ppItems[index] = m_ppItems[m_count - 1];`; with m_count 0 that indexes m_count - 1 (unsigned wrap) and m_ppItems may be null. The guard should require m_count != 0 and m_ppItems != 0 (latent: Remove calls it only after IndexOf found the item). **00565E25-00565E32; the callers looked at find the item first, so it is not reached.** | read | fixed |
| `SeTexture.cpp:123`<br>`SeTextureManager::OnCreateObjects` 00537030 | `if (InterlockedDecrement(&texture->m_refCount) == 0 && texture != 0)` dereferences `texture` before the null test (the test is after the use). | read | fixed |
| `SeWindow_Tasks_RenderMain.cpp:527`<br>`SeWindowNode::UpdateRenderTasks` 00560660 | m_pssmMaskTask->m_enabled is set with no Get() != 0 test, while the same member is tested at lines 143, 174 and 338 (it is null when no PSSM mask task was made) | read | fixed |
| `SlAudio_Wwise_AkIOHookAsync.cpp:263`<br>`SlAudio_Wwise_AkIOHookAysnc::OpenBinary` 005A0300 | `fileDesc.iFileSize = file->GetSize();` dereferences `file` from SlFile::OpenBinary (line 259) before any test; the null test `handler->m_pFile != 0` is at line 267, after the dereference. | same code | fixed |
| `SlCarSuspension.cpp:210`<br>`CarSuspension::PostCalcExtension` 004D4940 | in the else branch of `if (shape != 0)` (line 204) shape is 0, yet line 210 reads `shape->m_worldTransform` (null dereference). Quoted: `const SlSimdMath::SlMatrix4& world = shape->m_worldTransform;` **004D4C4A reads from address 0x10.** | read | fixed |
| `SlCollisionAlgorithmRayTriangle.cpp:23`<br>`SlRayCastTriangle::ProcessTriangle` 004390B0 | ProcessTriangle: v is dereferenced at lines 23-24 (v[1], v[2]) and in the SlVec on 26, before the "if (v != 0)" test at line 63, so the null branch at line 72 can never run safely and the test is dead in practice. | read | fixed |
| `SlDemux.cpp:23`<br>`SlDemux::GetBufferForFragment` 00419610 | and :31 `SlDecompBufferSetEl* const buffer = index == 0xFFFFFFFF ? 0 : ...` followed by `out = buffer->m_pMemory + offset;` dereferences a null buffer for index 0xFFFFFFFF; the `if (element == 0)` test at line 79 in Dispatch comes after that dereference, so it cannot catch it. Line 22 also indexes m_pFileTable[0xFFFFFFFF] before the check | same code | fixed |
| `SlGamepadVirtual_Platform.cpp:386`<br>`SlGamepadVirtual_Platform::ProcessState` 006113C0 | `tilt` is 0 when `g_pTouchScreenDevice->m_touchConnected == 0` (line 385 ternary), and line 386 dereferences it unconditionally: `if (tilt->m_eventCounts[0] != 0)` (null dereference). | read | fixed |
| `SlSceneDeferredShadingTask.cpp:109`<br>`SlSceneDeferredShadingTask::SetLightConstants` 00638AB0 | SetLightConstants: when buffer == 0, data is set to 0 (line 112) and the _mm_store_ps stores at lines 122-131 then write through a null pointer; RenderDirectionalLights (lines 452-477) has the same pattern. | read | fixed |
| `SlSceneFogTask.cpp:148`<br>`SlSceneFogTask::Process` 0064BFF0 | constants is set to 0 when buffer is 0 (buffer != 0 ? buffer->Lock(context) : 0) but constants[0..3] are written unconditionally at 149-152, while 160 tests m_pConstantBuffers[0] for null (suspected null write) | read | fixed |
| `SlScenePSSMMaskTask.cpp:1166`<br>`SlScenePSSMMaskTask::RenderSplits2` 00647F30 | Init: same unguarded write `constants[0] = x0;` after the null-tolerant ternary at line 1165, with the Unlock guarded at line 1174 | read | fixed |
| `SlScenePSSMMaskTask.cpp:942`<br>`SlScenePSSMMaskTask::RenderSplits2` 00647F30 | RenderSplits2: line 941 `float* const constants = buffer != 0 ? buffer->Lock(context) : 0;` and then `constants[0] = x0;` writes with no test, while the Unlock at line 950 is guarded by `if (buffer != 0)`, so buffer can be null and the write dereferences null | read | fixed |
| `SlTiltSensor_Platform.cpp:359`<br>`SlTiltSensor_Platform::Init` 006159D0 | `sensors->Release();` runs outside the `if (sensors != 0)` block opened at line 310, which is the only guard on `sensors`; a null collection returned with S_OK crashes here. | read | fixed |
| `SlXml.cpp:721`<br>`SlXML::AccessS32` 0042AA70 | `SlXML::AccessGap` calls `parent->CreateChildAttribute(SlStringT<char>(name));` with no `parent == 0` test, while every other SlXML::Access* function tests it (lines 677, 691, 705, 727, 741, 755); a null parent crashes here | same code | fixed |
| `SumoNetParty.cpp:85` | NetParty::OnNewPeer: when m_numPeers >= 4 the if at line 77 is skipped and peer stays 0 (line 76), yet line 85 does peer->m_addr = addr; ReadPacket's join path (line 166, "if (peer == 0) break;") guards the same case, this one does not. | read | fixed |
| `SumoPlatform.cpp:141`<br>`SumoPlatform::Init` 0048B500 | Init reads `m_pPlatform->m_threadParam` with no null test, while line 128 guards the same pointer; PreInit sets m_pPlatform before its `platform == 0` test, so a failed allocation leaves it null and this dereferences null. | read | fixed |
| `TrackSideCamera.cpp:98`<br>`TrackSideCamera::OnGetIsCameraValid` 007665A0 | `Racer* racer = 0;` (line 92) stays null when the RaceHandler::m_ppCar / index test at line 93 fails, and `racer->GetPhysPosition()` is then dereferenced unconditionally | read | fixed |
| `Traffic.cpp:735`<br>`Traffic::Update` 0073D810 | `leader` is 0 when `RaceHandler::m_ppCar == 0 \|\| RaceHandler::m_iNumCarsInRace < 1`, and line 736 dereferences it (`leader->m_lineTracker.m_location.m_across`) in the Blocker case. | read | fixed |
| `TrafficManager.cpp:289`<br>`TrafficManagerInstanceNode::OnPostIntegrate` 0068C370 | `Racer* const racer = (... ) ? RaceHandler::m_ppCar[i] : 0;` then `const int control = racer->m_control;` with no null test; the ternary yields 0 when `i >= RaceHandler::m_iNumCarsInRace`, so the dereference can be null. | read | fixed |
| `TriggerPhantomManager.cpp:118`<br>`TriggerPhantomManager::TriggerToLap` 0044D2A0 | `car->m_pRacerStats->SetCurrentLap(i, 1);` dereferences car without a null test, and line 115 sets car to 0 when no racer exists (m_iNumCarsInRace == 0) while the loop still runs for lap > 0 | read | fixed |
| `TriggerPhantomNode.cpp:814`<br>`TriggerPhantomInstanceNode::SendMessageToRacer` 0044EC00 | `(... ? RaceHandler::m_ppCar[leader] : 0)->m_pRacerStats` dereferences the 0 arm when the condition is false (leader out of range or no car array). | same code | fixed |
| `VehicleAudio.cpp:667`<br>`VehicleAudioBase::SetVolume` 00685010 | `SlAudio_Wwise::SetObjectObstructionAndOcclusion(object->m_gameObject, ...)` dereferences object with no null test, while GetInstance (lines 550-555) returns 0 when the definition slot has no instance at that index. | read | fixed |
| `VehicleModel.cpp:680`<br>007B3850 | definition is 0 when transform->m_nodeFlags has SeNodeBaseFlag_DefinitionUnresolved (line 679), but line 680 dereferences definition->m_matrix unconditionally (suspected) | read | fixed |
| `WaterTrail.cpp:284`<br>`WaterTrailSegment::Attach` 004622C0 | WaterTrail_Render: constants is set only inside "if (buffer != 0)" (line 275-280, initialised to 0), yet constants[0] through constants[7] are written unconditionally at lines 284-291, a null store when buffer is 0. | read | fixed |
| `WeaponEffect_Base.cpp:433`<br>`WeaponEffect_Base::EffectEnabled` 008A7D90 | `setup` is 0 when m_pSetup is 0 or the drive mode is not car/plane/boat (line 417 `setup = 0`, switch 420-431), yet line 433 reads `setup->m_applyPhysicsForce` with no null test | same code | fixed |
| `WeaponLauncherManager.cpp:783`<br>`WeaponLauncher_1stPlaceAttack::CheckForLaunch` 006FA1C0 | `racer->GetPhysPosition()` dereferences racer, which line 770 checks (`if (racer != 0)`) and so can be null when launch != 0 (m_pOwner null). | same code | fixed |
| `WeaponObject.cpp:2389`<br>`WeaponObject::RessolveCollisionForObject` 006C71D0 | (suspected) m_ownerIsAI = m_pOwnerRacer->m_stuntPressed; the flag named "IsAI" takes the stunt button state, and m_pOwnerRacer is dereferenced with no null test here while the line before it (2388) tests it | read | fixed |
| `WeaponObject_Firework.cpp:121`<br>`WeaponObject_Firework::AddEffects` 007F89B0 | `weapon->GetSceneNode(0)` is dereferenced before the `if (weapon != 0)` test at line 126; the test is useless as written. | read | fixed |
| `WeaponObject_Firework.cpp:153`<br>`WeaponObject_Firework::UpdateEffect` 007F8550 | `m_pRocketNode->m_world` is dereferenced with no null test, while line 124 allows m_pRocketNode to be null; the effects branch (147-158) still runs in that case, so the dereference can crash. | read | fixed |
| `WeaponObject_RCHomingMissile.cpp:454`<br>`WeaponObject_RCHomingMissile::InitialiseMovementVariables` 007E5C90 | m_pWeaponObject->m_collision.m_collides = 1; is dereferenced before the null test on the next line (if (m_pWeaponObject == 0) return;) | same code | fixed |
| `WeaponTargetLocator.cpp:141`<br>`WeaponTargetLocator::GetWeaponTransform` 00814E40 | when m_pRacer is 0 the identity is stored but there is no return, so line 147 (m_pRacer->GetPhysicsBody()) dereferences the null pointer | read | fixed |

## 7. The rest of the review's notes

215 notes, most of them also in parts 1 to 5. "Suspected" is the reviewer's word about the intent, not about the code.

| Where | Note | Evidence | `enhanced` |
|---|---|---|---|
| `AIProfile.cpp:566`<br>`AIProfileManager::Init` 006FBFA0 | "index = slot - numColumns" wraps only once: with 3 columns slot 6 gives index 3, out of range, though the comment on line 548 says the columns are used round robin **006FCFFC; a column that is not there is skipped, so with fewer than six columns the last opponents stay empty.** | read | no |
| `AIWeaponsManager.cpp:107`<br>`WeaponsBehaviourManager::Update` 00819A60 | closest is set to the signed along, then later racers are tested with fabsf(along) < closest: once a racer behind (negative along) is stored, no other racer can replace it (fabsf(along) < negative is never true), so the nearest human can be missed; the comparison needs fabsf(closest) or the same sign handling as the else-if at line 116. | read | ? |
| `AnimationManager.cpp:54`<br>`AnimationManager::CreateAnimStateDefsFor` 007D3D10 | the Reaction row has 20 column hashes and no HASH_Anim_Unknown terminator, and m_columns[20] has no room for one; the loops at lines 124, 143 and 162 (`*column != HASH_Anim_Unknown; ++column`) read past the row. **the table at 00B901E8: the row runs on into the next, up to its end mark, so Reaction also takes the four Overtake animations.** | read | fixed |
| `Audio_DrawEventsToScreen.cpp:26`<br>`DrawEventsOnScreen::Update` 0080E500 | after `--m_events.m_count` at line 32 the loop does `++i`, so the entry memcpy'd into slot i is never aged or checked. Line 30 also reads `m_pData[j + 1]` for j = m_count - 1, one past the last live entry. | read | fixed |
| `Audio_Occlusion.cpp:24`<br>`AudioOcclusionManager::Reset` 0080E9D0 | Reset() loops `for (unsigned int i = m_sounds.GetSize() - 1; i != 0; --i)`; the test `i != 0` ends the loop before index 0 is examined, so m_sounds[0] is never reset or removed. | read | no |
| `AudioDebugMenu.cpp:145`<br>00858E40 | `"K_DRIFT_VOL_MULTI", ... &g_CarTwks.m_driftVolMulti, 359.0f, 360.0f, 0.0f` clamps a volume multiplier to 359 to 360 with step 0, unlike its neighbours which use 0 to 100 (suspected copy error) **the values at 00BA324C.** | read | no |
| `BehaviourAIBoatArena.cpp:194`<br>`BehaviourAIBoatArena::UpdateSteeringTarget` 008352C0 | ArenaTarget_Point/ArenaTarget_Racer set m_steerState = kSteer_NewTarget (line 195) and then fall through into case ArenaTarget_None, which sets m_steerState = kSteer_None (line 198), so kSteer_NewTarget never survives; this looks like a missing break. | read | ? |
| `BehaviourAICarArena.cpp:246`<br>`BehaviourAICarArena::UpdateSteeringTarget` 00837F50 | `m_replanTimer = left;` is overwritten by `m_replanTimer = 1.0f;` at line 248, and line 247 reads only `left`, so the replan timer is always reset to 1.0 and never counts down. | read | no |
| `BehaviourAIPlaneNights.cpp:331`<br>`BehaviourAIPlaneNights::UpdateSteeringTarget`  | offset is multiplied by SlVec::Splat(0.0f), so the route offset never affects m_steeringTarget (suspected; check against the original intent) **00833071; both classes use this one function (their tables at 00A2D820 and 00A2D898).** | read | no |
| `BehaviourAIPlanePanza.cpp:111`<br>`BehaviourAIPlanePanza::UpdateSteeringTarget` 00832E40 | SlVec::Splat(0.0f) multiplies the offset term, so the Dot3 offset is always zero and the steering target is just base; the zero is probably wrong | read | ? |
| `BoostTypeSetup.cpp:115`<br>`BoostTypeDataDefault::Serialise` 008B90F0 | AccelPressMax is serialised into &m_accelPressMin ("AccessF32(attribute, "AccelPressMax", &m_accelPressMin, ...)"), so m_accelPressMax is never read; the comment on lines 113-114 says so | read | no |
| `CallbackObject.cpp:124`<br>`CCallbackObject::Render` 0049C7C0 | Render's parent branch maps the colour components differently from the no-parent branch: `corner.m_alpha` uses cornerColours `+ 0` (line 124), `m_red` `+ 1` (125), `m_green` `+ 2`, `m_blue` `+ 3`, while the no-parent branch (lines 117-120) uses red `+ 0`, green `+ 1`, blue `+ 2`, alpha `+ 3`; each parent colour is multiplied by the wrong component (confirm the component order against the array's producer) **0049C9E4-0049CAB8.** | read | no |
| `CameraReplaySubject.cpp:55`<br>`CameraReplaySubject::Update` 008D2180 | `dt = SeClockManager::ms_pSE_RTTI_SINGLETON->m_time;` overwrites the parameter `float dt` before any read, so the frame time passed to Update() is never used (suspected) | read | no |
| `cASNProfile.cpp:291`<br>`cASNProfile::WriteGhostStaffLevel` 006E7BB0 | WriteGhostStaffLevel tests the staff ghost's mirror flag on m_ghosts[i].m_flags, and ReadGhostStaffLevel (line 308) does the same, though m_staffGhosts has its own m_mirrored set at line 297; the comment at lines 285-286 may describe this on purpose, so unconfirmed | read | no |
| `cCharacterLoader.cpp:633`<br>`cCharacterLoader::Update` 008C9140 | the wait-for-character path resets `m_state = StateType_LoadCharacter; return;` without `FinishLoading()`, but `PerformLoad()` (lines 196-200) incremented `g_cCharacterLoader_LoadsPending` for that load, and only `FinishLoading()` (defined at line 163, called at line 673 and in the destructor) decrements it, so the count never returns to zero and `EnablePolling()` is never called after an abandoned load. | read | no |
| `cCharacterSelectMulti.cpp:1284`<br>`cCharacterSelectMulti::UpdateStats` 00849D80 | `if (unlocked.size() - 1 < selected && !onRandom)` underflows when `unlocked` is empty (size()-1 is the largest unsigned value), so the locked branch is skipped and line 1354 `racer = unlocked[selected];` indexes an empty vector | read | fixed |
| `cCharacterSelectMulti.cpp:364`<br>`cCharacterSelectMulti::IsCharacterAvailable` 00846770 | the third test `if (m_choosingMod[(PartyManager::GetPadIndexByCount(i))] != 0)` repeats the test of line 360 verbatim; it probably meant m_modConfirmed (the flag the other checks around it use) | read | no |
| `cCharacterSelectMulti.cpp:3660`<br>`cCharacterSelectMulti::Finish` 00847AD0 | `if (virtualPad >= -1 && g_InputDevicesByPad[...] != 0)` sets m_subPadActive[1] = 1 when no virtual pad was found (virtualPad == -1); Finish() at line 813 and line 3606 use `virtualPad >= 0` for the same flag | same code | no |
| `cFriendsMenu.cpp:302`<br>`cFriendsMenu::OverrideInfo` 0074E440 | the play call passes from, start and on as three equal hashes (Hash("ON") three times), so the animation's from and start arguments cannot differ; likely a copy error, not patched | read | no |
| `cFrontEndManager.cpp:2283`<br>`cFrontEndManager::SetupFruitMachineReelsForSinglePlayer` 00691B70 | `seed % 100 == 0xFFFFFFFFu` can never be true (the remainder is 0..99), so the first pay-line branch is dead; the same test at 2301 is dead too | read | no |
| `cFrontEndManager.cpp:2745`<br>`cFrontEndManager::FruitMachineHandler` 006939A0 | (suspected, also 3101) `static_cast<char>(...) % 3`: char is signed, so draws of 128..255 become negative and always take the default case | read | ? |
| `cFrontEndManager.cpp:3155`<br>`cFrontEndManager::SpinReels` 0068D870 | the WINNER_POPUP index uses `m_player * 3` (also at 3158); 3087, 3091 and 2455 use `* 5` (WINNER_POPUP_P1 is 5 entries after WINNER_POPUP in the FruitMachineHashes table: 0x17 to 0x1C) | read | no |
| `cFrontEndManager.cpp:809`<br>`stFrontEndExposedGlobals::SerialiseStatics` 0068DE60 | "StartSpeeed" is read into &m_postAnimationDelay, not &m_startSpeed (the constructor sets m_startSpeed = 0.5f at line 927 and never reads it back); m_postAnimationDelay (set at 947) is overwritten by the XML value | read | no |
| `cFrontEndScene.cpp:23` | g_FrontEndSoundPlayEvents lists "Play_FE_Tile_Small" twice (lines 23-24), and g_FrontEndSoundStopEvents does the same at lines 63-64; suspected duplicate entry **the table entries at 00972530 and 0097253F.** | read | no |
| `cLoadingScreen.cpp:316`<br>`cLoadingScreen::OverrideTAInfoOffline` 008DAE40 | the mirrored branch calls "GameDatabase::GetRacer(...m_staffCharsMirrored[3 - ghost]);" and drops the result; the texture on lines 313-325 uses only the unmirrored racer | read | ? |
| `cLobby.cpp:1169`<br>`cLobby::GenerateNextPlayListIndexes` 00842B10 | and 1186 `b = b + 1 < range - 1 ? b + 1 : 0;` (same for c): the wrap never yields index range-1, so that index is never picked and the search can spin when only that index is free. | read | fixed |
| `cLobby.cpp:655`<br>`cLobby::UpdateLobbyTextAreas` 008416E0 | both branches of `if (SeWindowManager::ms_pActiveWindow != 0)` set `screenWidth = frame != 0 ? frame->m_width : 0x500;`, so the test does nothing. | read | no |
| `cLobbyVote.cpp:375`<br>`cLobbyVote::SortOutHighlighters` 008701C0 | `"TRACK_VOTE\\\\HILITE_P2_1"` (and line 400 `"TRACK_VOTE\\\\HILITE_P2_2"`) has a doubled backslash; the other highlighter names (lines 354, 425) use one, and `Hash(highlighter)` at lines 391 and 416 then hashes a different name. **the name is in the exe with two backslashes (00870752).** | read | no |
| `cLobbyVote.cpp:452`<br>`cLobbyVote::SortOutHighlighters` 008701C0 | `sharing[member].size() == 3` (also line 486 `== 4`) indexes by member while the pad-based code uses `sharing[pad]` (line 350); the comment at line 450 calls it deliberate, so verify against the original. **00870EE1 and 008711CD use the member, the other cases the pad.** | read | no |
| `cMatchMakingMenu.cpp:313`<br>`cMatchMakingMenu::Navigate` 0085FB10 | Navigate lets Up/Down set m_uiSelectedPos to 3..5 (`<= 2 ? +3 : -3`), but recon/Libraries/Race/Source/Frontend/cASNProfile.h:128 `int m_matchmakingStats[3][5]` and cMatchMakingMenu.h:48 `int m_cache[3][5]` are indexed by it (cMatchMakingMenu.cpp:232-242, 740); out of range if the hidden row is reachable (suspect) | read | fixed |
| `cMatchMakingMenu.cpp:357`<br>`cMatchMakingMenu::Navigate` 0085FB10 | and :389 use the animation name "SLECT_RIGHT_END" (typo); the same animation is "SELECT_RIGHT_END" in recon/Libraries/Race/Source/Frontend/cCharacterSelectMulti.cpp:2499 and :2592, so the Hash lookup likely finds nothing (suspect, the asset name may be the original's) | read | no |
| `cMenuHelper.cpp:121`<br>`cMenuHelper::SetDetails` 0074CDB0 | `lines` is `char lines[100]` (line 35), but each space writes two bytes (`lines[out] = '\n'; lines[out + 1] = '\r'; out += 2;`, lines 118-123). A title of 50 or more spaces overflows `lines`; the name is up to 99 characters. | read | fixed |
| `cOptionsAudio.cpp:189`<br>`cOptionsAudio::Finish` 008DEE80 | Finish: both branches of `if (m_cancelled != 0)` call the same `AddScene("cOptions", new ::cOptions(), 3);`, so a cancelled exit is handled exactly like a confirmed one. | same code | no |
| `cOptionsController.cpp:155`<br>`cOptionsController::SetupMenu` 008DD330 | `Hash("BUTON_POS_LOW")` is spelled differently from `Hash("BUTTON_POS_MIDDLE")` and `Hash("BUTTON_POS_HIGH")` on lines 156-157; if the scene key is BUTTON_POS_LOW the LOW text never resolves (suspicion, depends on the data). | same code | no |
| `cOptionsController.cpp:261`<br>`cOptionsController::Finish` 008DDA00 | `Finish()`: both branches of `if (m_back != 0)` call the same `AddScene("cOptions", new ::cOptions(), 3)`, so m_back has no effect (suspicion). | same code | ? |
| `cPartyPlayGameModeSelect.cpp:325`<br>`cPartyPlayGameModeSelect::Navigate` 00749000 | `Hash("SLECT_RIGHT_END")` (also line 352) is spelled differently from every other SELECT_* animation name in the function (suspected typo; check the animation name in the menu data). **00749125, 0074926D.** | read | no |
| `cPartyPlayMiniGameModeSelect.cpp:190`<br>`cPartyPlayMiniGameModeSelect::Navigate` 0086DE60 | and 222: `Hash("SLECT_RIGHT_END")`, while the other entries use SELECT_..._END (e.g. line 193 `Hash("SELECT_LEFT_END")`); likely the wrong animation key. | read | no |
| `cPartyPlayNoneGPTrackSelect.cpp:249`<br>`cPartyPlayNoneGPTrackSelect::Navigate` 0086B1D0 | `Hash("SLECT_RIGHT_END")` is the only "SLECT" spelling; the same animation is `SELECT_RIGHT_END` at lines 217 and 220 (may be an asset name typo that must stay, check the data before fixing) **0086B449, 0086BD15.** | read | no |
| `cPartyPlayNoneGPTrackSelect.cpp:501`<br>`PartyPlayNoneGPTrackSelect::cPartyPlayNoneGPTrackSelect`  | `if (m_AvailTracks.size() - 1 < m_uiSelectedTrack)`: size() is unsigned, so with no tracks it wraps and the reset to 0 never runs; MarkAsOld (line 69) then indexes the empty vector with a stale m_uiSelectedTrack | read | fixed |
| `cPopupHelper.cpp:272` | `const unsigned int end = Hash("ANIM_ON_START");` is identical to `start` on line 273, so the anim plays start to start; the matching block at line 331 uses `Hash("ANIM_ON_END")`. | read | no |
| `cPopupHelper.cpp:43` | `sprintf_s(name, sizeof(name), "%s\\%s", scenebuffer, "OBJECT_%d_BOX")` passes the literal "OBJECT_%d_BOX" as a %s argument, so "%d" survives into `name`; unverified whether AddAreas formats it again. | read | no |
| `cProgressUnlockHelpers.cpp:361`<br>`cProgressUnlockHelpers::GetTrophyCoinType` 007FCB30 | (lower confidence) GetTrophyCoinType is an int function whose coin values are 1..5, but its last statement `return four + three + two + one == events;` returns 0 or 1 in the case no branch names | read | no |
| `cSingleRaceTrackSelect.cpp:354`<br>`cSingleRaceTrackSelect::SetTrackNewToFalse` 008794B0 | `tracks[m_uiSelectedSRTrack >> 1]` (also :786) has no bound check, while GetSelectedTrack at :118-122 clamps the same index; an out-of-range index reads past the vector (suspected, not proven reachable). | same code | fixed |
| `cTimeAttackSelect.cpp:1105`<br>`cTimeAttackSelect::LeaderboardUpdate` 00875870 | `if (record < 0) { m_list = 1; m_boardState = kBoard_NextGhost; }` has no return, so execution continues to `Leaderboards_HasAttachment(m_list, record)` (line 1110) and `Leaderboards_StartReadAttachment(...)` (line 1117) with record = -1. | read | fixed |
| `cTimeAttackSelect.cpp:281`<br>`cTimeAttackSelect::SetupGhost` 00872890 | `g_HotLapSpectre[m_ghostsLeft].m_pData = new char[kGhostDataSize];` is an array new, but SetupSpectreMetaData line 260 frees it with the scalar `::operator delete(spectre->m_pData)`: mismatched new[]/delete (undefined behaviour); the note at line 280 acknowledges the mismatch. **008728BA passes the array flag to the allocator, 00872762 frees without it.** | read | fixed |
| `cUnlockPopupHelper.cpp:265`<br>`cUnlockPopupHelper::PreUpdate` 008BC610 | the loop runs over i < characters.size() but reads characters[0]->m_value on every pass, so the first character's result picture is queued each time; it should read characters[i] **008BC690.** | read | ? |
| `cUnlockPopupHelper.cpp:541`<br>`cUnlockPopupHelper::OverrideData` 008BC880 | the hide loop names "FRONTEND_UNLOCKS\\CHAR_%d" while the shown objects are "FRONTEND_UNLOCKS\\CHARACTER_%d" (line 534), so the unused character slots are never hidden | read | no |
| `cWorldTourChapterSelect.cpp:295`<br>`cWorldTourChapterSelect::SetupTrophyCoins` 008BA050 | the same SetAssetTexture(gTrophys[first], gTrophyCoinMaterials[first][1], kTextureSlot, type) call is made twice in a row (lines 295-296; repeated at 301-302, 307-308, 326-327, 332-333, 338-339); not patched because it changes the calls made, check against the original | read | no |
| `cWorldTourChapterSelect.cpp:844`<br>`cWorldTourChapterSelect::SortOutNavPanel` 008BA800 | `Hash(object)` hashes the local `char object[50]` declared at line 702 inside PreUpdate (not static); this call does not write it, and the earlier writes at lines 823-826 belong to a previous call, so the hash is of an uninitialised buffer (the comment at line 843 does not change that) | same code | fixed |
| `GameAudioManager.cpp:2094`<br>`GameAudioManager::GatherResources` 006F4AF0 | `if (type <= kLastSurface)` with kLastSurface = kSurfaceCount - 1 = 21 lets surface 21 set used[21], but `banks` (line 2104) has 21 entries (indices 0..20) and the load loop at line 2126 is `for (int i = 0; i < 21; ++i)`, so surface type 21 is never loaded and banks[21] would be out of range. | read | no |
| `GameDatabase.cpp:1675`<br>`GameDatabase::GetGP` 006D9460 | `if (index > m_uNumRacers)` is off by one; index == m_uNumRacers returns &m_pRacerInfo[m_uNumRacers], one past the end (GetTrackFromIndex at line 1572 uses `>=`) | same code | fixed |
| `GameDatabase.cpp:3159`<br>`GameDatabase::SetupTrackGroups` 006E2460 | the failure text for the ReactionAnims sheet (sheet fetched at line 3145) names "RacerVO", a copy of the audio message **006E223E, in SetUpCharacterReactionAnims.** | read | no |
| `GameDatabase.cpp:3540`<br>`GameDatabase::UpdateLoading` 006E4E80 | `LoadEncryptedResource("GameData\\VisualEffects.zml", m_weaponEffectXMLFileSize);` writes the visual effects size into the weapon effects size; no size member exists for m_pEffectXmlFile (lines 276-286), so the weapon effects size is overwritten (suspect; the comment at line 3514 says this is intended) | read | no |
| `GameDatabase.cpp:3587`<br>`GameDatabase::SetupGameModeData`  | `for (unsigned int i = 0; i < 5; ++i) delete m_pVersusCharacters[i];` frees only 5 of the 6 entries (declared at line 295, filled by SetupVersusData up to +6 at line 1512), so m_pVersusCharacters[5] leaks | read | ? |
| `GameDatabase.cpp:724`<br>`WTChapterInfo::PopulateNode` 006D5D80 | the five m_intCriteria[0..4] assignments all read column->GetInt("IntCriteria1", 0) (lines 724-728); the header comment (line 78) says the same, so the cells IntCriteria2..5 are never read | read | no |
| `GameEffectAnimation.cpp:199`<br>`GameEffectAnimation::Update` 007D88E0 | `m_streams[m_current]` can index -1: the constructor sets m_current = -1 (line 180) and StopAnimation sets it to -1 (line 74), and Update reads m_streams[m_current] (line 199) with nothing playing, i.e. the word before the array; the comment on line 198 admits the read | same code | fixed |
| `GameEffectBoat.cpp:135`<br>`GameEffectBoat::Update` 00880270 | Update: `points` is packed (`points[count]`, only active ripples are added) but `at` is advanced for every ripple i, so with only ripple 1 active, ripple 0 (inactive) gets points[0] (ripple 1's point) and ripple 1 reads points[1] and properties[1], which GetWaterProperties2 never wrote (count is 1). | read | ? |
| `GameEffectDriftBoostParticles.cpp:185`<br>`GameEffectDriftBoostParticles::CreateEffect` 007F63A0 | the affector branch tests SeDefinitionParticleAffectorNode::m_SE_RTTI on instance children (the emitter branch at 166 tests the instance class); lines 133-135 say no instance node derives from it, so affector records are never made (suspected) | read | no |
| `GameEffectsManager.cpp:173`<br>`GameEffectsManager::SetScreenPortalValue` 006EAD50 | `if (slot < 0 \|\| slot > static_cast<int>(m_screenPortalCount))` lets slot == m_screenPortalCount through (a strict > test), so m_screenPortals[count] (one past the created entries) is indexed; TriggerScreenSplash (line 144) uses >= for the same check. | read | fixed |
| `GamePause.cpp:900`<br>`PauseMenu::GetValue` 007251D0 | GetValue masks three-option values with 0xFFFFF, but ChangeOptionValue (172) and Callback (2179) use 0xFFFF, and the choice count sits in the high 16 bits (2364: count * 0x10000) | same code | ? |
| `GameStatePostResultsGrandPrix.cpp:68`<br>`GameState_PostResultsGrandPrix::OnEnter` 0083CD70 | (suspected) when no non-AI racer is found, racerIndex stays -1 (line 49), and `static_cast<unsigned int>(racerIndex)` passes 0xFFFFFFFF to GrandPrixTournament::GetRacerTime (line 68); whether that is valid depends on GetRacerTime, which was not read. | read | no |
| `GameStateShowResultsTimeAttack.cpp:369`<br>`GameState_ShowResultsTimeAttack::OnUpdate` 008267E0 | g_AnimSequence.OnEnter() is called in kStep_Fading (line 369) and again in kStep_StartSequence/kStep_Leave (line 375) before Goto, so the sequence is entered twice on the normal path (suspected, check against the original state machine) | read | no |
| `GameStateShowRewardEarned.cpp:1273`<br>`GameState_ShowRewardEarned::OnUpdate` 00820F60 | `g_ShowReward_Rewards[1].ObjectAnimFinished()` (also 1282) reads past the end: line 127 declares `CSceneHelper g_ShowReward_Rewards[1];`, a single element. **00822722 uses 0x00C4F524 as a second element; other variables start at 0x00C4F528, so there is none.** | read | fixed |
| `GouraudObject.cpp:179`<br>`CGouraudObject::MoveToKeyFrame` 0049A550 | start and end are both "GetGouraudKeyFrameDataByFrame(frame)" on the same frame, so MoveToKeyFrame plays from a frame to the same frame (lines 179-180); may be intended, not confirmed | read | no |
| `HUDObject_GMTimer.cpp:210` | `!(m_time > 30.0f)` tests the previous m_time; the new `time` argument is only stored at line 220 (suspected one-frame lag). | read | no |
| `HUDObject_NameTagGroup.cpp:197` | `used[i] = 1;` writes into `int used[kNumTags]` (line 178) indexed by the parameter index `i < count` (line 187) with no bound, so count above 10 writes past the array | read | fixed |
| `HUDObject_PowerUp.cpp:320` | the Show loop finds the racer, calls RaceHandler::GetCar(i)->GetGamepad() with the result discarded, then breaks; nothing else in the loop uses it | read | no |
| `HUDSetup.cpp:244`<br>`HUDSetup::Serialise` 00803AC0 | attribute "reticule_TargetSize" is already used for m_reticuleSize on line 237 ("SlXML::AccessF32(parent, "reticule_TargetSize", &m_reticuleSize, ...)"); m_reticuleTargetSize is read under the same name | read | no |
| `JumboMapHUD.cpp:855`<br>`JumboMapHUD::UpdateHUD` 006A5040 | UpdateHUD hides kObject_PlayerHiLight (0x9EA9E259) while UpdatePlayerHiLight (lines 337 and 358) uses 0x84FD92FB for the highlight; unconfirmed whether these are the same object | read | no |
| `LavaShader1Definition.cpp:125`<br>`LavaShader1DefinitionNode::SetColourShader` 0045FDE0 | `c[2] = fabsf(0.5f - phase) + fabsf(0.5f - phase);` adds the same term twice while c[0] and c[1] use phase directly (suspected, may be original). | read | no |
| `MiniMapTrackGen_Full.cpp:193` | `pair[0].W() = 0.0f;` is repeated in the link == 0 branch (lines 186-193); pair[1].W() is never set there (only memset at line 171 leaves it 0). | read | no |
| `NavObject.cpp:1585`<br>`NavObjectSearch::AddSucessorNodes` 004E9A60 | `if (!IsVisible(node, slice, position) \|\| node == 0)` tests `node` for null after IsVisible (line 1418 `node->m_pSlice`) and line 1590 have already dereferenced it, so the null test can never protect anything. | read | fixed |
| `NavPath.cpp:255`<br>0044C050 | CountNodeVisitor never writes through `count`, so GetNumNodes (line 324 `return count;`) returns 0 for every path that has a first child | same code | ? |
| `NavRacingLineTracker.cpp:1009`<br>`NavRacingLineTracker::PickRandomSafeRacingLine` 004E1C10 | the random pick uses `NavRandom_Next() % static_cast<unsigned int>(count - 1)` over `count` candidates (indices 0..count-1), so the last candidate is never chosen; the one-candidate pick at line 498 uses `% count` | read | no |
| `NetBoardsReadLocals.cpp:50`<br>`NetBoardsReadLocals::Read` 00481C90 | `m_state = StateType_Failed;` runs when the guard at lines 30-31 is false (state Finding or Reading, or a guest), so a Read() during an in-flight request overwrites Finding/Reading with Failed (suspected, may be intended). | same code | no |
| `NetCollidable.cpp:112`<br>`NetCollidableList::NetCollidableList` 007AFD90 | `m_pObjects = new NetCollidable::NetCollidableObject[capacity];` is never freed: the destructor (lines 104-106) is empty and no delete[] of m_pObjects exists in the tree, so the array leaks **007AFC50 frees only the list itself.** | read | no |
| `NetMessage_LaunchWeapon.cpp:159`<br>`NetMessage_LaunchWeapon::SetParameters` 007FAEE0 | suspected: SetParameters resets m_racer (142) but not m_target; m_target is assigned only inside "if (props->m_pTarget != 0)" (159-162), so a null target keeps the previous value, which Write (72-77) then sends as a stale index instead of kNone10. | same code | no |
| `NovicePilotDetector.cpp:144`<br>`NovicePilotDetector::UpdateState_ChooseInvertY` 008B70B0 | suspected: `UpdateState_ChooseResetY` (the revert choice, popup kREVERT_Y) toggles `options.m_invertFlight`, the same field the invert choice toggles at line 98 (`options.m_invertFlight = options.m_invertFlight == 0;`); verify against the original which field revert uses. | same code | no |
| `NovicePilotsAid.cpp:170`<br>`NovicePilotsAid::GetRouteMarkers` 007D4CD0 | GetRouteMarkers indexes `m_pRoute->m_pSegments[first + i]` with no wrap at `m_pRoute->m_count`, while GenerateEvenlySpacedMarkers wraps (`if (++segment == m_pRoute->m_count) segment = 0;`); with count up to 0x20 a route shorter than first+32 segments is read past its end (suspected, not run) | read | fixed |
| `Race_GameType_Knockout.cpp:422`<br>`Race_GameTypeKnockout::UpdateLaps` 00795A90 | `m_gameOverSent = 1;` at line 422 and then `if (m_gameOverSent == 0)` at line 427: the GameWon send in that branch can never run. | read | no |
| `Race_GameType_Knockout.cpp:453`<br>`Race_GameTypeKnockout::UpdateMiniMapIcons` 00795B30 | (suspected) the mini map pulse phase is kept in `m_chaseHeading` (`m_frameTime * kPulseRate + m_chaseHeading`), and ResetTimer sets that same member to the heading `kChaseHeading`; the phase and the heading share one member. | read | no |
| `Race_GameType_Knockout.cpp:808`<br>`Race_GameTypeKnockout::UpdateRace` 00796950 | `pick` is computed from `static_cast<signed char>(random)`, so it can be negative and `candidates[pick]` indexes out of range; with count 0 the `%` is a division by zero. | read | fixed |
| `Race_GameType_Pursuit.cpp:694`<br>`Race_GameTypePursuit::PopulateSetup` 00780760 | m_vehicle.m_rounds[0].m_exposedTimeRange = attackTimeMin - attackTimeMin; is always 0; the other column read is Attack_Time_Max (compare line 1261 tuning.m_attackTimeMax); probably meant attackTimeMax. | read | no |
| `Race_GameType_PursuitMine.cpp:211`<br>`Race_GameTypePursuit::MineCollisionRacer` 008952B0 | `m_mines[index].m_playState \|= kMineFlag_Live;` runs after the `if` at line 161 for every call, so a mine that was not live becomes live when a racer touches it; the comment on line 210 says this is intended, but the live bit was only cleared inside the if. | read | no |
| `Race_GameType_Versus.cpp:824`<br>`Race_GameTypeVersus::InitVersusRacers` 007698E0 | `m_roundRacers[round] = found[round % count];` divides by zero when count is 0 (no AI racers; count is only set at line 826). | same code | fixed |
| `Race_GameTypeAllStarsMechanic.cpp:185`<br>`ASMMechanic::FixFault` 007AB950 | the weapons branch of ASMMechanic::FixFault tests `(m_racers[racer].m_given & (1u << kFault_Steering)) != 0` a second time (the same test as line 181) before `car->SetEnableWeapons(1);`; it should test `kFault_Weapons`, so the weapons come back only when steering was given | read | no |
| `Race_GameTypeBarriers.cpp:421`<br>`Race_GameTypeBarriers::AgeBarrier` 007AAA20 | `scale = age - gate.m_life;` in the shrink branch (life - age < 1) makes scale run from 0 down to -1, so the barrier is mirrored while it shrinks; a shrink to 0 needs `gate.m_life - age`. | read | no |
| `Race_GameTypeBarriers.cpp:621`<br>`Race_GameTypeBarriers::SetupBarriers` 007AB500 | `gap = ... % static_cast<unsigned char>(places - 2)` gives 0 for places > 3, which skips the middle barrier (the `if (gap != 0)` at 623), while the comment at 95 says the middle is never the gap when there are more than three places. | read | no |
| `Race_GameTypeBillyHatchet.cpp:1227`<br>`Race_GameTypeBillyHatchet::OnPostIntegrate` 0079F110 | m_pBall->Move(dt, x, y) passes stick X as forward and stick Y as sideways, but Move is declared Move(float dt, float forward, float sideways) (line 893); the arguments look swapped | same code | ? |
| `Race_GameTypeBoostChallenge.cpp:820`<br>`Race_GameTypeBoostChallenge::EliminatePlayer` 007A7A10 | PassTimeGate: `RequestRacerReaction(reaction, 0.0f, 1)` is already called at line 802 with the same reaction in the same function, so the racer's reaction is requested twice | read | no |
| `Race_GameTypeCaptureChao.cpp:501`<br>`Race_GameTypeCaptureChao::InternalRayCast` 0076EB20 | InternalRayCast finds the hit at results[i] (the loop test at line 499 is `results[i].m_hit != 0`) but then copies `*hit = results[0].m_point;`, so the point of result 0 is returned whichever result hit | read | no |
| `Race_GameTypeCheckpointChallenge.cpp:45` | `const int kRaceEvent_QuestionGate = static_cast<int>(HASH_TargetSmash);` names the question gate's race event with the TargetSmash hash; the file's own header says question gates raise mode event 4, so the event constant looks wrong (suspected) | same code | no |
| `Race_GameTypeConga.cpp:419`<br>`Race_GameTypeConga::ResetCounters` 00783C80 | ResetCounters loops `for (int i = 0; i < m_chainCount; ++i)` over the bot count, not the chain length m_chainLength[racerIndex]; the slots past the chain hold -1 (Reset clears every m_chainBots slot to -1), so `int index = bot` is -1 there and `mask \|= 1u << index` shifts by a negative amount (undefined behaviour). | read | fixed |
| `Race_GameTypeDriftChallenge.cpp:1703`<br>`Race_GameTypeDriftChallenge::ResetRacers` 0078F7E0 | `memset(m_passedGates, 1, 0xC00);` clears 0xC00 bytes, but m_passedGates is `int m_passedGates[12][256]` (Race_GameTypeDriftChallenge.h:114), 0xC000 bytes, so only the first 1/16 is set | read | ? |
| `Race_GameTypeDriftChallenge.cpp:1741`<br>`Race_GameTypeDriftChallenge::GetFinishedReason`  | `Race_GameTypeBase::ModeUpdate(SeClockManager::ms_pSE_RTTI_SINGLETON->m_frameTime);` ignores the dt parameter of ModeUpdate(float dt) (suspected, not confirmed against the base class) | read | no |
| `Race_GameTypeJetSetTag.cpp:1284`<br>`Race_GameTypeJetSetTag::Reset` 00777BB0 | the tag marker's placement is read from `m_tagGraffiti[i]` right after `m_tagMarkers[i]` was created (lines 1278-1280); it should read the marker's own node as the tag pyramid does at lines 1231-1235, and it is dereferenced without a HasNode check **0077A331: the marker takes the placement of the object 0xD00 further on (the graffiti); CreateEntities.** | read | no |
| `Race_GameTypeJetSetTag.cpp:916`<br>`Race_GameTypeJetSetTag::ModeUpdate` 007787D0 | the candidate is compared with `best` on the height-weighted distance (line 915-916) but `best` is then set to the unweighted `distanceSq` (line 922); the two metrics are mixed | read | ? |
| `Race_GameTypeRace.cpp:53`<br>`Race_GameTypeRace::UpdateCurrentPositions` 00763FE0 | `positions[numRacers - 1]` reads index -1 when `RaceHandler::m_iNumActiveRacers` is 0 (suspected, not confirmed) | read | fixed |
| `Race_GameTypeShinobi.cpp:750`<br>`ShinobiUI::UpdateDRC` 00790BC0 | `HideObject(Hash("HUD_4PLAYER_P3\\MINI_MAP_GROUP"), true)` repeats line 749; HUD_4PLAYER_P4 is never hidden (P4 likely meant) | read | no |
| `Race_GameTypeTilt.cpp:412`<br>`Race_GameTypeTilt::HostUpdate` 00794310 | `point = static_cast<char>(static_cast<char>(value) % static_cast<char>(m_spawnPointCount));` with char signed: a low byte >= 0x80 gives a negative remainder (e.g. -16 % 3 == -1), so point can be -1; the while tests (lines 413-414) do not catch it and Spawn(point) indexes m_spawnNodes[point] (line 695). | read | fixed |
| `RaceAppFrontEnd.cpp:2766`<br>`RaceApp_FrontEndManager::UpdateMenu_StartGame` 00660560 | `if (g_RaceApp_Cars[i] < 0 \|\| g_RaceApp_Cars[i] > static_cast<int>(m_carList.size()))` uses `>` so a car index equal to m_carList.size() passes; line 2770 then reads m_carList[g_RaceApp_Cars[i]] out of range **00660FF0.** | read | fixed |
| `RaceHandler.cpp:2481`<br>`RaceHandler::StopScenicCameras` 006AB760 | the random scenic pick can never run: m_CurrentCamera.m_index is set to -1 at line 2466 and the test `if (RaceHandler::m_CurrentCamera.m_index == 3)` at 2481 reads it after that, so the `index = RandDraw.genrand_u32() % count` branch is dead. **006AB93E and 006AB977, in StartScenicCamera.** | read | no |
| `RaceHandler.cpp:798`<br>`RaceHandler::Render` 006A7510 | GetRacerBehind scans `i < m_iNumCarsInRace` over m_pRacePositions, where the other place scans use m_iNumActiveRacers (lines 618, 638, 695); entries past the active count are stale. Suspected, not proven. | read | no |
| `RaceNetReplay.cpp:185`<br>`RaceNetReplay::Rewind` 00701EA0 | Rewind: `frame` is a reference to m_frames[m_frame] taken before the loop; line 190 `frame = m_frames[m_frame];` runs after `--m_frame`, so the earlier frame's data is copied over the original slot and the recording is overwritten | read | ? |
| `Racer.cpp:204` | `const double kRadToDeg = 57.29578f;` stores a float literal in a double: the value is 57.2957801818..., while 180/pi is 57.2957795130...; the constant is used only in GetStuntMatrix (lines 1766, 1789, 1794) for the stunt angles, so it was not patched because it changes the compiled values | read | no |
| `Racer.cpp:3276`<br>`Racer::OnNetMessage_ChangeNavLine` 006B82E0 | the null test `if (line == 0)` can never be true: `Siff::NavData::NavRacingLine* const line = &Siff::NavData::Navigation::s_pNavigation->m_pRacingLines[index];` (line 3274) takes the address of an array element, which is never null | same code | no |
| `RacerAllStarPower.cpp:221` | `SlXML::AccessF32(group, "effectFadeOutSpeed", &m_effectFadeOutSpeed, ...)` repeats line 220 exactly; the same member is read twice and one call is redundant or wrong **two reads, 006CF813 and 006CF83C.** | read | ? |
| `RacerCollisionListener.cpp:230`<br>`RacerCollisionListener::UpdateVehicleToVehicleCollisionGameplay` 007C4190 | OnPreSolve/UpdateVehicleToVehicleCollisionGameplay: the branch tests RaceHandler::m_pGameSecondaryType but calls `RaceHandler::m_pGameType->ProcessVehicleTovehicleCollision(racerA, racerB);`, so the secondary game type never gets the collision. | same code | no |
| `RacerCollisionResponseSlideWall.cpp:623`<br>`RacerCollisionResponseSlideWall::Process` 008D7050 | `if (Dot3(up, up).X() < 0.0f)` can never be true (a squared length is not negative), so the "both ways open" branch always picks Up and the Down choice is unreachable (the comment at 622 admits it measures up against itself). **008D7947-008D7966.** | read | no |
| `RacerCollisionResponseVehicleVehicle.cpp:247`<br>`RacerCollisionResponseVehicleVehicle::Process` 008D4E50 | the second racer's slowdown test uses racer A's clock: `if (slowdownB != -1 && slowdownB < 3 && racerA->GetTimeSinceLastKnownSlowdown() < params->m_collision.m_slowdownWeightTimer)`; the comment on line 246 says it is "timed with the first racer's clock", so it is a copy of the A branch with the wrong racer, not a choice the code makes elsewhere (line 242 uses racerA for A only). | read | no |
| `RacerEffects.cpp:443`<br>`RacerEffects::DestroyEffects` 0075FF10 | and 451-454: `m_contrails[0]->RemoveFromGraph(1)` runs twice with nothing clearing the handle in between; 447-450 and 456-459 do the same for m_contrails[1]. | read | no |
| `RacerHandOfGod.cpp:259`<br>`RacerHandOfGod::UpdateRespotChecks` 007BC0B0 | `speed` is a square root, so `if (speed >= 0.0f)` is always true and the else branch always clears the wrong-way timers and sign. The comment at lines 207-210 says "Otherwise, moving", so a speed threshold was probably intended (suspected). | read | ? |
| `RacerMarkerService.cpp:644`<br>`RacerMarkerService::UpdateNameTag` 00889960 | `if (faded >= 1.0f \|\| faded >= 1.0f)` tests the x value twice and never y; the comment at line 642 ("x is tested twice and y never.") confirms it. The y test is missing. **00889D25-00889D3D: the same value is compared twice.** | read | no |
| `RacerPlaneUpListener.cpp:251`<br>`RacerPlaneUpListener::Update` 007D3820 | from[k] indexes m_pSegments with m_blendPrevMarkers[k], which can be kNoMarker (0xFFFFFFFF): blending starts at line 217 after checking only the newer line's markers, so the older line's markers from line 211-213 may be kNoMarker when that line had no flight marker (suspected out-of-range index; line 254 and 260 handle the same markers but only after this read) **007D39CD.** | read | fixed |
| `RacerReactions.cpp:289`<br>`RacerReactionService::RequestReaction` 007C0BD0 | `++m_count;` after the memmove at 277 when m_count is already 8 and slot < 7: the entry at 7 is dropped but the count becomes 9 (array holds kMaxReactions = 8); the only guard, line 250, rejects slot >= 8. | read | fixed |
| `RacerReactions.cpp:397`<br>`RacerReactionService::FindHeadTrackTarget` 007C11B0 | `static const float maxRacerDistanceSq = rangeSq;` is initialised once, so later calls ignore their rangeSq (the comment at 376-377 says so); only 10000.0f is passed (line 458), so no effect yet. | read | no |
| `RacerView.cpp:402`<br>`CRacerView::Update` 008C0D10 | `place <= 2` has no lower bound, and line 404 indexes `shouts[place]`; a negative place (GetFinalPositionForRacer returning -1) reads out of range (possible) | read | fixed |
| `RankedMatchSort.cpp:30`<br>`RankedMatchSort::RankSort` 00817C20 | `for (int i = 0; peer->GetNumPlayers() != 0; ++i)` never tests i (the comment on line 29 admits it) and GetNumPlayers() does not change in the loop, so with players present the loop does not end; the test must be i < peer->GetNumPlayers(). | read | fixed |
| `ResourceList.cpp:124`<br>`ResourceList::GetResource` 0072A2E0 | GetResource(unsigned int index) reads entries->size() with no test of m_pEntries; m_pEntries is 0 after the constructor and ClearResourceList, and every other member tests m_pEntries == 0 first (GetSize, IsLoaded, UnloadResources) | read | fixed |
| `ResourceManager.cpp:263`<br>`ResourceManager::IsLoading` 006FE3A0 | IsLoading tests `if (range.first == m_entries.end())`. ResourceEntryMap is a std::map (ResourceEntryMap.h:7). For a name not in the map, equal_range returns an empty range whose first is the insertion point, not end(), so line 267 reads `range.first->second` of another entry. The test should be `range.first == range.second`. | read | no |
| `ScoringMoveService.cpp:1514`<br>`ScoringMoveService::HandleMessage` 007CE3E0 | `case HASH_Score_DriftchallengeTimeBonus3:` ends in `// fall through` into `case HASH_Score_GoldenaxeCaptured:` which awards kMove_GOLDENAXE_CAPTURED; every drift time bonus also awards the golden axe move unless a break was intended. Suspected missing break. **007D035F to 007D06FF.** | read | no |
| `SeAudio_Event_ParamControl.cpp:381`<br>`SeAudio_Wwise_ParamControl_InstanceNode::OnMessage` 004FE470 | FadeEvent(message->m_value, message->m_value) passes the one message value as both the event index and the fade time; the play branch at line 374 uses m_value once; not proven, no fade-time field is visible in this file | same code | ? |
| `SeAudio_Wwise_Environment_Node.cpp:418`<br>`SeAudio_Wwise_Environment_InstanceNode::UpdateListeners` 004FA080 | `strongest` is computed in the loop (lines 418-428) and never read or stored; the comment at line 389 says UpdateListeners finds the strongest environment, but m_value only gets the listener mean (line 417) | read | ? |
| `SeCollisionNode.cpp:374`<br>`SeInstanceCollisionNode::OnAddedToGraph`  | OnAddedToGraph calls SeInstanceTransformNode::OnRemovedFromGraph() (then UpdateCollisionEnabled), not an add call; the PC fold note says the bodies are identical, so confirm before changing | read | no |
| `SecondaryScreenManager.cpp:320`<br>`SecondaryScreenManager::CloneP` 006A1CA0 | `if (m_actAsPrimary == 0)` is nested inside `if (m_actAsPrimary != 0)` (line 317), so its SetDisplayMap and else arms never run; the same at 330, where `if (m_actAsPrimary != 0) SetSwipeScene(0); else SetSwipeScene(1);` always takes the first arm. | read | no |
| `SeGINodes.cpp:157`<br>`SeGiInstanceVolume::WorldPositionToGridIndex` 005123A0 | WorldPositionToGridIndex tests x <= cellsX (cellsX = gridWidth/cell + 1) and y < gridHeight/cell, but cellsY in InterpolationSamplesFromWorldPosition is gridHeight/cell + 1; the bounds disagree, so an index one past the last cell in x (or the y range) can be returned with no guard. | read | fixed |
| `SeInstanceNode.cpp:163`<br>`SeInstanceNode::GetTimeStep` 00568F90 | GetTimeStep case kTimeFrame_GlobalPlusParentPlusLocal with no parent returns node->m_time (a time value) while the parent branch at 161 returns the frame time; same pattern at 154 (suspected). | read | no |
| `SeLensFlareNode.cpp:977`<br>`SeInstanceLensFlareNode::TestOcclusion` 00533840 | `static_cast<float>(visible) / static_cast<float>(expected)` divides by `definition->m_occluderMaxPixels`, which is an editor attribute that can be 0 (suspected, not confirmed) | read | fixed |
| `SeLight.cpp:400`<br>`lLight::SlLight`  | `m_boundingSphere.Set(box);` is repeated unchanged on line 401 (harmless, probably a copy error; not patched because it changes the compiled code) | same code | no |
| `SeMaterial.cpp:235`<br>`SeDefinitionMaterialNode::CreateRuntimeMaterial_RT_Task` 0054D720 | the block `if (material->m_stateCount != 0) { material->m_pStates[0].Set(state); }` is written twice in a row (lines 235-238 and 239-242); the second copy is a duplicate. | read | no |
| `SeNodeBase.cpp:777`<br>`SeLimbo::Empty` 00501570 | SeLimbo::Empty busy loop: m_busy.Remove(m_busy[i]) moves the last element into index i and ++i then skips it, so that node is not checked in this pass (the comment at lines 753-756 says so). | read | no |
| `SeParticleEmitter.cpp:213`<br>`SeInstanceParticleEmitterNode::OnRemovedFromGraph` 0051E4C0 | OnDelete calls `m_pEmitter->RemoveFromSystem();` twice in a row (213 and 214); the second call is a repeat, check whether something else was meant | read | no |
| `SeSceneGraphWindowCache_v2.cpp:650`<br>`Cache::DoCleanGraph` 00551BB0 | DoCleanGraph stores the transform count from the update list: `line.m_uTransformNodeCount = Cache::ms_tNodeManipulation1.GetActiveCount();` (ms_tNodeManipulation1 is the update/render list; the transform list is ms_tNodeManipulation2, see lines 399-400 and 653-655). The same wrong list is used at lines 693 and 745 (`open.m_uTransformNodeCount = Cache::ms_tNodeManipulation1.GetActiveCount() - ...`); DoCleanUpdate uses ms_tNodeManipulation2 for the transform count (lines 802, 830, 857, 964) **0055436C-00554385 and 0055465D-00554671; what it does to the picture is not known.** | read | no |
| `SeSpline.cpp:764`<br>`SeInstanceSplineNode::OnChildRemoveFromGraph` 00572C40 | `memmove(&points[index], &points[next], points.GetSize() * 4 - next);` mixes an element count with a byte count; the byte count should be (points.GetSize() - next) * 4. As written it moves 4*count - next bytes, which writes up to 3*index - 1 bytes past the last element when index is not 0 and reads past the array end. | read | fixed |
| `SeTimeLineAttributes.cpp:63`<br>`SeDefinitionTimeLineEventNode::OnRegisterAttributes` 00573780 | the EndMessage combo strings are added with m_startMessage.AddMessageComboStrings(child) instead of m_endMessage.AddMessageComboStrings(child) (the child is the EndMessage attribute). | same code | no |
| `SeWindow.cpp:678`<br>`SeWindowNode::UpdateRenderThreadCamera` 005404E0 | UpdateRenderThreadCamera: the orthographic branch sets payload->m_fovY = node->m_height while the perspective branch uses m_fov; suspected, not proven | same code | ? |
| `SeWindow_Attributes.cpp:26`<br>`SeWindowNode::OnRegisterAttributes` 0054C270 | "Viewport_Right" is registered on &m_rect.m_top (the Top field); the attribute name and the field disagree (the attribute is probably "Viewport_Top", or the field is wrong) | same code | no |
| `SeWindow_Tasks.cpp:58`<br>`SeWindowManager::DestroyActiveWindows_Task` 0055DDA0 | `delete ms_pActiveRenderTaskWindows;` leaves the pointer set (line 59 nulls only ms_pActiveRenderWindows), so a second DestroyActiveWindows_Task dangles | read | fixed |
| `SlAeroplane.cpp:111`<br>`SlAeroplane::OnAddToWorld` 004AC330 | vs 117 the bullet ray is added through `m_bulletCollision.m_pBody->m_pWorld` but removed through `m_bulletCollision.m_ray.m_pWorld` (suspected asymmetry). | read | no |
| `SlBoatSetupSaveLoad.cpp:132`<br>`BoatControlsSetup::SerialiseSetup` 004BB630 | `ControlMapPower_WiiNunchuk` is bound to `m_controlMapPower[3]`, the same slot as `ControlMapPower_WiiRemote` on line 131; index 4 is never written and the array is `float m_controlMapPower[7]`. | same code | no |
| `SlCameraBase.cpp:21`<br>`lCameraBase::SlCameraBase`  | `memcpy(m_name, name, sizeof(m_name));` reads 32 bytes from `name` whatever its length (comment line 20), so a shorter string is over-read; suspected, the comment says this is intended | read | fixed |
| `SlCarGearbox.cpp:125`<br>`CarGearbox::Reset` 004B5D10 | GetMaxSpeed: `const int gears = static_cast<int>(m_pSetup->m_mUNumGears);` then `if (gears == -1) { speed = kUnlimited; }`; the count is unsigned, so the test only matches 0xFFFFFFFF, and with zero gears (the comment says "unlimited without gears") it reads `m_topRotations[0] / m_finalRatios[0]` instead. | same code | no |
| `SlCarRollingRoad.cpp:225`<br>`CarRollingRoad::DoRollingRoad` 004D88A0 | `distances[distanceCount] = distance;` has no bound check against distanceCapacity; after done = 1 (line 258) the remaining substeps of the same frame still run this branch, so distanceCount can reach distanceCapacity and write past the array (possible overrun, depends on substep count) **004D8D42 stores with no compare; whether the count can get there is open.** | read | fixed |
| `SlCarSetup.cpp:289`<br>`arSetup::CarSetup`  | `m_wheels[2].m_suspension.m_mFAntiPitch *= m_wheels[3].m_suspension.m_mFAntiRoll;` pairs the wheel 2 pitch with the wheel 3 roll; line 290 is the wheel 3 pair, so the index looks wrong. **004BA9D9-004BA9E5; both wheels start with the same values, so the result is right.** | read | no |
| `SlCarWheel.cpp:558`<br>`CarWheel::CalcTyreCurveAndForces` 004D3DE0 | `m_maxForwardForce = model->m_peakForwardForce * m_sideFriction;` and :559 `m_maxSideForce = model->m_peakSideForce * m_forwardFriction;` use the friction of the other direction (the forces are scaled by m_forwardFriction at 569 and m_sideFriction at 570) | same code | no |
| `SlCollisionAlgorithmSphereTriangle.cpp:77`<br>`SlCollisionAlgorithmSphereTriangle::ClosestPointOnTriangleToPoint` 0043DAF0 | edge BC point is `toC / bcDenominator * (c - b) + a`: the base is a, not b, so the point is not on segment BC; the header comment says the executable does this | read | no |
| `SlCollisionRay.cpp:249`<br>`SlCollisionRay::GetRayResultFillIn` 004319B0 | the insertion shift runs `for (k = last; k != 0; --k)` down to index 1 instead of stopping at `at` (`k > at`). Proof: 4 results a(1.0), b(2.0), c(3.0), new hit 2.5 (at = 2): after the loop the slots read a, a, b, c, and writing &m_pResults[2] overwrites b, leaving a, a, new, c. | read | ? |
| `SlCollisionRay.cpp:65`<br>`SlCollisionRay::RayCast` 004312D0 | `const unsigned int count = m_numHits != 0;` gives 0 or 1, not the hit count. The loops at 71 and 99 and the test `m_numHits == count` at 106 then only handle the first cached hit (with 3 cached hits only result 0 is re-tested, and castAgain is cleared only when there is exactly one hit). | read | no |
| `SlCollisionRayGroup.cpp:166`<br>`SlRayCastGroupTriangleCallBack::ProcessTriangle` 004C1DE0 | `v[1]` and `v[0]` are read (lines 166-167) before the `if (v != 0)` test at line 212, so that test cannot guard the vertices | read | fixed |
| `SlCollisionRayGroup.cpp:59`<br>`InternalRay::GetRayResultFillIn` 004C1910 | the shift loop `for (unsigned int k = last; k != 0; --k) m_pResults[k] = m_pResults[k - 1];` moves every kept result down, not only those from `at` (the loop body is the only shift and line 67 returns &m_pResults[at]); entries below `at` are copied up, so m_pResults[0] is duplicated at [1] and the results stop being sorted by distance | read | ? |
| `SlCollisionSweepAndPrune.cpp:270`<br>`SAPEndPointArray::InsertTwoSpaces` 00433CC0 | InsertManySpaces: for (unsigned int i = m_count - count - 1; i >= positions[0]; --i) underflows: on an empty axis m_count == count so i starts at 0xFFFFFFFF (InsertTwoSpaces guards this case with if (m_count == 2) return;), and when positions[0] == 0 the unsigned test i >= 0 never ends the loop, so m_pData is indexed out of range | read | fixed |
| `SlCollShapeBox.cpp:25`<br>`SlCollShapeBox::CreateBox` 0042C6C0 | CreateBox(min, max, centre) sets half = min - centre = -(max - min) / 2, a negative extent, and passes it to CreateBox(halfExtents); SetHalfExtents then stores negative half extents (suspected; verify against the callers). | read | no |
| `SlCollShapeConvex.cpp:10`<br>`SlCollShapeConvex::UpdateAABB` 00436ED0 | minimum and maximum are default-constructed SlVector4 (SlVector4() {} in SlVector4.h:18, no initialisation) and are only set at i == 0 inside the loop; with GetNumVerts() == 0 lines 28-34 store them into m_aabb, so the comment's "empty box" is not what happens. | read | fixed |
| `SlDebug.cpp:102`<br>00605610 | `written = _vsnprintf(text + prefixLength, needed, format, args);` gives only `needed` bytes, but the text is `needed` characters plus a terminator, so the output is truncated, _vsnprintf returns -1, and line 104 `int end = written + prefixLength` ends one character early (the fallback path loses its last character and the terminator goes in the wrong place) | read | no |
| `SlDecompBatch_MuxFile.cpp:227`<br>`SlDecompBatch_MuxFile::Event` 00418570 | Event(): after "this->~SlDecompBatch_MuxFile(); g_SlDecompressAllocator.m_pFree(this);" (lines 227-228, reached when the count hits 0) the function keeps going: line 233 reads m_pStream, line 256 calls Release() on the freed object; there is no return. | read | fixed |
| `SlFileProjectConfigLoader.cpp:177`<br>`SlRuntimeProjectConfigLoader::LoadProjectConfig` 0060B590 | text[size - 1] = '\0' writes the terminator over the last byte read (handle->Read(text, size, ...) at line 174 fills text[0..size-1]), so text[size] is never set; g_SlRuntimeConfig_script = text (line 178) then reads past the malloc(size + 1) block until a NUL. The terminator index should be size. | same code | no |
| `SlGamePad.cpp:68`<br>`SlGamepad::UpdateState` 00611E30 | `if (value > m_analogScale[to])` with an empty body `{ }` (lines 68-70): the clamp or store this test was meant to guard is missing. | read | no |
| `SlGIDeferredShadingTask.cpp:149`<br>`lSceneDeferredGIShadingTask::SlSceneDeferredGIShadingTask`  | RenderGiLight runs `SlSimdMath::ConstantAt(&g_SlSceneDeferredGIShadingTask_Zero).Store(m_vectorC);` every frame, so the third vector SetEnableGi stores (line 78) is zeroed before it is read at line 163 (`constants[0x28 + i] = (&m_vectorC.X())[i];`). | read | no |
| `SlInputDevice.cpp:107`<br>`lInputDevice::SlInputDevice`  | `for (unsigned int i = 0; i < 0x23; ++i) m_channelMasks[i] = (1 << i);` shifts an int by 32 to 34 (undefined behaviour; x86 wraps the count, so the masks above bit 31 repeat the low ones). | read | fixed |
| `SlKeyboard.cpp:156`<br>`SlKeyboard::GetKeyFriendlyName` 0061A180 | `case kSlKey_Slash: return SlStringT<char>("//");` names the '/' key "//"; the keypad divide key (line 214-215) is labelled "/" | read | no |
| `SlKeyboard.cpp:158`<br>`SlKeyboard::GetKeyFriendlyName` 0061A180 | `case kSlKey_International3:` (0x89, SlKeyboardRecord.h:109) shares the label "Caps-lock" with kSlKey_CapsLock (0x39, line 157); the same happens for kSlKey_International4 (0x8A) "Scroll-lock" (line 187-188) and kSlKey_International2 (0x88) "Num-lock" (line 212-213), so these key names are wrong | read | no |
| `SlMemoryManager_SmallBlock.cpp:40`<br>`SlMemoryManager_SmallBlockElement::Clear`  | `for (unsigned int n = static_cast<unsigned int>(m_pEnd - m_pFirst) / m_blockSize; --n != 0; )`: for a pool with no blocks (m_pEnd == m_pFirst) n is 0, --n wraps to 0xFFFFFFFF and the loop keeps writing free-list links past the end of the pool **0041F001; no pool in the table of the game is empty.** | read | fixed |
| `SlModel.cpp:917`<br>`SlModel::CmdInstanceNodesSphere` 004239B0 | SlModel_SkinVertices one-by-one loop: `SlSimdMath::SlVec(skinned[f]).StoreUnaligned(*outFrames);` runs for every f with no advance of outFrames inside the loop, and outFrames += frameCount only follows the loop, so all frameCount frame vectors of a vertex are written to the same slot and only the last survives (the batch paths write distinct slots) | read | no |
| `SlResourceDatabase.cpp:352`<br>00627390 | UnregisterData does secondData += chunk->m_secondOffset after chunk has been moved to the next chunk, so the offset applied is the next chunk's; RegisterData (line 560) adds the current chunk's offset before advancing. On the last chunk it reads chunk->m_secondOffset at end (past the data). Different second-buffer offsets per chunk, so the unregister walks the wrong second data | read | fixed |
| `SlSceneFogTask.cpp:141`<br>`SlSceneFogTask::Process` 0064BFF0 | fovX is read from the member camera->m_fovY while fovY uses camera->GetFovY(); the x half angle and the y half angle come from different sources (suspected) | read | no |
| `SlScenePostObject.cpp:23`<br>`SlScenePostObject::Is` 004DC630 | Is() compares the id with SlSceneCamera::ClassId() as the "base" test, but SlScenePostObject derives from SlSceneRtti (SlScenePostObject.h:10), so the second test is against an unrelated class. | same code | no |
| `SlSceneTask.cpp:61`<br>`SlSceneTask::VisibilityCallback` 00636040 | SlSceneTask::Is returns true for SlSceneCamera::ClassId(), but SlSceneCamera derives from SlSceneObject (SlSceneCamera.h:10) and SlSceneTask derives from SlSceneRtti (SlSceneTask.h:18), so the comment at lines 53-54 ("its own id or its base's") does not match the code. | same code | no |
| `SlSceneTonalBloomColourGradingTask.cpp:1421`<br>`SlSceneTonalBloomColourGradingTask::Process` 00633070 | both branches of `if (m_fxaaOn != 0 && m_fxaaVersion < 2)` assign `m_composite[0]` (lines 1423 and 1427); the `m_output` assignment at line 1415 is overwritten, so the FXAA choice has no effect here. | read | no |
| `SlString.cpp:24`<br>`SlStringT<T>::IntReserve`  | and 45-48 IntAssign(string, text, length) calls IntReserve, which deletes the old m_pData (line 32) before memcpy reads text (line 47); same aliasing defect when text is the string's own buffer and it must grow. Suspected, not patched. | read | fixed |
| `SlString.cpp:489`<br>`SlStringT<T>::SetSubString`  | SetSubString frees m_pData (489-492) before IntAssign reads text + start (499); when text points into this string's own buffer (self substring) the read is use-after-free. Suspected, not patched. **00604022 frees, 00604042 copies; the only caller passes another string.** | read | fixed |
| `SlString.cpp:643`<br>`SlStringT<T>::IntSprintf`  | a '%' as the last character of a format: *++format reads the terminator, c becomes 0, the loop then does ++format past the terminating NUL and reads on (line 809-810). Suspected, not patched. **00604624-00604630; no format that ends so is known.** | read | fixed |
| `SlThread_Platform.cpp:67`<br>`SlThread_Platform::Run` 00605D40 | `else if (copy.m_priority <= -30)` can never run: the test on line 63 `if (copy.m_priority <= -15)` already takes every value at or below -30, so THREAD_PRIORITY_LOWEST is unreachable. | same code | no |
| `SlThreadGateBank_Platform.cpp:36`<br>`SlThreadGateBank_Platform::Wait` 00605E10 | Wait() waits on gate.m_event a second time in the same condition (`&& WaitForSingleObject(gate.m_event, INFINITE) == WAIT_OBJECT_0)`) after the first wait has consumed the signal, so the thread can block again; check against the intent | same code | no |
| `SlThreadScratch.cpp:36`<br>`SlScratchLanes::Layout` 00440C00 | SlThreadScratch_Init puts the thread's arrays at `memory + size * count`, but m_lanes.Layout() (lines 14-16, run at 36 and again in SlThreadScratch_Advance at 103) puts its arrays at `m_memory + m_stride * m_count` with stride = size rounded up to 16; when stride - size < 12 the two array blocks overlap and Layout() overwrites g_tlsThreadLocalStorage.m_starts/m_tops/m_ends (suspected, not run) | same code | no |
| `SlTiltSensor_Platform.cpp:244`<br>`SlTiltSensor_Platform::StoreSensorProperty` 00615700 | `sprintf(m_sensors[id].m_name, name.AsChar(), "%s")` uses the sensor's friendly name as the printf format string into a 0x400 buffer; a '%' in the name corrupts the output and nothing bounds the write. **0061584A-00615861; the name comes from the device.** | read | fixed |
| `SlTouchPad.cpp:391`<br>`SlMouseTouchPad::UpdateTouchDatabase` 00619B80 | `const float y = m_cursorX;` in the press branch of SlMouseTouchPad::UpdateTouchDatabase: y takes the cursor x, while the held branch uses `m_record.m_y = m_cursorY;` (line 367) and the touch is mapped from m_cursorY via Transform(...) (line 368 and 397). The comment at 302-305 says this is intended, so it is listed, not patched. **00619DE8.** | read | no |
| `SlTouchPad_Platform.cpp:129`<br>`SlTouchPad_Platform::ClearTouch` 00612B30 | `if (slot >= 0xF \|\| shortId == 0)` lets slots 10..14 reach m_records[slot] (declared [10]) **00612B3A; the two arrays lie 0x230 bytes apart, ten records.** | read | fixed |
| `SlTouchPad_Platform.cpp:250`<br>`SlTouchPad_Platform::UpdateTouchDatabase` 00612DD0 | `batch->m_inputs[k].dwFlags` indexes the batch by the mapped slot k (k < m_mapped, may exceed count) instead of the input whose dwID is m_windowsIds[k] **0061312B: the index goes up with the mapped touches, whatever the size of the batch.** | read | fixed |
| `SlTouchPad_Platform.cpp:325`<br>`SlTouchPad_Platform::UpdateTouchDatabase` 00612DD0 | held time is divided by 1000000.0f with the comment "ticks are microseconds", but GetTickCount returns milliseconds, so the held seconds come out 1000 times too small | read | no |
| `SlTouchPad_Platform.cpp:71`<br>`SlTouchPad_Platform::GetTouch` 006128E0 | `if (slot >= 0xF)` lets slots 10..14 index m_records/m_lastRecords (declared [10], SlTouchPad_Platform.h:24-25) | same code | fixed |
| `SoundInput.cpp:39`<br>`SoundInput::InputOn` 00488D70 | InputOn overwrites m_pRing with a new 0x2B110 block without freeing the block from the constructor (line 23) or the one InputOff made (line 71); the destructor (lines 32-35) only calls InputOff, which also allocates without freeing, so m_pRing is never freed and each InputOn/InputOff pair leaks a block. | read | no |
| `ST_EmTextureManager.cpp:228`<br>`t2DSysMap<T>::ReAlloc`  | ReAlloc allocates m_capacity - m_growStep bytes (no * sizeof(Entry)) after m_capacity was already reduced at line 227, but line 231 copies m_capacity * sizeof(Entry) bytes into it: heap overflow. Grow (line 212) sizes its allocation as (m_growStep + m_capacity) * sizeof(Entry). **004A1833-004A185C; needs more than 1024 menu textures at once, then fewer than 1024.** | read | fixed |
| `StickerFunctions.cpp:401`<br>`RewardProcessing::FindInterestingStuff` 008C2610 | `Interesting* const found = new Interesting[numStickers];` is never initialised (POD array), and the comparison at line 442 `static_cast<int>(found[sticker].value)` reads the slot at the sticker's index, not the entries written from index 0 (`out` at line 420), so it compares against uninitialised heap memory. | read | fixed |
| `SumoNetMatch.cpp:1461`<br>`NetMatch::read_input` 00473E00 | RaceNetDebugPrintf("Wanted to join lobby : %uul", request->m_steamIDLobby.ConvertToUint64()) gives a 64-bit value to %u and a stray literal "l"; format and argument do not match; diagnostic only **0047F02E; only the log is wrong.** | read | no |
| `SumoNetMatchOptionsState.cpp:209` | `m_lobbyName[length] = '\0';` with length = packet.Read(6) (0..63) while m_lobbyName is char[56] (NetMatchOptionsState.h:77); ReadString at line 207 and PeekString at line 337 also write length bytes into it, so a length of 56..63 overflows. **004709D6-004709F9, in NetMatchOptionsState::Read; the constructor gives the size, 0x38.** | read | fixed |
| `SumoNetMatchRosterGenerator.cpp:274` | `for (int localUser = m_playersPerTeam; localUser < 1; ++localUser)` never runs when m_playersPerTeam >= 1, so the first clearing loop in ClearErroneousSlots clears nothing for the columns past the team; the loop bound looks wrong (suspected, not verified against the caller) | read | no |
| `SumoNetParty.cpp:585` | NetParty::RemovePeer: --m_numPeers; without moving the last live slot into the freed index; the loops at lines 601 and 615 scan only m_peerSlots[0 .. m_numPeers-1], so the peer that was in the last slot becomes unreachable (not updated, not reset, not removed). | read | no |
| `SumoNetTestBed.cpp:74`<br>`NetTestBed::UpdateReliableTest` 00484D40 | `const int bits = NextTestRandom() % 32 + 1;` (line 73) gives 1..32, and `(1 << bits) - 1` shifts an int by 32 when bits is 32: undefined behaviour, so the value mask is wrong for 32 bits (comment at line 62 says 1 to 32 bits). **00484689, in SumoNetStats_SendNextTest; for 32 bits it always sends 0. Test code.** | read | fixed |
| `SumoNetVoiceSteam.cpp:140`<br>004840D0 | `RaceNetDebugPrintf("VOIP %d to %016llx - %016llx\n", chunkSize, *id, stream);` - *id is a NetOnlineId struct (its fields m_low, m_high, m_index are used at line 71) passed to a %llx variadic argument, and stream is a pointer: undefined behaviour in the call. | read | fixed |
| `SumoPlatformSupport.cpp:469`<br>`SumoPlatform::ShowUI` 0048B860 | the second `_stricmp(name, "japanese") == 0` can never run, the first test at line 419 returns, so `*language = 17` is dead | same code | no |
| `SumoPresence.cpp:60`<br>`SumoPresence::Update` 0048D8F0 | `info == m_info;` compares and discards the result, so the callback's data is never stored in m_info (likely `m_info = info;`). | read | no |
| `TargetingSystem.cpp:78`<br>`TargetingSystem::IsBlockedBetween` 008B7BB0 | `SplatX(Sqrt(LengthSq3(direction)) - SlVec::Splat(-5.0f))` is length + 5, so a hit anywhere before length + 5 counts as blocked; the comment at lines 65-66 says "more than 5 short of its end". | read | no |
| `TextureObject.cpp:84`<br>`CTextureObject::SetNewTexture` 00495F00 | SetNewTexture(id): line 77 accepts an id the tool texture manager knows, but line 84 looks the texture up only in m_pSceneData->m_textures, so a manager-only texture returns 1 without changing m_pData->m_pTexture, against the comment at lines 70-71 (a texture known to the tool's texture manager becomes the object's). | same code | no |
| `TickerMessage.cpp:118`<br>`MessageManager::Update` 006B0070 | `m_queue.Pop();` then `record.m_timer = record.m_holdTime;` writes through `record`, a reference taken from `m_queue.Front()` before the pop (suspicion, depends on the queue). **0070FF66-0070FF70; the place written is in the queue and already free, so it is harmless.** | read | no |
| `Track.cpp:1002`<br>`Track::InitPVS` 00735390 | `entity->IsA(SeInstanceNode::m_SE_RTTI);` discards its result and `file` (the parameter of Track::InitPVS, lines 992-1004) is never read, so no PVS is loaded from the creation data. | read | no |
| `Track_LightSetInfo.cpp:1172`<br>`LightSetInfo::InitLightSetAnims` 008664F0 | the marker distances are written to m_pPairs[j] (markerPair) while the node, set and folder fields are written to slot (m_pPairs[paired]), so when a start is skipped by the continue at 1170 the two indices diverge: markerPair->m_startMarker = startList[j].m_distance; slot->m_pStartNode = from; (lines 1163, 1171-1172, 1180) | read | fixed |
| `Traffic.cpp:812`<br>`Traffic::Update` 0073D810 | `if (m_link == 1)` is nested inside `if (m_link == 1 && partner != 0 && ...)` (line 796), so the else branch after it (clears the link) can never run. | read | no |
| `UIDataFunctions.cpp:709`<br>`RaceFinishOrder::SetPlace` 0085CF30 | the WON / LOST branch is unreachable: `if (racer->IsDRCPlayer() != 0)` and Racer::IsDRCPlayer (Libraries/Race/Source/Racer.cpp:1506) is `int Racer::IsDRCPlayer() const { return 0; }`. | read | no |
| `User.cpp:690`<br>`User::UpdateProgressionAwards` 006D41A0 | victoryLane and gale are computed by the GP loop (lines 659-678) and then overwritten by the cProgressUnlockHelpers calls at 690-691 before any read, so the loop's values for those two flags are dead (suspected: the loop result was probably meant to be used) | read | no |
| `VehicleModel.cpp:1585`<br>`VehicleModel::UpdateBrakeLights` 007B7290 | the tank track render task is given &m_trackMaterial (a VehicleMaterial, size 0x24) while OnUpdateTankTrackMaterials (line 382) reads the data as TankTrackTask and uses task->m_scroll (line 392), which lies past the material; m_trackScroll (line 1581) is never copied into any task, so the scroll never reaches the buffer | same code | ? |
| `ViewportOverlayNode.cpp:513`<br>`SeInstanceViewportOverlayNode::SendHudMessages` 00652A70 | `HandleMessage(HUD::HUD_MSG_RETICULE_SHOW, view, params, 0);` passes a filled three-entry `params` with count 0, while line 429 passes its four-entry array with count 4 (suspicion). | read | no |
| `Water13QuadVisitor.cpp:243`<br>`SimulationGroupVisitor::VisitSimulation` 004649F0 | the group visit's leaf ring holds 256 entries with head and tail as the only state (empty is head == tail, line 261); a 256th queued quad moves head onto tail, and the ring is then read as empty or overwritten; nothing bounds the leaf count (the pushes at lines 242-248 have no check) | read | fixed |
| `WeaponEffect_Blast.cpp:169`<br>`WeaponEffect_Blast::UpdateEffect` 007F8260 | powf(setup->m_baseMass / racer->m_models[eVehicleType_Car].m_pBody->m_mass, ...) uses the car body mass for every vehicle type (suspected) | read | no |
| `WeaponEffect_Flippy.cpp:304`<br>`WeaponEffect_Flippy::StartTransitionPFX` 007D7980 | the transition-particles reparent test reads the flip particles' system, not the transition particles': `if (*m_pTransitionParticles->GetSystem() != 0 && (*m_pFlipParticles->GetSystem())->GetParent()...` (should test m_pTransitionParticles; m_pFlipParticles can be 0 here, the guard at 291 only covers it inside its own block) | same code | fixed |
| `WeaponEffect_IceCannon.cpp:164`<br>`WeaponEffect_IceCannon::StartStatusParticleEffect` 007F4FD0 | `if (level <= 3)` with `const unsigned int effects[3]` (line 161) reads effects[3] when level is 3; unreachable while kMaxStrength is 3 (WeaponEffect_IceCannon.h:22), but the bound is one too high | same code | fixed |
| `WeaponLauncherManager.cpp:525`<br>`WeaponLauncherManager::Update` 006F9960 | `for (unsigned int i = 0; i < m_numPending; ++i)` only visits the first m_numPending slots, but Destroy (lines 499-507) stores into the first empty slot up to kMaxPending and Update's removal leaves holes: with pending [A not ready, B ready, C not ready], after B is freed m_numPending is 2 and C in slot 2 is never checked again. | read | no |
| `WeaponObject.cpp:1139`<br>`WeaponObject::ApplyFullWeaponEffect` 006C3EA0 | (suspected) hitDirection is bound to racer->GetPhysPosition() (line 1139), the same call as hitPosition (line 1140), and hitDirection is then passed as the direction argument of ApplyFullWeaponEffect (line 1141); the direction is taken from the position | read | ? |
| `WeaponObject_Blast.cpp:340`<br>`WeaponObject_Blast::CreateCountdownAnimEffect` 007EB1E0 | CreateCountdownAnimEffect null-checks its parameter `weapon` (`if (weapon == 0 \|\| RaceHandler::m_pWorld == 0)`, line 330) but then takes the owner from `m_pWeaponObject->m_pOwnerRacer` (`Racer* const owner = m_pWeaponObject->m_pOwnerRacer;`), so the checked object and the used object can differ (a sibling function uses `weapon->m_pOwnerRacer`) | same code | no |
| `WeaponObject_Mine.cpp:1114`<br>`WeaponObject_Mine::RessolveTrackCollision` 0073AEC0 | `((flags & 8) \| 0x200) != 0` is always true, so the test reduces to `(flags & 0x90020) != 0`; check the intended flags. | read | no |
| `WeaponObject_Rocket.cpp:1128`<br>`WeaponObject_Rocket::ChangeLaunchGroupTargetting` 007DD5D0 | both arms return 1 (`if (MoveMask(...) != 0) return 1; return 1;`), so the speed threshold tested in AllowCollision has no effect (suspected dead branch) | read | ? |
| `WeaponObject_Rocket.cpp:1199`<br>`WeaponObject_Rocket::HandleCollisionWithSurface` 007DD780 | `((flags & 8) \| 0x200) != 0` is always true (0x200 is set), so only `(flags & kSurface_Blocking) != 0` decides the result | same code | no |
| `WeaponObject_Shield.cpp:384`<br>`WeaponObject_Shield::Update` 007E1840 | `m_params.m_targetAngle[slot] = angle;` is overwritten by `target = 0.0f;` at line 385, where `target` is the reference bound at line 342 to `m_params.m_targetAngle[slot]`; so the `angle` computed in lines 345-383 never reaches the state (line 388 then lerps from 0). **007E1D75, 007E1D7D.** | read | no |
| `WeaponPodManager.cpp:292`<br>`WeaponPodManager::GetNextWeaponForPlayer` 0048ED90 | suspect: GetNextWeaponForPlayer returns `kWPN_MAX_TYPES` for a null racer, while every other no-weapon path returns -1 (`return -1;` at line 311) | read | no |
| `WeaponSetup_AllStar.cpp:148`<br>`eaponSetup_AllStar::WeaponSetup_AllStar`  | Create records m_weaponType and the racer link only under `if (m_pRocketGroup != 0)`, and m_pRocketGroup is set only for kWPN_ROCKET_ALLSTAR; mine and blast weapons never record their type or racer. Serialise (line 91) has the same gate, so the mine and blast groups are never written. | same code | no |
| `WeaponTargetAquisition.cpp:111`<br>`WeaponTargetAquisition::IsBlockedForLockOn` 007F46A0 | `return static_cast<unsigned char>(racer->m_statusController.m_activeStatusMask & status_AllStar) == 1;` - status_AllStar is 0x00000040 (status_type.h:15), so the masked value is 0x40 or 0 and never 1: the all-star test in IsBlockedForLockOn always fails. | read | no |

## 8. CRI library

12 notes on the film and sound library, each compared with the exe on 2026-12-23.

| Where | Note | Evidence | `enhanced` |
|---|---|---|---|
| `cri_cs.cpp:82` | criCs_Leave's error text reads "E2006081805:EnterCriticalSection function has failed."; probably a copied string (low confidence). **008FF03C pushes that text.** | read | no |
| `cri_delegate.cpp:194` | the affinity test is inverted: `if (GetProcessAffinityMask(GetCurrentProcess(), &process, &system) != 0) { process = 0xFFFFFFFF; }` sets the mask to all bits when the call succeeds and leaves `process` uninitialised when it fails; the test should be `== 0` **00928BF9-00928C04.** | read | fixed |
| `cri_sjrbf_criheap.cpp:28` | `sj->m_interface->m_destroy = criSj_DestroyByHeap;` is outside the `if (sj == 0)` block (lines 24-27), so it runs when criSjRbf_Create returned 0 and dereferences null **0090257D follows the free with no test.** | read | fixed |
| `cri_sjuni_criheap.cpp:29` | when criSjUni_Create returns 0, `criHeap_Free(heap, work);` runs but there is no return or else, so `sj->m_interface->m_destroy = criSj_DestroyByHeap;` dereferences a null `sj`. **00902495 follows the free with no test.** | read | fixed |
| `cri_usfdmx.cpp:174` | criUsfDmx_Stop has an empty `for (;;) { }` when a given chunk has null data or zero size; it spins forever (suspected: may be a deliberate trap, but it is a hang on bad data). **008FF6AC jumps to itself; it needs a stream that reports data but gives an empty chunk.** | read | fixed |
| `crimveasy_memreader.cpp:133`<br>`CriMvEasyFileReaderMem::parsePath` 008FF280 | parsePath copies the address digits into `number` with no terminator, then strtoul (143) reads past them into uninitialised stack (the comment says the original does this; flagged for the record) **008FF2F2: the first number is not ended; the second one is, after a clear.** | read | fixed |
| `crimveasy_player.cpp:797`<br>`CriMvEasyPlayer::executeCuePointServer` 008F7870 | cue-point start is 1000 times too large: `const float start = static_cast<float>(seek_frame_id * 1000.0 / static_cast<float>(stmprm.framerate) * 1000.0);` while GetTime (line 672) uses `seek_frame_id * 1000.0 / framerate` for the same value in ms; the cue loop then skips every cue with `if (!(at < start))` once seeked past frame 0. **008F7957 and 008F796C multiply by 1000 twice; only after a seek.** | read | no |
| `crimvply_amng.cpp:310` | `if (track == amng->m_pAdec[i]->m_track)` dereferences m_pAdec[i] before the `adec != 0` test at line 315; suspected unguarded dereference **009002A7 reads it before the test at 009002DC; whether a slot can be empty is not known.** | read | fixed |
| `crimvply_lib.cpp:605`<br>008F9C70 | `for (;;) { }` with an empty body is entered when `points < player->m_header.m_cue.m_totalPoints` (lines 603-608) and never exits, so the player hangs on any cue table with fewer points than the header declares. **008F9F94 jumps to itself.** | read | fixed |
| `crivmpv_lib.cpp:1006` | (medium confidence) the whole chunk is taken with `criSj_GetChunk(vmpv->m_input, 2, -1, &chunk);` but the failure paths give back the GetContents view `criSj_UngetChunk(vmpv->m_input, 2, &contents);` (lines 1006, 1021, 1028, 1045, 1067, 1102, 1112, 1143, 1230), so the shortened view replaces the chunk header; check the unget semantics before fixing **008FE1C1 and the other five looked at give back the contents, so the chunk loses its header.** | read | no |
| `m2vaprd.cpp:725` | mpvmc h1v0_w08_a1_mmx (lines 699-739): mm1 (source+1, loaded at 713) is averaged with mm3, which this function never loads ("movq mm4, mm1" / "pand mm4, mm3" at 725-726); the mm1 result is never stored, and the stored mm0 (734) is avg(src, dest) with no horizontal half-pel term. The same function in h1v0_w08_a0_mmx (118-130) and h1v0_w08_a1_sse (2525-2533) and h1v0_w16_a1_mmx (1541-1590) average the source+1 term first. **0090853F uses mm3, which nothing has set, and 00908558 stores only mm0.** | read | rewritten, same result |
| `svm.cpp:22` | `g_svm_ErrorFunc(g_svm_ErrorObject, 0);` calls the callback with no null test, while line 26 tests `if (g_svm_ErrorFunc != 0)`; a null message with no callback set crashes. **0092864F; the only caller always passes a message, so it is not reached.** | read | fixed |

## 9. Not settled

Whether white markings on the carrier's deck (race 0,2) that vanish for one frame do so in the original too.
