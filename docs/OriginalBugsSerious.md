# Original bugs that corrupt memory, crash or are undefined behaviour

The part of [OriginalBugs.md](OriginalBugs.md) that matters for stability: writes and reads outside an object, use of freed or
uninitialised memory, null pointers, data races, endless loops and other undefined behaviour. Wrong rules, wrong
names, dead code and plain leaks are left out. The full list stays in the other file.

As there: fixes go into `enhanced` only, and unless an entry says "seen" it was read in the code and nobody has seen it fail.
"Reached" is a reading of the code too, not a test.

## 1. Fix first

These can be reached in normal play or with ordinary data, and are not fixed in `enhanced`.

| Where | What happens | Reached | Fix |
|---|---|---|---|
| `NetBoardsReadFriends::OnEntriesDownloaded` 0x004ED190 | **Heap overflow.** The friends leaderboard has room for 101 rows, but the loop runs over every row Steam returns (0x004ED2D0). Row 102's name overwrites the row count that the loop tests, so the writes go on past the object, most likely until a crash. | The friends view of a board on which more than 101 rows come back (the player and friends). | stop at 101 rows |
| `NetMatchOptionsState::Read` 0x004709D6 | **Overflow from the network.** A lobby name's length is 6 bits (up to 63) and the buffer has 56 bytes: up to 8 bytes sent by another machine are written past it. | Another machine decides. | refuse or cut lengths over 55 |
| `SeInstanceSplineNode::OnChildRemoveFromGraph` 0x00572C40 | **Heap overflow.** The `memmove` length is `size * 4 - next` bytes: up to `3 * index - 1` bytes are written past the array's elements. | Removing any spline point but the first and last. Harms only when the array has no spare room. | `(size - next) * sizeof(pointer)` |
| Tilt, `HostUpdate` 0x007943CB, then `Spawn` | **Read before an array.** A signed random byte gives a negative spawn point, which `m_spawnNodes[point]` then uses as an object pointer. | About half of the host's draws, with two or more spawn points. | an unsigned draw |
| `RankedMatchSort::RankSort` 0x00817C97 | **Endless read.** The loop over a peer's players never tests its index, so it runs off the player array until it crashes. | A ranked search where the local peer has players. | `i < GetNumPlayers()` |
| `RacerReactionService::RequestReaction` 0x007C0DA1 | **Read past the end.** Adding to a full list of 8 makes the count 9. Later loops use entry 8. | Nine reactions waiting for one racer. | cap the count at 8 |
| `NetParty::OnNewPeer` 0x004863DB | **Null write** when a fifth peer joins. | Another machine decides. | refuse the peer |
| `RewardProcessing::FindInterestingStuff` 0x008C2668 | **Uninitialised read** that decides which stickers are shown. | Every results screen with a new sticker. | clear the array |
| `cWorldTourChapterSelect` unlock step | **Uninitialised read.** Hashes a stack buffer that this step never fills, maybe with no end of string. | After an unlock. | write the name first |
| `cMatchMakingMenu` 0x0085FB10 | **Read past the end.** Positions 3 to 5 read a `[3][5]` table; the ghosts' data follows it and is shown as numbers. | Moving to the lower row. | give the row its own data |

## 2. Outside an array or buffer

| Where | What happens | Write? |
|---|---|---|
| `cMenuHelper::SetDetails` 0x0074D0C9 | Two bytes for each space into `lines[100]`: long titles with many spaces overflow the stack. | yes |
| `HUDObject_NameTagGroup::SetParams` 0x00713616 | `used[10]` is indexed by the caller's count. | yes |
| `CarRollingRoad::DoRollingRoad` 0x004D8D42 | Stores a distance with no test of the capacity. | yes |
| Water quad visitor 0x00464BD6 | A ring of 256 with no test for full: entries are overwritten, or the ring looks empty. | in the ring |
| `SAPEndPointArray::InsertManySpaces` 0x00433FD3 | On an empty axis the index wraps to 0xFFFFFFFF. | yes |
| `SlTouchPad_Platform` 0x00612B3A, 0x006128E0 | Slots 10 to 14 of arrays of 10. | yes |
| `SlResourceDatabase_UnregisterData` 0x006274D1 | Uses the next chunk's offset: walks the wrong data and reads a header past the last chunk. | possible |
| `GameState_ShowRewardEarned::OnUpdate` 0x00822722 | Uses a second reward scene of an array of one: other variables are taken for its members. | no |
| `Race_GameTypeKnockout::GetNextVictimId` 0x00796907 | A signed random byte gives a negative index; with no candidates it divides by 0. Only with `g_BOMB_TAG_MODE` on, which nothing in the source sets. | no |
| `RacerPlaneUpListener::Update` 0x007D39CD | Indexes the segments with "no marker" (0xFFFFFFFF), then follows the pointers found. | no |
| `GameEffectAnimation::Update` 0x007D88E0 | Stream -1 when nothing plays: the word before the array is used as a stream. | no |
| `HUDObject_NameTag` | Icon -1 for some weapons: reads the word before the table. | no |
| `CRacerView::Update` 0x008C1223 | A place of -1 indexes the podium table. | no |
| `NovicePilotsAid::GetRouteMarkers` 0x007D4CD0 | Up to 32 segments with no wrap, then follows their pointers. Debug display only. | no |
| `GameEffectsManager::SetScreenPortalValue` 0x006EAD50 | Lets `slot == count` through. | no |
| `GameDatabase::GetGP` 0x006D9460 and `GetRacer` | Let `index == count` through. | no |
| `SeGiInstanceVolume::WorldPositionToGridIndex` 0x005123A0 | Can return a cell past the grid. | no |
| `cCharacterSelectMulti::UpdateStats` 0x00849E78 | `size() - 1` wraps on an empty list, then indexes it. | no |
| `cPartyPlayNoneGPTrackSelect` 0x0086C330 | The same. | no |
| `cSingleRaceTrackSelect::SetTrackNewToFalse` 0x008794B0 | No test of the track index. | no |
| `cTimeAttackSelect::LeaderboardUpdate` 0x00875870 | Goes on with record -1. | no |
| `Race_GameTypeRace::UpdateCurrentPositions` 0x00763FE0 | Entry -1 when there are no racers. | no |
| `DrawEventsOnScreen::Update` 0x0080E564 | One entry past the last live one. | no |
| `cFrontEndManager::SetupFruitMachineScene` 0x006934C2 | `[1][6]` of a one-row table. | no |
| `WeaponEffect_IceCannon` 0x007F4FFC | Level 3 of 3 effects. Not reached with today's levels. | no |
| `VehicleModel`, tank track | The task copies more than the material: the members after it, one of them read as the scroll. | no |
| Race end "lose" table 0x0089EF90 | Counts go three words past the table. No effect found. | no |
| `SumoFriendRecord` 0x0048E0BC | Copies 128 and 512 bytes from "NOT_SET". | no |
| `KSiffLoader` | Reads one chunk header past the last. | no |
| `SlRenderer` `QueueFunctionTask` | Copies the payload's size rounded up. | no |

## 3. Freed or uninitialised memory

| Where | What happens |
|---|---|
| `SlStringT::IntAssign` 0x0060342F | Assigning a string a part of itself reads the old buffer after freeing it, when it must grow. |
| `SeWindowManager::DestroyActiveWindows_Task` 0x0055DFA4 | One of two deleted lists keeps its pointer: a second call frees it again. |
| `SlDecompBatch_MuxFile::Event` 0x00418570 | Goes on after destroying itself. It has just taken a reference, so this branch looks unreachable. |
| `cTimeAttackSelect::SetupSpectreMetaData` 0x00872762 | Frees an array (made at 0x008728BA) as a single object. Harmless as long as the allocator ignores that flag. |
| `RaceHandler::ChangeNumberOfRacers` 0x006AAB29 | `delete[]` on memory from the game's own allocator. |
| `SlCollShapeConvex::UpdateAABB` 0x00436ED0 | With no vertices the box is stack rubbish. |
| `NetMessage_EvadeWeapon` 0x007FB350, `NetMessage_RacerEvent` 0x007079F0, `NetMessage_RacerCollision` | Can send unset members (`m_evaded`, `m_otherRacerId`, the uid). |
| `PursuitVehicle`, `AudioQueueEntry` | The line offset and the prefix can be used unset. |
| `LightSetInfo::InitLightSetAnims` 0x008664F0 | When a start marker is skipped, distances and nodes go to different pairs, so a used pair can have unset fields. |

## 4. Threads

| Where | What happens |
|---|---|
| Light-set blending, `Track_LightSetInfo.cpp` | Two threads use one `std::map` with no lock: it can corrupt or crash. |
| Mini map noise, `MiniMapInstance.cpp` | The render thread draws from the gameplay random numbers: a race that can also change results. |
| Vapour trail, entity visibility | The render thread reads the live camera: torn values. |

The water's two races are fixed in `enhanced` (part 7).

## 5. Endless loops, division and shifts

| Where | What happens |
|---|---|
| `cLobby::GenerateNextPlayListIndexes` 0x00842CF5 | The search for a free track never tries the last one: the game hangs if only that is free. |
| `SlThreadGateBank_Platform::Wait` 0x00605E10 | Waits a second time after using up the signal. It may hang; the intent is not clear. |
| `Race_GameTypeVersus::InitVersusRacers` 0x007698E0 | Divides by 0 when there are no AI racers: a crash. |
| `Race_GameTypeConga::ResetCounters` 0x00783DC3 | Shifts by -1 for empty chain slots: on x86 this sets bit 31. |
| `SlInputDevice` | Shifts by 32 to 34: on x86 the masks repeat. |
| `SumoNetVoiceSteam.cpp` 0x004840D0 | A struct and a pointer go to `%llx` in a log line. |

## 6. Null pointers

101 places, none seen to crash but the one fixed in part 7 (`ResourceHandlerGeneric.cpp`). Most need a race with no cars,
an index out of range or a buffer whose lock failed, so they are unlikely in play. More likely ones: `SlGamepadVirtual_Platform`
(no touch screen), `cTitleScreen` (an empty pad slot), `GamePause` and the difficulty screen (no profile),
`SlAudio_Wwise_AkIOHookAsync` (a missing sound file) and `ServiceFactory` (an unknown service).

"read" = compared with the exe; "same code" = the event check found the function equivalent to the original's. Line numbers are those of
2026-12-08.

| Where | Note | Evidence | `enhanced` |
|---|---|---|---|
| `Animator.cpp:607`<br>`Animator::Create` 007B1130 | `definition` is 0 when SeNodeBaseFlag_DefinitionUnresolved is set (line 606), and `definition->GetName()` is called with no test | read | ? |
| `Audio_AllStarMusic.cpp:265`<br>`AudioAllStarMusic::RequestStart` 00810210 | GetLeadingLocal() may return 0 (RequestStop checks it at line 135), but `leading->m_index` is dereferenced here without a check. | read | no |
| `BehaviourAIBoatArena.cpp:219`<br>`BehaviourAIBoatArena::UpdateSteeringTarget` 008352C0 | "Racer* const other" (line 218) is 0 when the index is out of range, but "other->GetPhysPosition()" is called on line 219 with no null test. | same code | no |
| `BehaviourAICarArena.cpp:257`<br>`BehaviourAICarArena::UpdateSteeringTarget` 00837F50 | `target = SlVec(other->GetPhysPosition());` dereferences `other`, which line 256 sets to 0 for an invalid index (`... ? 0 : RaceHandler::m_ppCar[index]`), with no null test. | read | no |
| `BehaviourRollingStartBoat.cpp:44`<br>`BehaviourRollingStartBoat::OnUpdate` 0082FF20 | `m_pBoostStart->Update();` in OnUpdate with no null test, while UpdateControls (line 65) and OnExit (line 134) test `m_pBoostStart`; `m_pBoostStart` is only set in OnEnter (line 107), so OnUpdate can run with it null (suspicion). | read | no |
| `BoatShadow.cpp:106`<br>`BoatShadowRenderable::Render` 008A3890 | `SlRenderState* const state = m_material->m_stateCount != 0 ? m_material->m_pStates : 0;` then `SlRenderStateManager::PushState(context, *state, 1);` dereferences it unchecked; the same unchecked `state->m_masks[0]` at line 445 (Create) when m_stateCount is 0 | same code | no |
| `cScoreBoards.cpp:192`<br>`ScoreBoardsBase::GetInfo` 008190A0 | GetInfo: for a board outside 0..2 `record` stays 0 (lines 179-190) and `record->m_globalRank` dereferences it; HasGameClip (line 226 `record->m_flags`) has the same null dereference | same code | ? |
| `cTitleScreen.cpp:593`<br>`cTitleScreen::SelectInputDevice` 007542A0 | `menu->GetType()` on `g_InputDevicesByPad[other]` with no null test, while PreUpdate (lines 427-428) continues past null entries; line 583 has the same unguarded `SetKeyboard(0)` call. | same code | no |
| `cVerticalMenuHelper.cpp:838`<br>`cVerticalMenuHelper::SetOption` 0074C2E0 | SetOption calls m_pAreas->AddArea with no null test, while its Toggle and Slider branches test m_pAreas != 0 (lines 854, 870) (suspected null dereference) | read | ? |
| `cVerticalMenuHelper.cpp:886`<br>`cVerticalMenuHelper::SetOption` 0074C2E0 | SetOption tests m_pTouchHelper but then calls m_pAreas->AddArea (line 889), so a set helper with no area list dereferences null (suspected) **0074C5DD.** | read | ? |
| `Doppelganger.cpp:222`<br>`Doppelganger::SetVisibility` 008D2EB0 | SetVisibility: the ternary yields 0 when i is past m_iNumCarsInRace (or m_ppCar is null), and line 225 then dereferences it unconditionally (`const unsigned int mask = racer->m_renderMask;`), so a null racer is read. | same code | no |
| `GameAudioManager.cpp:1785`<br>`GameAudioManager::Update` 006F3D80 | `sound->m_allowRetrigger = 0;` dereferences sound outside the `if (sound != 0)` block at 1779-1784 that guards the same pointer; a null manager crashes here. | read | no |
| `GameAudioManager.cpp:259`<br>`GameAudioManager::GetTrackMarker` 006EFDD0 | `return static_cast<Siff::NavData::NavWaypoint*>(0)->FindTrackMarker(type) != 0;` runs when link->m_pFrom is null and link->m_pTo is not; it calls FindTrackMarker on a null waypoint instead of on link->m_pTo, which the `if (link->m_pTo != 0)` at line 257 just checked. | same code | no |
| `GameCameraComponentElevation.cpp:103`<br>`RuCameraComponentElevationInstance::Update` 008B8960 | segment is tested for null at line 91 but segment->m_pLink is read unconditionally at lines 103 and 110 (suspected; holds only if GetCurrentSeg cannot return 0 there) | read | ? |
| `GameConfig.cpp:291`<br>`GameConfig::AddTrack` 006A6CD0 | `g_GameModeHash = track->m_nameHash;` dereferences track, which is still 0 when neither the named track nor "DefaultTrack" is found (lines 277-289 only test the fallback). | read | no |
| `GameEffectDriftBoostParticles.cpp:163`<br>`GameEffectDriftBoostParticles::CreateEffect` 007F63A0 | systemDefinition is 0 when SeNodeBaseFlag_DefinitionUnresolved is set (lines 161-162) but `systemDefinition->m_flags &= ~kSystemDefinitionFlag_1;` dereferences it unconditionally | read | no |
| `GamePause.cpp:1428`<br>`PauseHandler::OnControllerOptionExit` 00726160 | OnControllerOptionExit stage != 0 dereferences g_ASNProfile with no null test (stage 0 at 1410 tests it) | read | ? |
| `GamePause.cpp:599`<br>`PauseHandler::ShowControllerConfig` 00724470 | `racer->m_pUser->m_controlOptions.m_advanced` is read with no user null test (the test at 586 covers only the pointers branch) | read | no |
| `GamePause.cpp:759`<br>`PauseHandler::OnAudioOptionInit` 007248E0 | `m_pushToTalk = g_ASNProfile->m_pushToTalk;` dereferences g_ASNProfile before the null test at 761 (`if (g_ASNProfile != 0)`) | same code | no |
| `GameStateManageRaceEnd.cpp:213`<br>`GameState_ManageRaceEnd::OnUpdate` 0082BC70 | `if (RaceHandler::GetCar(i)->IsHumanControlled() && ...)` dereferences the GetCar result unguarded, while 237 (`Racer* const racer = RaceHandler::GetCar(i);` then `if (racer != 0)`) and 310 treat the same call as nullable | read | no |
| `GameStateShowSelectDifficulty.cpp:154`<br>`GameState_ShowSelectDifficulty::TouchMenu_AreaReleased` 008299C0 | and :165 dereference `g_ASNProfile->m_allStarClass` with no `g_ASNProfile != 0` test, while lines 74, 394 and 435 test g_ASNProfile before use (suspected: null when no profile is loaded) | read | no |
| `GenericWeaponEffect.cpp:283`<br>`GenericWeaponEffectSlot::Stop` 007D9A50 | Stop(): the guard at line 278 passes when effect == 0 but m_node is set, so `case kKind_Model: effect->m_linger = 2.0f;` (line 285) dereferences null | read | no |
| `ItemAllocation.cpp:154`<br>`ItemAllocation::GetNumActiveWeapons` 00491F40 | `Racer* racer = 0;` stays null when `i >= RaceHandler::m_iNumCarsInRace` or `m_ppCar == 0` (lines 155-158), and lines 160-162 then dereference it (`racer->m_services`) with no null test | read | no |
| `JumboMapHUD.cpp:223`<br>`JumboMapHUD::InitPlacingDisplay` 006A35C0 | InitPlacingDisplay: racer is 0 when the index is out of range, and racer->GetBigIconHash() at line 224 is dereferenced with no null test | read | no |
| `NavObject.cpp:1585`<br>`NavObjectSearch::AddSucessorNodes` 004E9A60 | `if (!IsVisible(node, slice, position) \|\| node == 0)` tests `node` for null after IsVisible (line 1418 `node->m_pSlice`) and line 1590 have already dereferenced it, so the null test can never protect anything. | read | no |
| `Race_GameType_Knockout.cpp:1062`<br>`Race_GameTypeKnockout::ShowMarkerIcon` 00797280 | `racer` is 0 when `RaceHandler::m_ppCar == 0` or the index is out of range, and `racer->GetPhysicsBody()` is then used with no test. | read | no |
| `Race_GameType_Overtake.cpp:680`<br>`Race_GameTypeOvertake::AddTime` 0077B020 | `racer = cond ? m_ppCar[i] : 0;` then line 681 `racer->m_statusController` with no null test, so a null car is dereferenced when m_ppCar is 0. Suspected. | read | no |
| `Race_GameType_Pursuit.cpp:331`<br>`Race_GameTypePursuit::ReadWeaponWaves` 0077FDF0 | column = worksheet->GetColumnByIndex(0) then column->GetInt(roundsName, 0) at line 333 dereferences it before the column != 0 test at line 338. | same code | no |
| `Race_GameType_Pursuit.cpp:543`<br>`Race_GameTypePursuit::ApplyRacerSlowdown` 00780430 | ApplyRacerSlowdown: car starts at 0 and stays 0 when the index test fails, then car->StartRacerSlowDown(...) at line 548 is called with no null test. | same code | no |
| `Race_GameType_Pursuit.cpp:954`<br>`Race_GameTypePursuit::Completed` 007810B0 | Completed: racer is null-checked at line 943 only for the sticker, but racer->IsDRCPlayer() (line 956) and RaceHandler::AddFinisher use it unconditionally. | read | no |
| `Race_GameType_PursuitSweeper.cpp:271`<br>`Race_GameTypePursuit::UpdateImpulses` 00893EB0 | UpdateImpulses: SlMat(shown->m_local) dereferences shown before the if (shown != 0) test at line 276 | read | no |
| `Race_GameType_PursuitSweeper.cpp:355`<br>`Race_GameTypePursuit::ImpulseCollisionRacer` 008947A0 | ImpulseCollisionRacer: car may be 0 (line 342 ternary yields 0 when m_ppCar is 0) but car->m_statusController is read at line 355 with no test | read | no |
| `Race_GameType_PursuitVehicle.cpp:1493`<br>`PursuitVehicle::SetStartPos` 008937D0 | `first` is 0 when there are no cars (line 1491 ternary yields 0), then `position = first->GetPhysPosition();` dereferences it with no test (possible; depends on callers) | read | ? |
| `Race_GameType_RingRace.cpp:281`<br>`Race_GameTypeRingRace::AddRing` 00788990 | AddRing: car is 0 when m_ppCar is 0 or m_iNumCarsInRace <= 0 (the ternary yields 0), yet line 282 reads car->m_driveMode with no test | read | ? |
| `Race_GameType_RingRace.cpp:467`<br>`Race_GameTypeRingRace::AddRingsBetween` 00789310 | AddRingsBetween: same pattern; car may be 0 (line 467 ternary) and line 468 reads car->m_driveMode unguarded | read | ? |
| `Race_GameTypeBattle.cpp:253`<br>`Race_GameTypeBattle::UpdateCurrentPositions` 007A4270 | racer can be 0: line 249 sets it to 0 when m_ppCar is null or i is past m_iNumCarsInRace, but the HASH_BattleRace branch reads racer->m_pRacerStats (253) and racer->m_statusController (255, 263) and racer->m_pRacerStats (265) with no null test **007A4360 on; the test at 007A42BF belongs to the loop before.** | read | no |
| `Race_GameTypeItemCollect.cpp:401`<br>`Race_GameTypeItemCollect::UpdateCurrentPositions`  | racer is set to 0 when m_ppCar is null or i is out of range, and line 403 `positions[i].m_key = static_cast<float>(racer->m_pRacerStats->m_score);` dereferences it without a test | read | no |
| `Race_GameTypeJetSetTag.cpp:522`<br>`Race_GameTypeJetSetTag::RaceEventInterface` 007772B0 | `other` is left 0 when RaceHandler::m_ppCar is 0 or the index is out of range (lines 516-520) and `other->m_services.GetService(...)` is then dereferenced with no check | read | ? |
| `Race_GameTypeJetSetTag.cpp:893`<br>`Race_GameTypeJetSetTag::ModeUpdate` 007787D0 | `first` is 0 when there are no cars (line 892), but `first->GetPhysPosition()` is called unguarded; line 1051 checks `first != 0` and line 1085 uses `first` unguarded too, so the null case is handled inconsistently | same code | ? |
| `Race_GameTypePanza.cpp:166`<br>`Race_GameTypePanza::UpdateCurrentPositions`  | racer is 0 when RaceHandler::m_ppCar is 0 or i is outside m_iNumCarsInRace, and line 168 dereferences `racer->m_pRacerStats` with no test. | read | no |
| `Race_GameTypePanzaSpawner.cpp:60`<br>`Panza_WaveSpawner::CreateFromDataBase` 0089B080 | (also 174, 205) `static_cast<ExcelData*>(0)->GetWorksheet(sheet)` calls a non-static member through a null pointer (ExcelData.h:16-17; ExcelData.cpp:114 forwards through `this`). Undefined behaviour; works only by luck. | read | no |
| `Race_GameTypeShinobi.cpp:1109`<br>`Race_GameTypeShinobi::UpdateCurrentPositions` 0078FAE0 | CaptureRacer: racer (GetCar on line 1085) is used at lines 1109-1110 after the `if (racer != 0)` block closes at line 1108, with no null check | same code | no |
| `Race_GameTypeShinobi.cpp:1130`<br>`Race_GameTypeShinobi::CaptureRacer` 00791E00 | CaptureRacer: lastRacer is 0 when the ternary on line 1129 fails, then `lastRacer->HandleScoringMessage(...)` dereferences it | read | ? |
| `Race_GameTypeShinobi.cpp:1315`<br>`Race_GameTypeShinobi::OnPostIntegrate` 007921C0 | ModeUpdate: target is 0 when the ternary on line 1314 fails, then `target->GetPhysPosition()` dereferences it | read | no |
| `Race_GameTypeTargetSmash.cpp:609`<br>`Race_GameTypeTargetSmash::ModeUpdate` 0077F5B0 | Eliminated: racer stays 0 when racerIndex is out of range (lines 604-608), then `racer->m_statusController.SetStatus(...)` dereferences it | read | ? |
| `Race_GameTypeTargetSmash.cpp:661`<br>`Race_GameTypeTargetSmash::UpdateCurrentPositions` 007A2F70 | UpdateCurrentPositions: racer is 0 when m_ppCar is 0 or i is out of range (ternary on line 659), then `racer->m_pRacerStats->m_score` dereferences it | read | no |
| `Race_GameTypeTilt.cpp:477`<br>`Race_GameTypeTilt::HostUpdate` 00794310 | `holder` comes from RaceHandler::GetCar(m_bombHolder) at line 471 with no null test, then `holder->m_driveMode` is dereferenced at line 477 (and holder->GetPhysicsBody() at 479). | read | ? |
| `Race_GameTypeTimeTrial.cpp:32`<br>`Race_GameTypeTimeTrial::UpdateGameOverCheck` 00763F80 | `racer` stays 0 unless `RaceHandler::m_ppCar != 0 && RaceHandler::m_iNumCarsInRace > 0` (lines 27-31), but line 32 `racer->m_pRacerStats->m_currentLap` dereferences it unconditionally. | same code | ? |
| `RaceAppFrontEnd.cpp:1841`<br>`RaceApp_FrontEndManager::UpdateMenu_NetGame` 0065D9D0 | `GameDatabase::GetTrack("panzerdragoon")->m_networkId` (and 1842, 1843) dereferences the result with no null check, unlike the other GetTrack uses in the file | read | no |
| `RaceAppFrontEnd.cpp:2163`<br>`RaceApp_FrontEndManager::LoadConfiguredDemo` 0065EDD0 | `resource->m_data` is read with no null check on `resource` (from GetResource at 2158, called before the FileExists test at 2159) | read | no |
| `RaceAppFrontEnd.cpp:722`<br>`RaceApp_FrontEndManager::GetGameTypeName` 0065BE40 | `strcpy(name, "Unknown Mode");` runs when `name == 0` (the comment there says "writes through the null pointer") | read | no |
| `RaceDirector.cpp:284`<br>`RaceDirector::OnStop` 00767080 | OnStop calls SlPhysicsManager::ms_pConnectionListener->RemoveGroup with no null test, while ExposeValues (line 291) tests the same pointer for null first | read | no |
| `RaceHandler.cpp:2679`<br>`RaceHandler::PlayAnimationStream` 006ABEC0 | PlayAnimationStream calls `parent->IsA(...)` on `parent(node->GetParent().Get())` with no null test, while the comment says a node not under an animator is left alone. A null parent crashes. Suspected. | read | no |
| `RaceNetworkManager.cpp:1025`<br>`RaceNetworkManager::Update_InLobby` 0066E9F0 | `if (!me->IsLobbyReady())` dereferences `me` (from `match->GetMyPeer()` at line 1022) before the `me != 0` test at line 1034 (`if (me != 0 && Network_IsLobbyReady())`); a null peer would crash here. | read | no |
| `RacerLives.cpp:176`<br>`RacerLives::UpdatePanicStatus` 007BD790 | `other` is left 0 when RaceHandler::m_ppCar is null or i >= RaceHandler::m_iNumCarsInRace (lines 167-170), yet line 176 `other->GetPhysPosition()` dereferences it with no null test, and numRacers (line 163) comes from m_iNumActiveRacers, which is not checked against m_iNumCarsInRace | read | ? |
| `RacerLives.cpp:518`<br>`RacerLives::OnNetMessage_LoseLife` 007BEA90 | ShowHearts dereferences m_hearts[i].Get() with no null test; InitialiseService line 396-398 leaves a slot null when the heart definition is not found, and RemoveAllHearts line 265-266 has the same unchecked dereference | read | no |
| `ResourceHandlerGeneric.cpp:27`<br>`ResourceLoadEvent::OnEvent` 00817B30 | `entry->m_failed = 1;` runs in the else branch of `if (entry != 0)` (lines 21-28), so it stores through a null pointer; the comment at lines 19-20 says the same | same code | fixed |
| `ResourceList.cpp:124`<br>`ResourceList::GetResource` 0072A2E0 | GetResource(unsigned int index) reads entries->size() with no test of m_pEntries; m_pEntries is 0 after the constructor and ClearResourceList, and every other member tests m_pEntries == 0 first (GetSize, IsLoaded, UnloadResources) | read | no |
| `ScoringMoveService.cpp:1230`<br>`ScoringMoveService::OnMsg` 007CC970 | `if (stats->GetLapPosition(0) != 0)` is outside the `if (stats != 0)` block that opens at line 1214 (stats is re-read at 1213 and only null-checked there); a null stats pointer is dereferenced when the racer finished and stats is 0. | same code | no |
| `SeAnimatorLocator.cpp:315`<br>`SeInstanceAnimatorLocatorNode::OnMessage` 004F13A0 | `channel->ClearEnumValues()` dereferences channel, which is 0 when m_children.GetSize() is 0 (line 314), with no null test | read | no |
| `SeApp.cpp:507`<br>`SeApp::InitialiseRTTIObjects` 00505290 | manager can be 0 (the ternary at 506 yields 0 when the RTTI has no manager singleton) and is dereferenced at 507 (manager->m_pNextManager) with no test | read | ? |
| `SeAttribute.cpp:188`<br>`SeAttribute::SetAttributePointer` 0050FC10 | suspected null dereference: line 186 `data = target;` is not guarded (only the copy at line 182 is), then line 188 `m_pValue = data->m_pValue;` dereferences target when FindExtraData returned 0 | same code | no |
| `SeAudio_Wwise_Environment_Node.cpp:396`<br>`SeAudio_Wwise_Environment_InstanceNode::UpdateListeners` 004FA080 | `if (definition == 0 && !definition->m_envName.IsEmpty())` dereferences a null definition; OnUpdate (lines 600-602) returns when definition == 0, so the test should be `\|\|`, not `&&` | read | no |
| `SeAudio_Wwise_Environment_Node.cpp:557`<br>`SeAudio_Wwise_Environment_InstanceNode::UpdateListeners` 004FA080 | the same `definition == 0 && !definition->m_envName.IsEmpty()` test in UpdatePatrons dereferences a null definition (should be `\|\|`) | read | no |
| `SeAudio_WwiseManager.cpp:428`<br>`SeAudio_WwiseManager::PrepareGameBank` 004F4920 | PrepareGameBank does "bank->m_bankFlags \|= 8" with no null test, while FindOrCreateBank can return 0 (line 402) and LoadGameBank tests for that (line 414). | read | no |
| `SeCubeMapRenderer.cpp:335`<br>`SeInstanceCubeMapRendererNode::UpdateFaceCamerasTask` 0056E070 | `windowCamera` is null-tested at 335 (`if (windowCamera != 0)`), but 339 `windowCamera->m_world.row[3] = m_world.row[3];` dereferences it unconditionally, so a window without a camera crashes. | same code | no |
| `SeMaterial.cpp:62`<br>`SeMaterialManager::RenderThreadUpdate` 0053EAA0 | `InterlockedDecrement(&material->m_refCount) == 0 && material != 0`: material is dereferenced before the null test in SlMaterial2_ReleaseRef. | read | no |
| `SeMessageManager.cpp:671`<br>`SeMessageManager::OnOpen` 0050EEC0 | `m_pListeners->clear();` has no null test: the constructor sets m_pListeners to 0 (line 630), and OnOpen returns 0 at line 647 (`if (m_pMemory == 0) { return 0; }`) before m_pListeners is created at line 653, so a failed OnOpen followed by OnClose dereferences null. | read | no |
| `SeParticleSystem.cpp:556`<br>`SeInstanceParticleSystemNode::SetMaterialConstants` 00525B60 | `data` is 0 when buffer is 0 (line 555 `buffer != 0 ? ... : 0`) yet `data->m_colourAdd` is written unconditionally; the same pattern at 569-572 (`data->m_clipNearStart = ...`) | read | no |
| `ServiceFactory.cpp:202`<br>`ServiceFactory::Create` 007F92E0 | `service->m_mask \|= 8;` runs with service still 0 when the hash matches no case (line 60 initialises it to 0, there is no default case); the comment at line 5 says an unknown hash gives no service, so this is a null dereference. | read | no |
| `SeTexture.cpp:123`<br>`SeTextureManager::OnCreateObjects` 00537030 | `if (InterlockedDecrement(&texture->m_refCount) == 0 && texture != 0)` dereferences `texture` before the null test (the test is after the use). | read | no |
| `SeWindow_Tasks_RenderMain.cpp:527`<br>`SeWindowNode::UpdateRenderTasks` 00560660 | m_pssmMaskTask->m_enabled is set with no Get() != 0 test, while the same member is tested at lines 143, 174 and 338 (it is null when no PSSM mask task was made) | read | ? |
| `SlAudio_Wwise_AkIOHookAsync.cpp:263`<br>`SlAudio_Wwise_AkIOHookAysnc::OpenBinary` 005A0300 | `fileDesc.iFileSize = file->GetSize();` dereferences `file` from SlFile::OpenBinary (line 259) before any test; the null test `handler->m_pFile != 0` is at line 267, after the dereference. | same code | no |
| `SlCollisionAlgorithmRayTriangle.cpp:23`<br>`SlRayCastTriangle::ProcessTriangle` 004390B0 | ProcessTriangle: v is dereferenced at lines 23-24 (v[1], v[2]) and in the SlVec on 26, before the "if (v != 0)" test at line 63, so the null branch at line 72 can never run safely and the test is dead in practice. | read | ? |
| `SlCollisionRayGroup.cpp:166`<br>`SlRayCastGroupTriangleCallBack::ProcessTriangle` 004C1DE0 | `v[1]` and `v[0]` are read (lines 166-167) before the `if (v != 0)` test at line 212, so that test cannot guard the vertices | read | ? |
| `SlDemux.cpp:23`<br>`SlDemux::GetBufferForFragment` 00419610 | and :31 `SlDecompBufferSetEl* const buffer = index == 0xFFFFFFFF ? 0 : ...` followed by `out = buffer->m_pMemory + offset;` dereferences a null buffer for index 0xFFFFFFFF; the `if (element == 0)` test at line 79 in Dispatch comes after that dereference, so it cannot catch it. Line 22 also indexes m_pFileTable[0xFFFFFFFF] before the check | same code | no |
| `SlGamepadVirtual_Platform.cpp:386`<br>`SlGamepadVirtual_Platform::ProcessState` 006113C0 | `tilt` is 0 when `g_pTouchScreenDevice->m_touchConnected == 0` (line 385 ternary), and line 386 dereferences it unconditionally: `if (tilt->m_eventCounts[0] != 0)` (null dereference). | read | no |
| `SlSceneDeferredShadingTask.cpp:109`<br>`SlSceneDeferredShadingTask::SetLightConstants` 00638AB0 | SetLightConstants: when buffer == 0, data is set to 0 (line 112) and the _mm_store_ps stores at lines 122-131 then write through a null pointer; RenderDirectionalLights (lines 452-477) has the same pattern. | read | no |
| `SlSceneFogTask.cpp:148`<br>`SlSceneFogTask::Process` 0064BFF0 | constants is set to 0 when buffer is 0 (buffer != 0 ? buffer->Lock(context) : 0) but constants[0..3] are written unconditionally at 149-152, while 160 tests m_pConstantBuffers[0] for null (suspected null write) | read | no |
| `SlScenePSSMMaskTask.cpp:1166`<br>`SlScenePSSMMaskTask::RenderSplits2` 00647F30 | Init: same unguarded write `constants[0] = x0;` after the null-tolerant ternary at line 1165, with the Unlock guarded at line 1174 | read | no |
| `SlScenePSSMMaskTask.cpp:942`<br>`SlScenePSSMMaskTask::RenderSplits2` 00647F30 | RenderSplits2: line 941 `float* const constants = buffer != 0 ? buffer->Lock(context) : 0;` and then `constants[0] = x0;` writes with no test, while the Unlock at line 950 is guarded by `if (buffer != 0)`, so buffer can be null and the write dereferences null | read | no |
| `SlTiltSensor_Platform.cpp:359`<br>`SlTiltSensor_Platform::Init` 006159D0 | `sensors->Release();` runs outside the `if (sensors != 0)` block opened at line 310, which is the only guard on `sensors`; a null collection returned with S_OK crashes here. | read | no |
| `SlXml.cpp:721`<br>`SlXML::AccessS32` 0042AA70 | `SlXML::AccessGap` calls `parent->CreateChildAttribute(SlStringT<char>(name));` with no `parent == 0` test, while every other SlXML::Access* function tests it (lines 677, 691, 705, 727, 741, 755); a null parent crashes here | same code | no |
| `SumoNetParty.cpp:85` | NetParty::OnNewPeer: when m_numPeers >= 4 the if at line 77 is skipped and peer stays 0 (line 76), yet line 85 does peer->m_addr = addr; ReadPacket's join path (line 166, "if (peer == 0) break;") guards the same case, this one does not. | read | ? |
| `SumoPlatform.cpp:141`<br>`SumoPlatform::Init` 0048B500 | Init reads `m_pPlatform->m_threadParam` with no null test, while line 128 guards the same pointer; PreInit sets m_pPlatform before its `platform == 0` test, so a failed allocation leaves it null and this dereferences null. | read | no |
| `TrackSideCamera.cpp:98`<br>`TrackSideCamera::OnGetIsCameraValid` 007665A0 | `Racer* racer = 0;` (line 92) stays null when the RaceHandler::m_ppCar / index test at line 93 fails, and `racer->GetPhysPosition()` is then dereferenced unconditionally | read | no |
| `Traffic.cpp:735`<br>`Traffic::Update` 0073D810 | `leader` is 0 when `RaceHandler::m_ppCar == 0 \|\| RaceHandler::m_iNumCarsInRace < 1`, and line 736 dereferences it (`leader->m_lineTracker.m_location.m_across`) in the Blocker case. | read | no |
| `TrafficManager.cpp:289`<br>`TrafficManagerInstanceNode::OnPostIntegrate` 0068C370 | `Racer* const racer = (... ) ? RaceHandler::m_ppCar[i] : 0;` then `const int control = racer->m_control;` with no null test; the ternary yields 0 when `i >= RaceHandler::m_iNumCarsInRace`, so the dereference can be null. | read | no |
| `TriggerPhantomManager.cpp:118`<br>`TriggerPhantomManager::TriggerToLap` 0044D2A0 | `car->m_pRacerStats->SetCurrentLap(i, 1);` dereferences car without a null test, and line 115 sets car to 0 when no racer exists (m_iNumCarsInRace == 0) while the loop still runs for lap > 0 | read | no |
| `TriggerPhantomNode.cpp:814`<br>`TriggerPhantomInstanceNode::SendMessageToRacer` 0044EC00 | `(... ? RaceHandler::m_ppCar[leader] : 0)->m_pRacerStats` dereferences the 0 arm when the condition is false (leader out of range or no car array). | same code | ? |
| `VehicleAudio.cpp:667`<br>`VehicleAudioBase::SetVolume` 00685010 | `SlAudio_Wwise::SetObjectObstructionAndOcclusion(object->m_gameObject, ...)` dereferences object with no null test, while GetInstance (lines 550-555) returns 0 when the definition slot has no instance at that index. | read | ? |
| `VehicleModel.cpp:680`<br>007B3850 | definition is 0 when transform->m_nodeFlags has SeNodeBaseFlag_DefinitionUnresolved (line 679), but line 680 dereferences definition->m_matrix unconditionally (suspected) | read | ? |
| `WaterTrail.cpp:284`<br>`WaterTrailSegment::Attach` 004622C0 | WaterTrail_Render: constants is set only inside "if (buffer != 0)" (line 275-280, initialised to 0), yet constants[0] through constants[7] are written unconditionally at lines 284-291, a null store when buffer is 0. | read | no |
| `WeaponEffect_Base.cpp:433`<br>`WeaponEffect_Base::EffectEnabled` 008A7D90 | `setup` is 0 when m_pSetup is 0 or the drive mode is not car/plane/boat (line 417 `setup = 0`, switch 420-431), yet line 433 reads `setup->m_applyPhysicsForce` with no null test | same code | ? |
| `WeaponEffect_Flippy.cpp:304`<br>`WeaponEffect_Flippy::StartTransitionPFX` 007D7980 | the transition-particles reparent test reads the flip particles' system, not the transition particles': `if (*m_pTransitionParticles->GetSystem() != 0 && (*m_pFlipParticles->GetSystem())->GetParent()...` (should test m_pTransitionParticles; m_pFlipParticles can be 0 here, the guard at 291 only covers it inside its own block) | same code | ? |
| `WeaponLauncherManager.cpp:783`<br>`WeaponLauncher_1stPlaceAttack::CheckForLaunch` 006FA1C0 | `racer->GetPhysPosition()` dereferences racer, which line 770 checks (`if (racer != 0)`) and so can be null when launch != 0 (m_pOwner null). | same code | no |
| `WeaponObject.cpp:2389`<br>`WeaponObject::RessolveCollisionForObject` 006C71D0 | (suspected) m_ownerIsAI = m_pOwnerRacer->m_stuntPressed; the flag named "IsAI" takes the stunt button state, and m_pOwnerRacer is dereferenced with no null test here while the line before it (2388) tests it | read | ? |
| `WeaponObject_Firework.cpp:121`<br>`WeaponObject_Firework::AddEffects` 007F89B0 | `weapon->GetSceneNode(0)` is dereferenced before the `if (weapon != 0)` test at line 126; the test is useless as written. | read | no |
| `WeaponObject_Firework.cpp:153`<br>`WeaponObject_Firework::UpdateEffect` 007F8550 | `m_pRocketNode->m_world` is dereferenced with no null test, while line 124 allows m_pRocketNode to be null; the effects branch (147-158) still runs in that case, so the dereference can crash. | read | no |
| `WeaponObject_RCHomingMissile.cpp:454`<br>`WeaponObject_RCHomingMissile::InitialiseMovementVariables` 007E5C90 | m_pWeaponObject->m_collision.m_collides = 1; is dereferenced before the null test on the next line (if (m_pWeaponObject == 0) return;) | same code | ? |
| `WeaponTargetLocator.cpp:141`<br>`WeaponTargetLocator::GetWeaponTransform` 00814E40 | when m_pRacer is 0 the identity is stored but there is no return, so line 147 (m_pRacer->GetPhysicsBody()) dereferences the null pointer | read | no |

## 7. Already fixed in `enhanced`

| Bug | Where |
|---|---|
| Null write when a file read ends with no resource entry. **Seen** crashing the original while booting. | `ResourceLoadEvent::OnEvent` 0x00817BD5 |
| Null writes while the graphics device is lost (cc41bb1) | texture, vertex and index streams |
| Water tasks written by two threads with no lock (cc41bb1) | `WaterManager::AllocTask` |
| Water buffers freed while the water thread draws (cc41bb1) | `Water13Renderable_OnUnregisterData` |
| 32 bytes read from a shorter name | `SlCameraBase` 0x004BE684 |
| Division by 0 with an occluder size of 0 | `SeLensFlareNode` 0x00533840 |

## 8. Not settled

27 notes that would belong here if they are the original's. They were not found in the exe, so each may be a mistake of the source.

| Where | Note | Evidence | `enhanced` |
|---|---|---|---|
| `AIProfile.cpp:566`<br>`AIProfileManager::Init` 006FBFA0 | "index = slot - numColumns" wraps only once: with 3 columns slot 6 gives index 3, out of range, though the comment on line 548 says the columns are used round robin | open | no |
| `AnimationManager.cpp:54`<br>`AnimationManager::CreateAnimStateDefsFor` 007D3D10 | the Reaction row has 20 column hashes and no HASH_Anim_Unknown terminator, and m_columns[20] has no room for one; the loops at lines 124, 143 and 162 (`*column != HASH_Anim_Unknown; ++column`) read past the row. | open | no |
| `CameoAttackerFollowTrack.cpp:160`<br>`CameoBehaviourAttackerFollowTrack::OnUpdate` 0082CEB0 | `CopyMatrix(world, animator->m_world)` dereferences `animator` (set from `held.Get()` at line 157) with no null test; the only null test on it is `if (animator != 0)` at line 170, and ResetAnimatorLocators line 89 treats the same pointer as nullable. | open | no |
| `cStartGame.cpp:607`<br>`cStartGame::WorldTourStart` 008C4F10 | the loop sets table = 0 after every miss (line 607) and nothing checks it after the loop, so line 609 `maxAI = static_cast<unsigned int>(table->m_numberRounds);` dereferences null when no sheet name matches | open | no |
| `cWorldTourSelectEvent.cpp:2164`<br>`cWorldTourSelectEvent::Setup3dScene` 00805A40 | `const unsigned int mode = chapter->m_nodes[...].m_pEvent->m_eventType;` dereferences m_pEvent with no null test; the guard at 2162 checks only m_islandType == Event and m_unlocked, while the same field is null-tested at 732 (`node->m_pEvent != 0`) and 1818 (`node->m_pEvent != 0`) | open | no |
| `GameStatePostResults.cpp:296`<br>`GameState_PostResults::OnExit`  | OnExit: g_ASNProfile->OnSave() has no null test; OnUpdate line 199 checks g_ASNProfile != 0 before use | open | ? |
| `GameStateShowRewardEarned.cpp:1228`<br>`GameState_ShowRewardEarned::OnUpdate` 00820F60 | `racer->m_experience` is used outside the `if (racer != 0)` block that starts at line 1203, and `racer` can be 0 from `RaceHandler::GetCar` (line 1202). | open | no |
| `Race_GameType_RingRace.cpp:866`<br>`Race_GameTypeRingRace::ModeUpdate` 00789F70 | ModeUpdate: startLine (lines 866, 870) and finishGate (lines 879, 883) are dereferenced with no null test; SetupRings creates them only when a definition is found, and line 874 tests first != -1 but not these pointers | open | ? |
| `Race_GameTypeBarriers.cpp:372`<br>`Race_GameTypeBarriers::BarrierCollision` 007AA710 | `Racer* const racer = RaceHandler::GetCar(racerId);` is used at 373 (`racer->m_statusController`) with no null test; RaceEventInterface (226) and CheckBarrierHitByWeapon (150-151) both test GetCar for 0. | open | no |
| `Race_GameTypeBillyHatchet.cpp:1849`<br>`Race_GameTypeBillyHatchet::ModeUpdate` 007A07D0 | player (from line 1848) may be 0, since that line allows a 0 result, and player->m_bumped is read with no null test; ModeUpdate line 1661 tests the same value first | open | ? |
| `RaceAppFrontEnd.cpp:2766`<br>`RaceApp_FrontEndManager::UpdateMenu_StartGame` 00660560 | `if (g_RaceApp_Cars[i] < 0 \|\| g_RaceApp_Cars[i] > static_cast<int>(m_carList.size()))` uses `>` so a car index equal to m_carList.size() passes; line 2770 then reads m_carList[g_RaceApp_Cars[i]] out of range | open | no |
| `SeNodeRefArray.h:88` | `grown = capacity + InterlockedExchangeAdd(&m_capacity, 0) / 2` stays 1 when capacity is 1, so line 100 `m_ppItems[at - 1]` writes past a one-slot array; reachable through Reserve(1). | open | no |
| `SeNodeRefArray.h:94` | `delete[] m_ppItems;` frees storage that PushBack got from `new (0x10)`, while Destroy (line 36) and Reserve (line 71) give the same kind of storage back with `g_pGlobalAllocator->Free`. | open | no |
| `SeTArray.h:152` | RemoveAtSwap tests `if (m_count == 0 \|\| m_ppItems != 0)` and then runs `m_ppItems[index] = m_ppItems[m_count - 1];`; with m_count 0 that indexes m_count - 1 (unsigned wrap) and m_ppItems may be null. The guard should require m_count != 0 and m_ppItems != 0 (latent: Remove calls it only after IndexOf found the item). | open | no |
| `SlCarSuspension.cpp:210`<br>`CarSuspension::PostCalcExtension` 004D4940 | in the else branch of `if (shape != 0)` (line 204) shape is 0, yet line 210 reads `shape->m_worldTransform` (null dereference). Quoted: `const SlSimdMath::SlMatrix4& world = shape->m_worldTransform;` | open | no |
| `SlMemoryManager_SmallBlock.cpp:40`<br>`SlMemoryManager_SmallBlockElement::Clear`  | `for (unsigned int n = static_cast<unsigned int>(m_pEnd - m_pFirst) / m_blockSize; --n != 0; )`: for a pool with no blocks (m_pEnd == m_pFirst) n is 0, --n wraps to 0xFFFFFFFF and the loop keeps writing free-list links past the end of the pool | open | no |
| `SlString.cpp:489`<br>`SlStringT<T>::SetSubString`  | SetSubString frees m_pData (489-492) before IntAssign reads text + start (499); when text points into this string's own buffer (self substring) the read is use-after-free. Suspected, not patched. | open | no |
| `SlString.cpp:643`<br>`SlStringT<T>::IntSprintf`  | a '%' as the last character of a format: *++format reads the terminator, c becomes 0, the loop then does ++format past the terminating NUL and reads on (line 809-810). Suspected, not patched. | open | no |
| `SlStringT.h:165` | AsChar returns reinterpret_cast<const T*>(g_pEmptyString) for every T; for SlStringT<wchar_t> an empty string then points at the narrow "" (one zero byte) instead of g_pEmptyString16 (declared line 17), so a wide reader runs past the zero byte. | open | no |
| `SlTiltSensor_Platform.cpp:244`<br>`SlTiltSensor_Platform::StoreSensorProperty` 00615700 | `sprintf(m_sensors[id].m_name, name.AsChar(), "%s")` uses the sensor's friendly name as the printf format string into a 0x400 buffer; a '%' in the name corrupts the output and nothing bounds the write. | open | no |
| `SlTouchPad_Platform.cpp:250`<br>`SlTouchPad_Platform::UpdateTouchDatabase` 00612DD0 | `batch->m_inputs[k].dwFlags` indexes the batch by the mapped slot k (k < m_mapped, may exceed count) instead of the input whose dwID is m_windowsIds[k] **0061312B looks the same; not traced to the end.** | open | no |
| `ST_EmTextureManager.cpp:228`<br>`t2DSysMap<T>::ReAlloc`  | ReAlloc allocates m_capacity - m_growStep bytes (no * sizeof(Entry)) after m_capacity was already reduced at line 227, but line 231 copies m_capacity * sizeof(Entry) bytes into it: heap overflow. Grow (line 212) sizes its allocation as (m_growStep + m_capacity) * sizeof(Entry). | open | ? |
| `SumoNetMatch.cpp:1461`<br>`NetMatch::read_input` 00473E00 | RaceNetDebugPrintf("Wanted to join lobby : %uul", request->m_steamIDLobby.ConvertToUint64()) gives a 64-bit value to %u and a stray literal "l"; format and argument do not match; diagnostic only | open | no |
| `SumoNetMatch.cpp:1697`<br>`NetMatch::read_input` 00473E00 | RaceNetDebugPrintf("net: got KICK_ME from %d-%s\n", peer->m_id.m_uData, &peer->m_players[0]) passes a NetMatchPlayer object address to %s, which expects a char string (the player's bytes are read as text); diagnostic only | open | no |
| `SumoNetMatchRosterGenerator.h:30` | `memset(m_rosterChars, 0, 0x41);` clears 0x41 bytes, but the array is MAX_ROSTER = 0x44 entries (line 22; m_rosterChars at +0x10, m_maxComs at +0x54), so 3 trailing bytes stay unset if NetCharacter is one byte | open | ? |
| `SumoNetTestBed.cpp:74`<br>`NetTestBed::UpdateReliableTest` 00484D40 | `const int bits = NextTestRandom() % 32 + 1;` (line 73) gives 1..32, and `(1 << bits) - 1` shifts an int by 32 when bits is 32: undefined behaviour, so the value mask is wrong for 32 bits (comment at line 62 says 1 to 32 bits). | open | no |
| `TickerMessage.cpp:118`<br>`MessageManager::Update` 006B0070 | `m_queue.Pop();` then `record.m_timer = record.m_holdTime;` writes through `record`, a reference taken from `m_queue.Front()` before the pop (suspicion, depends on the queue). | open | no |

## 9. CRI library

12 notes, read in the source only and not compared with the exe.

| Where | Note | Evidence | `enhanced` |
|---|---|---|---|
| `cri_delegate.cpp:194` | the affinity test is inverted: `if (GetProcessAffinityMask(GetCurrentProcess(), &process, &system) != 0) { process = 0xFFFFFFFF; }` sets the mask to all bits when the call succeeds and leaves `process` uninitialised when it fails; the test should be `== 0` | open | no |
| `cri_sjrbf_criheap.cpp:28` | `sj->m_interface->m_destroy = criSj_DestroyByHeap;` is outside the `if (sj == 0)` block (lines 24-27), so it runs when criSjRbf_Create returned 0 and dereferences null | open | no |
| `cri_sjuni_criheap.cpp:29` | when criSjUni_Create returns 0, `criHeap_Free(heap, work);` runs but there is no return or else, so `sj->m_interface->m_destroy = criSj_DestroyByHeap;` dereferences a null `sj`. | open | no |
| `cri_usfdmx.cpp:174` | criUsfDmx_Stop has an empty `for (;;) { }` when a given chunk has null data or zero size; it spins forever (suspected: may be a deliberate trap, but it is a hang on bad data). | open | no |
| `crimveasy_memreader.cpp:133`<br>`CriMvEasyFileReaderMem::parsePath` 008FF280 | parsePath copies the address digits into `number` with no terminator, then strtoul (143) reads past them into uninitialised stack (the comment says the original does this; flagged for the record) | open | ? |
| `crimvply_amng.cpp:310` | `if (track == amng->m_pAdec[i]->m_track)` dereferences m_pAdec[i] before the `adec != 0` test at line 315; suspected unguarded dereference | open | no |
| `crimvply_lib.cpp:605`<br>008F9C70 | `for (;;) { }` with an empty body is entered when `points < player->m_header.m_cue.m_totalPoints` (lines 603-608) and never exits, so the player hangs on any cue table with fewer points than the header declares. | open | no |
| `crivmpv_lib.cpp:1006` | (medium confidence) the whole chunk is taken with `criSj_GetChunk(vmpv->m_input, 2, -1, &chunk);` but the failure paths give back the GetContents view `criSj_UngetChunk(vmpv->m_input, 2, &contents);` (lines 1006, 1021, 1028, 1045, 1067, 1102, 1112, 1143, 1230), so the shortened view replaces the chunk header; check the unget semantics before fixing | open | no |
| `dct_fsri.cpp:63` | seq2dctfsir: "while (0xFF < static_cast<unsigned int>(index)) { }" has an empty body, so any index above 255 spins forever instead of failing; the comment on line 57 says the value never exceeds 255. | open | no |
| `m2vaprd.cpp:725` | mpvmc h1v0_w08_a1_mmx (lines 699-739): mm1 (source+1, loaded at 713) is averaged with mm3, which this function never loads ("movq mm4, mm1" / "pand mm4, mm3" at 725-726); the mm1 result is never stored, and the stored mm0 (734) is avg(src, dest) with no horizontal half-pel term. The same function in h1v0_w08_a0_mmx (118-130) and h1v0_w08_a1_sse (2525-2533) and h1v0_w16_a1_mmx (1541-1590) average the source+1 term first. | open | rewritten, same result |
| `mpv_multi.cpp:341` | workers whose `m_processor >= 0x20` get `arguments[i].m_context = 0` (line 341); on abort the loop at lines 351-354 calls `m_releaseContext(arguments[i].m_context)` for every worker, so it can be called with 0 (suspicion). | open | no |
| `svm.cpp:22` | `g_svm_ErrorFunc(g_svm_ErrorObject, 0);` calls the callback with no null test, while line 26 tests `if (g_svm_ErrorFunc != 0)`; a null message with no callback set crashes. | open | no |

## 10. Only in the reconstruction

These are not in the original exe, so they were fixed in `recon/`. `master` and `enhanced` get them with the next export and merge.

| Where | What | State |
|---|---|---|
| `cTimeAttackSelect::OverrideInfoMixed` | `arrow` has 50 bytes, and one call tells `sprintf_s` 64. The original's buffer has 64 (0x008752CB). The names written are short. | fixed 2026-12-23 |
| `RacerCollisionListener::Reset` | An overlapping `memcpy`, undefined in C++. The original's `rep movsd` is well defined, and so is the `__movsd` used now. | fixed 2026-12-23 |
| `CarSkidMarks::RefreshVertexStream` | One segment past the end. | fixed |
| `cSingleRaceTrackSelect` | 50 bytes written into a one-byte member. | fixed |

## 11. Looked at and left out

- `GameAudioManager.cpp:2094`: surface 21 has a flag of its own (34 of them), and the later loop does not reach it.
- `ResourceManager::IsLoading`: answers for the wrong entry on an unknown name, but tests for the end first.

- `SlThreadScratch.cpp:36`: the arrays overlap only if the slot size is not a multiple of 16, and both sizes used are.
- `SlFileProjectConfigLoader.cpp:177`: the last byte is lost, but the text does end inside its buffer.
- `GameDatabase.cpp:3540`: the wrong size (910) is smaller than the right one (14638), so the file is cut short, not overrun.
- `GameEffectBoat.cpp:135`: reads the wrong ripple's properties, but they are constructed.
- Leaks (`GameDatabase::CleanUp`, `SoundInput`, `NetCollidableList`, `cLicence`, `AIProfile`).
