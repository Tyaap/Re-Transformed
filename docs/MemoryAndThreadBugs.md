# Memory, thread and undefined behaviour bugs

Review of the game code in `recon/` on `enhanced` at `a8a3535`, finished 2026-12-27. **Parts 2 to 7 are now fixed in `enhanced`**;
each part says how. `master` keeps the original's bugs on purpose, so there they are still open (except the two marked Fixed in both, below).
A second review on 2026-12-28 found the bugs of [part 12](#12-second-review); they are fixed in `enhanced` too.
A third review the same day found those of [part 13](#13-third-review), also fixed in `enhanced`.
Every bug here has been looked for in `master` and in the original executable; the **In** labels say where it is.
The faults are described as they were at `a8a3535`, with that commit's line numbers.

Every entry was read by hand in the code, with its callers and array sizes. The **Proof** column says how far that went:

- **Run**: the game's own function was given bad input in a 64-bit AddressSanitizer test and failed (repeated 2026-12-27).
- **Read**: follows from the code; nobody has seen it fail.

None was seen failing in the game itself. Bugs of the original already dealt with are in [OriginalBugs.md](OriginalBugs.md) and [OriginalBugsSerious.md](OriginalBugsSerious.md).

"Hostile peer" means another player's modified game or a forged packet: the unmodified game does not send such values.

**In** says which versions have the bug:

- **E**: the `enhanced` branch, at `a8a3535` (before the fixes).
- **M**: the `master` branch, at `05d5e7e`.
- **O**: the original executable (32-bit), by reading its decompiled code or disassembly. The addresses are in [section 11](#11-addresses-in-the-original).

Almost every bug is **E M O**: it was in the original and was rebuilt with the rest. The exceptions, and the places where the same bug acts
differently, are:

| Entry | Difference |
|---|---|
| `SumoNetNotifications.cpp:157` (part 7) | **E M** only. The original's copy runs forwards, which is right for this overlap. **Fixed** in both. |
| `%s` given an `SlStringT` (part 7) | **E M O**, but x64 (`enhanced` only) prints garbage for the name; 32-bit prints the name and a wrong error code. |
| Render ring (4.2) | **E M O**, but only `enhanced` prints a message when it hangs. |
| Transform button (2.1) | **E M O**, but the room behind the buffer differs by build. |
| `DirtyGraph` (12.2), the scene graph's lock round a loaded node's hooks (12.1), `SlSceneLock_Get()` (12.5) | **E** only: faults of the fixes. |
| `FramePositions`, `RaceHandler_StuntTestKey` (13) | **E** only. |
| `cCharacterSelectMulti.h` (13) | **E M** only: the original has room for five. **Fixed** in both (`master` `0667600`). |

## Contents

1. [How the fixes were tested](#1-how-the-fixes-were-tested)
2. [Memory corruption without a hostile peer](#2-memory-corruption-without-a-hostile-peer)
3. [Memory corruption from the network](#3-memory-corruption-from-the-network)
4. [Threads](#4-threads)
5. [Null pointers](#5-null-pointers)
6. [Reads out of bounds](#6-reads-out-of-bounds)
7. [Uninitialised values and other undefined behaviour](#7-uninitialised-values-and-other-undefined-behaviour)
8. [Settled by measuring](#8-settled-by-measuring)
9. [Checked and rejected](#9-checked-and-rejected)
10. [How the review was done](#10-how-the-review-was-done)
11. [Addresses in the original](#11-addresses-in-the-original)
12. [Second review](#12-second-review)
13. [Third review](#13-third-review)

## 1. How the fixes were tested

On 2026-12-27, with the x86 build and, for the starred ones, the x64 build too:

- **AddressSanitizer test** (section 10) run again: the nine bad inputs of 3.2 to 3.6 and 6.1 to 6.3 that failed now pass, and good input is still read. For 3.1
  the ticket reader now refuses the long ticket; the server's own function could not be run to its end, as the test program has no Steam.
- **Render ring** (4.2): races with a small ring, and with two of three render thread tasks forced into blocks of their own.
- **Races\*, split screen, nine World Tour modes\*, Capture the Chao\*, the battle arena\*, the menus and time attack with its ghosts**: no crash or hang. What failed in
  the one-car events fails the same way without the fixes. The frame rate is unchanged (246 to 249 a second before and after).
- **Not tested:** an online session, the package unload at the rewards screen (2.3), and the thread fixes under a tool that finds races. The
  timing faults of part 4 were never seen failing, so the fixes for them rest on reading.

## 2. Memory corruption without a hostile peer

### 2.1 Transform button: position text overruns its buffer (Read)

- **In:** E M O
- **Where:** `recon/Libraries/Race/Source/TransformButton.cpp:160`, `TransformButton::Render`
- **Fault:** `char text[32]` takes `sprintf("%.3f,%.3f,%.3f,%.3f")` of the racer's position. `-1000.000,10.000,-1000.000,1.000` already needs 33 bytes.
- **Trigger:** a local player holds both thumbsticks in during a race, far enough from the track's origin. It runs every frame while
  they are held (`RaceHandler::Render`, `Racer::Render`, `ServiceList::Render`).
- **Effect:** none in the builds measured. The compiler put the function's other, not yet used, text buffer behind this one, so there is room
  for 64 bytes in `enhanced` (32-bit and x64) and 76 in the original before the stack check value. No real position needs that.
  A `master` build was not measured; another compiler or setting could place it differently.
- **Fixed:** a larger buffer and `sprintf_s`.

### 2.2 Time attack: downloaded ghost overruns the heap (Read)

- **In:** E M O
- **Where:** `recon/Libraries/Race/Source/Frontend/cTimeAttackSelect.cpp:280-281`, `cTimeAttackSelect::SetupGhost`
- **Fault:** the block is `kGhostDataSize` (12,288) bytes; the copy uses the attachment's size. The download accepts up to 0x20000 (131,072)
  bytes (`cScoreBoards.cpp:423`, `NetClipOutFile.cpp:375`).
- **Trigger:** choosing a leaderboard entry whose uploaded ghost is larger than 12,288 bytes.
- **Fixed:** a ghost larger than `kGhostDataSize` is refused. See also 6.4, which reads the same data.

### 2.3 Package freed while it is still loading (Read)

- **In:** E M O
- **Where:** `recon/Libraries/Race/Source/ResourceHandlerSumoTool.cpp:413`, `SumoToolResourceLoadEvent::UnlinkSumoToolFile`
- **Fault:** frees the load set and its buffers without cancelling or waiting for the reads that fill them. `ResourceManager::UnloadResource`
  does not check either. A late read then writes into freed memory.
- **Trigger:** leaving the rewards screen before `Stickers` has loaded (`GameStateShowRewardEarned.cpp:749`; its load state waits only for the
  other two packages), or a soft reset during loading (`cLoadingScreen::ClearData`, `cLoadingScreen.cpp:154`).
- **Fixed:** the package's reads and the render tasks that link it are waited for before it is freed.

### 2.4 Goal text has no limit (Read)

- **In:** E M O
- **Where:** `recon/Libraries/Race/Source/RacingGame/cFrontEndManager.cpp:826`, `cFrontEndManager::GoalParse`
- **Fault:** plain characters go into a 192-byte buffer unchecked. The `sprintf_s` calls (`:780`, `:820`) use `100 - out`, which wraps to a huge
  size once `out` passes 100. A place number outside 1 to 9 prints the uninitialised `place`.
- **Trigger:** a goal text longer than 191 characters, such as a long translation. The shipped texts were not measured.
- **Fixed:** the text stops at the buffer's real size, and a place outside 1 to 9 prints nothing.

## 3. Memory corruption from the network

All need a hostile peer. Files are in `recon/Libraries/SumoNet/SumoNet/` unless given.

| # | Where | In | Fault | Proof |
|---|---|---|---|---|
| 3.1 | `SumoNetSteamConnection.cpp:477` `NetSteamServer::OnClientBeginAuth` | E M O | 16-bit ticket length read into `m_ticket[1024]` on the stack. Overflows with 1,100 bytes. SumoNet is built without the stack check in all three versions, so the return address can be overwritten unnoticed. `NetSteamClientBeginAuth::Read` takes the length the same way. | Run |
| 3.2 | `SumoNetPeerListState.cpp:54` `AddPeerToList`, from `Read` (`:95`) | E M O | 4-bit peer count (up to 15) into `m_peers[13]`. With 15 the callback pointer after the array is overwritten and then called. | Run |
| 3.3 | `SumoNetReliableInManager.cpp:137` `ReadReliable` | E M O | A packet kept for later is written without checking its size against the kept packet's 131-byte buffer. It overwrites the next packet's data pointer, which the next write follows. | Run |
| 3.4 | `SumoNetMatchSetupState.cpp:157-172` `ReadProperty` | E M O | 4-bit slot (0 to 15) and 1-bit local user index `m_playerIds[10][1]` and `m_characters[10][1]`. | Run |
| 3.5 | `recon/Libraries/Race/Source/NetworkLogFileEvent.cpp:35` `RaceNetDebugPrintf` | E M O | `vsprintf` into `text[1024]`: a long remote string, such as a lobby name, overruns the stack. The stack check then ends the game (seen in the original's and `enhanced`'s code). | Run |
| 3.6 | the same, `:36` | E M O | The finished text is passed on as a format string, so `%s` in a remote string is acted on. | Run |
| 3.7 | `SumoNetMatchPeer.cpp:736` `ReadPeerData`, then `ReadPlayers` (`:418`) | E M O | 3-bit player count (up to 7) into `m_players[4]`. `ReadJoinFlags` (`:271`) takes the count the same way. | Read |
| 3.8 | `recon/Libraries/Race/Source/RacingGame/RaceHandler.cpp:1219-1221` `OnNetMessage_RacerFinished` | E M O | `m_FinalPositions[m_iNumFinishers]` (10 entries) is written and the count raised with no limit, so repeated messages run past it. | Read |
| 3.9 | `recon/Libraries/Race/Source/NetCollisionManager.cpp:469`, `:480` `OnNetMessage_BeginWeaponPodAttract`, `EndWeaponPodAttract` | E M O | Casts any object's listener to a pod listener without testing `m_type`, then calls through it. | Read |
| 3.10 | `recon/Libraries/Race/Source/WeaponManager.cpp:372`, `:422`, `:468`, `:885` | E M O | The detonate, change line, change target and evade messages cast any listener to a weapon's without testing its type. | Read |

**Fixed:** each count, index, length and type is checked as it is read, and a bad one is dropped or limited. The packets themselves are
unchanged, so the game still plays with unmodified copies. 3.5 and 3.6 use a bounded print and pass the text as `"%s"`.

### 3.11 Race mode messages (Read)

A race mode message carries a racer (0 to 15) and a value (0 to 255). These use them as an index unchecked. Files are in
`recon/Libraries/Race/Source/` or its `RacingGame/`.

| Mode | Where | In | Array |
|---|---|---|---|
| Capture the Chao | `Race_GameTypeCaptureChao.cpp:1566` `Spawn` | E M O | `m_spawnPoints[8]`, by value |
| Capture the Chao | `:2031` `Collect` | E M O | `m_tieBreakB[10]`, by racer |
| Conga | `Race_GameTypeConga.cpp:322`, `:335`, `:377` `Collect`, `ReParent`, `Drop` | E M O | `m_bots[32]` by value, `m_chainBots[10][32]` by racer |
| Conga | `:360` `ReParent`, and the same loop in `Drop` | E M O | `while (... != -1)` runs off a full 32-bot row, and the joined chain can pass 32 |
| Panza | `Race_GameTypePanza.cpp:351` | E M O | `m_objects[100]`, by value |
| All-Stars Mechanic | `Race_GameTypeAllStarsMechanic.cpp:825`, `:837` | E M O | `m_waves[100]`, by value |
| Item Collect | `Race_GameTypeItemCollect.cpp:278` `TargetSmash` | E M O | `m_targets[200]`, by value |
| Target Smash | `Race_GameTypeTargetSmash.cpp:141`, `:249` | E M O | `m_pTargets`, by value |
| Boost Challenge | `Race_GameTypeBoostChallenge.cpp:553`, `:782` | E M O | `m_records[12]` by racer; `1u << gate` with a gate over 31 |

They matter only while that mode runs online. Capture the Chao is in the online vote list; the others were not checked for online use.
Barriers checks its values and is safe.

**Fixed:** racer and value are checked against each mode's own sizes. The same tests were added to Drift Challenge, Versus, Knockout,
Ring Race and Checkpoint Challenge.

## 4. Threads

All Read. Timing decides whether any of them shows.

### 4.1 Scene graph dirty flags changed without the lock

- **In:** E M O
- **Where:** `ms_tDirtyFlags`, changed in `SeGraphNode::RemoveFromGraph` (`SeGraphNode.cpp:501`, two lines before it takes the lock),
  `SeNode_OnFlagsChanged` (`SeNodeBase.cpp:434`), `SeCreateNode.h`, `SeApp.cpp:637` and `SeWindowNode::AddScene` (`SeWindow.cpp:1279`, `:1284`).
- **Fault:** `Cache::DoCleanGraph` (`SeSceneGraphWindowCache_v2.cpp:407`) rebuilds and may reallocate the same arrays holding only `m_ClassMutex`.
  A change at that moment is lost, or written into freed memory.
- **Fixed:** the flags have a small lock of their own (`Cache::ms_tDirtyLock`), as `m_ClassMutex` could deadlock with the resolve and manager locks.
  A change made by another thread during a pass is kept for the next one. `RemoveFromGraph` takes `m_ClassMutex` first. Also fixed there:
  the cache's lines kept their old count when only a scene was removed.

### 4.2 Render ring can deadlock

- **In:** E M O
- **Where:** `SlRenderer.cpp:413` `TaskQueueAlloc`
- **Fault:** it waits for room while its caller holds `ms_tTaskMutex`. Only the render thread frees room, and it needs that lock whenever a task
  queues another one: `SeFile.cpp:49`, `:64`, `:65`, and `SlSceneTask_LensFlare::OnRefCount0` (`SeLensFlareNode.cpp:1084`).
- **Trigger:** the ring (6 MB, 12 MB on x64) is full just as the render thread queues a task. Only `enhanced` prints "the render ring has been full
  for 2 s" when it hangs here.
- **Fixed:** the lock is released while waiting, and a task the render thread queues with the ring full goes into a block of its own, run in its turn.
- **Still true:** one whole frame's commands must fit in the ring, as the render thread waits for the next frame. Tracks loaded with a ring of 110 KB
  and hung with 90 KB; the real one is 6 MB.

### 4.3 Lists and maps shared without a lock

| Data | In | One thread | The other | Result |
|---|---|---|---|---|
| `EntityVisibilityManager::m_infos` | E M O | Render: `OnAddedEntity_Task` adds and deletes (`EntityVisibilityManager.cpp:87`) | Main: `OnMainThreadUpdate` walks it (`:451`) | Use of a deleted record or a moved array |
| `SeInstanceLensFlareNode::m_pFlareData` (a map) | E M O | Render: `CreateTask_Task`, `RemoveWindow_Task` (`SeLensFlareNode.cpp:1168`) | Main: `find` in `OnRender` (`:1349`) | Search of a map being changed |
| `SeAudio_WwiseManager::m_banks` | E M O | Wwise: `RemoveBank` from the bank callback (`SeAudio_Wwise_SoundBank_Node.cpp:48`) | Main: adds, removes, walks | Lost or repeated entry |
| `SeAudio_WwiseManager::m_musicObjects` | E M O | Wwise: `OnCallBack` walks it (`SeAudio_WwiseManager.cpp:785`) | Main: `RemoveMusicObject`, then `delete` (`GameAudioManager.cpp:2270-2271`) | Call on a deleted object or a null entry |

**Fixed:** one lock per list. For the music objects it also covers the callback, so the delete cannot happen during a call. Replaced
visibility records are deleted by the main thread, after its walk.

### 4.4 Resource entry read after unlocking

- **In:** E M O
- **Where:** `SlResourceDatabase.cpp:191-192`, `SlResourceDatabase::GetResource`
- **Fault:** the map entry is read after the lock is released; `UnRegisterResource` on another thread can erase it in between.
- **Fixed:** the pointer is copied before unlocking.
- **Still true:** the caller gets a pointer without a reference, so another thread can still free the resource while it is used.

### 4.5 Jumbo map textures swapped while drawn

- **In:** E M O
- **Where:** `JumboMapInstance.cpp:1277-1278` (main) against `:852-853` and `:927-928` (render)
- **Fault:** the render task's texture references change while the render thread uses them, so a texture can be released mid-use.
- **Trigger:** only when the map texture changes.
- **Fixed:** the textures are changed and read under the map's lock, and each draw keeps its own references.

## 5. Null pointers

All Read. **Fixed:** each is tested before use.

| Where | In | Fault | Trigger |
|---|---|---|---|
| `SumoNetMatch.cpp:1114`, `:1117`, `:1528` | E M O | `m_pMyPeer` and `m_pHostPeer` used untested, though `RemovePeer` (`:669`) clears them. | That peer removed earlier in the same update |
| `RaceHandler.cpp:1222` `OnNetMessage_RacerFinished` | E M O | `GetCar` result used untested. | Hostile peer |
| `WeaponManager.cpp:417` `OnNetMessage_EndContinualFiring` | E M O | Racer passed on untested by `RaceNetworkManager.cpp:270`. | Hostile peer |
| `WeaponManager.cpp:1454` | E M O | A launch with a null racer goes on when flag bit 2 is set. | Hostile peer |
| Item Collect, Boost Challenge and Conga handlers (3.11) | E M O | `GetCar` result used untested. | Hostile peer |
| `SumoNetMessageManager.cpp:241-242` `OnMessageReceived` | E M O | `CreateMessage` can return null, used untested. | Hostile peer: the game itself never sends delayed messages |
| `GameStatePostResults.cpp:152` | E M O | `user` is tested in only one of the three conditions that lead here. | A racer with no `RacerInfo` |
| `BoostService.cpp:234` | E M O | `levelTime` is null when the data has fewer levels than asked for. | Tuning data |

## 6. Reads out of bounds

**Fixed:** each length, count and index is checked. 6.8 had three more places using the host's number as an event index (the end of the
vote, the lobby and the start of the race), fixed too, and so was
the navigation line index a launch message gives a weapon's path (`WeaponObject.cpp`).

| # | Where | In | Fault | Trigger | Proof |
|---|---|---|---|---|---|
| 6.1 | `SumoNetReliableOutManager.cpp:61` `ReadAcks` | E M O | `EndOfBits` tests for exactly the end; the 12-bit reads step over it and carry on past the packet. | Hostile peer | Run |
| 6.2 | `SumoNetSupport.cpp:259` `ReadVoiceFlags` | E M O | The same, with 2-byte reads and an odd length. | Hostile peer | Run |
| 6.3 | `SumoNetSupport.cpp:385` `SumoNet_Base64Decode` | E M O | The table is indexed with a signed `char`, so characters above 0x7F read before it. Empty text also reads before the string. | Bad lobby data | Run |
| 6.4 | `SpectreService.cpp:181` `Zeitgeist::Decompress` | E M O | `m_compressedSize` is not checked against the data, and a small `m_rawSize` leaves samples read past the unpacked block. Writes are bounded. | Bad ghost | Read |
| 6.5 | `SumoNetSupport.cpp:283` `NetInCoalescePacket`, `:295` `RemovePacket` | E M O | Inner lengths are not checked against the packet; the voice size can go negative. | Hostile peer | Read |
| 6.6 | `SumoNetVoiceSteam.cpp:132-135` `PlayReceivedVoice` | E M O | Chunk size unchecked; `remaining` wraps and the loop runs on. | Hostile peer | Read |
| 6.7 | `SumoNetMessageManager.cpp:241` | E M O | 6-bit message type, 33 slots: types 33 to 63 read past `m_slots`. | Hostile peer | Read |
| 6.8 | `cLobbyVote.cpp:145`, `:266` | E M O | `m_events` indexed with a byte from the host. | Hostile host | Read |
| 6.9 | `RaceNetReplay.cpp:258` `ProcessLoadedFile` | E M O | Racer and frame counts from the file are unchecked; this one also writes. | Bad local replay, opened from the debug menu | Read |
| 6.10 | `Tournament.cpp:94` | E M | Reads 12 entries of `m_placePoints[10]`. The original's array has 12: a wrong length of the reconstruction. Lands in padding: harmless. | Always | Read |
| 6.11 | `Race_GameTypeTargetSmash.cpp:272` | E M | Types 4 to 12 read past `m_targetValues[4]`. The original's array has 13: a wrong length of the reconstruction. The values read are the right ones. | Those target types | Read |
| 6.12 | `RaceDirector.cpp:438` | E M O | `m_progress[-1]` when `GetBestHumanRacer` returns -1. | No human racer | Read |
| 6.13 | `cButtonBar.cpp:467` and `RemapTextObjButtons` | E M O | `length - 2` wraps for one-character text: reads a byte or two past it. `remapped[256]` has no limit. | Very short or very long button text | Read |

## 7. Uninitialised values and other undefined behaviour

All Read. **Fixed**, all of them.

| Where | In | Fault | Effect |
|---|---|---|---|
| `SlDebug.cpp:102-108` `SlDebug_Format` | E M O | A message over about 8,190 characters gets no terminator when `terminator` is 0, and is then scanned. | Read past a heap block |
| `PcControllerSetup.cpp:156`, `:207` | E M O | `Deserialise` leaves its variable unset when the setting is missing. | Random mapping from an incomplete controller file |
| `SlCollisionRay.cpp:379` | E M O | `material[1]` and `[2]` are never set; `[1]` becomes the wheel's surface type. | Wrong surface sound. Whether the switch that uses it checks its range was not read |
| `SlFile.cpp:735` `operator<` | E M O | Compares the strings' addresses, not their text. | Order varies from run to run |
| `SlGamepad_Platform.cpp:222`, `:227`, `:232`, `:290`, `:294`; `SlMouse_Platform.cpp:205`, `:210`, `:215` | E M O | An `SlStringT` object is passed to `%s`. | Log only. x64: garbage for the name. 32-bit: the name is right, the error code after it is wrong |
| `SumoNetNotifications.cpp:157` | E M | **Fixed** (`master` `7bc5f5f`, merged into `enhanced` in `2571680`). `memcpy` on overlapping memory. | Harmless in practice. In the original it is a forward copy, which is right here |
| `SumoNetParty.cpp:450` | E M O | `m_creating` is never set. | None today: nothing starts a party |
| `cTouchMenuHelper.cpp:80`, `:114`, `cLobby.cpp:1485`, `VehicleAudioCar.cpp:351` | E M O | Members read before they are set. | Cosmetic |

## 8. Settled by measuring

Left open by the review, then measured with temporary logging on all 20 grand prix tracks (about 18 seconds of racing on
each) and in a four player race, or read again.

| Where | In | Result |
|---|---|---|
| `SlCollisionObjectBase.cpp:28-50`, `SlCollisionObject::UpdateSAPVisibility` | E M O | **A real bug, fixed.** Two loading threads add and remove collision objects under the world's lock, while the main thread shows and hides others without it. Both change the free ids and the collision results. Now both take the lock. |
| `Doppelganger.cpp:364` `Exorcise` | E M O | **Fixed.** Nothing waited for the render tasks queued with a ghost before its models, or the ghost itself, went. Now both wait. Not seen failing. |
| `SlThreadScratch.cpp:125` | E M O | Not reached: at most 1.3 MB of 4 MB with four players and 0.8 MB with one. Still has no check. |
| `SlModel.cpp:201`, `:534` | E M O | Not reached: never more than one root, and the shared instance stream was never used. Still has no check. |
| `NetBoardsRankings.cpp:114`, `:124` | E M O | Not reached: nothing in the source writes `m_order` or sets the flags that lead there. |

## 9. Checked and rejected

Reported during the review or by a tool, and wrong or out of reach. Listed so they are not chased again.

| Where | Why not |
|---|---|
| `SumoNetPlay.cpp:292` | At most 13 peers less mine: 12, the array's size. |
| `SumoNetPartyState.cpp:53` `AddPlayerToParty` | The limit is missing, but nothing in the source starts a party. |
| `Animator.cpp:541` | The request checks keep the stack within its 3 entries. |
| `HUDManager.cpp:195`, `cVerticalMenuHelper.cpp:54`, `:914` | The limits are off by one, but no caller checked passes the bad value. |
| `Race_GameTypeCheckpointChallenge.cpp:278` `m_items[answer]` | The index comes from the track's gate, not from the message. |
| `AnimationStateSelectFromPool.cpp`, the menu objects' destructor, the Pursuit rounds, the GP results | Each is correct when its callers are read. |
| `SlAudio_Wwise_AkIOHookBlocking::m_bDeferredOpen` | Its owners are globals, so it starts at zero. |
| `WeaponIconService.cpp:126` `m_angle` | `Create` ends with `Reset`, which sets it, and `Update` does nothing before `Create`. |
| `HUDOverlayText.cpp:59` and the other format string warnings | They print the game's own text, never a player's. |

The other tool warnings were false, cosmetic, or matter only if an allocation or a buffer lock fails, which the game does not handle.

## 10. How the review was done

- **By hand:** the network, thread, memory and resource code, and the place behind each warning group.
- **Tools:** MSVC code analysis (all rules), Clang static analyser (across files, with the experimental and taint checks), CodeQL, Joern and Clang
  thread safety annotations. PVS-Studio was not run: it needs a licence key.
- **Run:** a small 64-bit test program built with AddressSanitizer from the game's own network files.
- **Labels:** every function named here was compared between `enhanced` and `master` as a whole: each is the same, or differs only in 64-bit
  types, logging or comments. For the original, the functions in section 11 were read in a decompiler or disassembler. Part 13's labels were
  made the same way on 2026-12-29: of 266 places changed by its fixes, 256 had the same old code in `master` and the other ten were read. No bug was run in
  the original or in a `master` build.
- **Not done:** no test of the whole game under AddressSanitizer, and no online session.

## 11. Addresses in the original

Where each entry was found in the original executable.

| Entry | Address |
|---|---|
| 2.1 | `007BB920` |
| 2.2 | `00872890`; download limit `00819610` |
| 2.3 | `00817870`, `006FE2D0`; callers `0081F7F0`, `008DA7A0` |
| 2.4 | `0068CFA0` |
| 3.1 | `004817E0`, `00488B50` |
| 3.2 | `00477F30`, `00477A70` |
| 3.3 | `00483860` |
| 3.4 | `0047E2A0` |
| 3.5, 3.6 | `006CA8D0` |
| 3.7 | `00476DF0`, `00477260`; `ReadJoinFlags` inside `0047F890` |
| 3.8 | `006A8500` |
| 3.9 | `006B0E60`, `006B0EC0` |
| 3.10 | `006CCCC0`, `006CCDB0`, `006CCE90`, `006CD800` |
| 3.11 Capture the Chao | `007736C0`, `00775860` |
| 3.11 Conga | `00783810`, `00783890`, `00783A80` |
| 3.11 Panza | `007A91D0` |
| 3.11 All-Stars Mechanic | `007AD510`, `007AD5C0` |
| 3.11 Item Collect | `007A36A0` |
| 3.11 Target Smash | `0077E120`, `0077E400` |
| 3.11 Boost Challenge | `007A7A10`, `007A8320` |
| 4.1 | `00567A50`, `004016D0`, `005051B0`, `00540730`; `DoCleanGraph` `00551BB0` |
| 4.2 | `00441230`, `00441340`; tasks `00563910`, `00563A00`, `00533CB0` |
| 4.3, in the table's order | `00452300`, `006B1D80`; `00536010`; `004F4160`; `004FEFA0`, `004F4210`, `006F5B20` |
| 4.4 | `00626F00` |
| 4.5 | `0066BDA0`, `00668660` |
| 5, in the table's order | `00473A60`, `0047F470`, `00472C80`; `006A8500`; `006CCD90`; `006CE9E0`; as 3.11; `004ECA00`; `0083CF00`; `007BFF10` |
| 6.1 to 6.5 | `00482860`; `0047FC70`; `00480430`; `00899640`; `00480180`, `004801F0` |
| 6.6 to 6.10 | `00484260`; `004ECA00`, `0070F300`; `0086F9A0`, `0086FE20`; `00702240`; `00722650` |
| 6.11 to 6.13 | `0077E400`; `00767450`, `006A7F30`; `0073EEF0`, `0073F0D0` |
| 7, in the table's order | `00605610`; `00415720`, `00415AD0`; `004382F0`; `006073C0`; `00617B30`, `00617CE0`, `00616A20`; `0047B340`; `004856C0`, `00484E70`; `00746180`, `00746200`, `0083FD20`, `0087FA60`, `0087FC60` |
| 8, in the table's order | `00449120`; `00422DB0`, `00422E10`; `008D3590`; `00479430`; `0043B190` |
| 12.1 | `00563910`, `00627730` (database's lock) to `00501A80`, `0050F8E0`, `0044FA10`, `00505970`, `0050A350` (manager's lock); `0067FAD0` (manager's lock) to `006A08E0`, `006A07D0`, `00544850`, `00626F00` (database's lock) |
| 12.2, in the table's order | `00441230`; `0061D100`, `0061D1B0`; `00817B30`, `006FE450` against `006FED60`; not in the original |
| 12.3, in the table's order | `00487FD0`; `00474740`, `00472B40`; `004748F0`, `00472C80`, `00472DE0`; `006B82E0`, `004E2480`; `006B0DA0`; `008952B0`, `008947A0`; `008952B0`, `00896900` |
| 13 | the table below |

Part 13, in its table's order:

| Where | Address |
|---|---|
| `SceneManager.cpp`, `FontManager.cpp`, `QuickLookupManager.cpp` | `004935E0`, `00493780`, `00499950`, `0049AE50`; from the loaders `004EF9B0`, `004EFAB0` |
| `FontManager.cpp` `RegisterFontPack` | `00499950` |
| `Audio_DynamicSoundBank.cpp` destructor | `008BFC10`, `0057E400` |
| `Audio_DynamicSoundBank.cpp` `LoadSound`, `UnloadSound` | `008BFA80`, `008BFAF0` |
| `GameManager.cpp` `PresenceCallBackFunc` | `00677630`, `0048D8F0` |
| `SlParticleContainer.cpp` `AddSpawnEvent` | `0061E680` |
| `SeWindow_Tasks_RenderMain.cpp` `UpdatePvsVolume`, `SeWindow.cpp` `UpdateCombinedItemVisData` | `0055E460`, `00540000` |
| `SeApp_Platform.cpp`, `SlInput_Platform.cpp` | `00502E40`, `00503700`; `006107F0`, `00612CC0` |
| `SlTouchPad_Platform.cpp` | `00613720`, `00612DD0`, `006128B0` |
| `SeWindow.h` `m_flags` | `006A8840`, `006C8F10`, `006C9120`, `0081DCF0`; `00559B60`, `0055AA10`, `0055D7B0` |
| `SeWindow.cpp` `UpdateCombinedItemVisData` | `00540000` |
| `AudioQueueEntry.cpp` `Trigger` | `00810EF0`, `00810700` |
| `GameAudioManager.h` `m_ambienceIds` | `006EFD90`, `006F0FD0`, `006F3840` |
| `EntityVisibilityManager.cpp` `OnInit` | `006B1450`, `006B10C0` |
| `RaceNetworkManager.cpp` lobby messages | `0066EC50` |
| `WeaponObject.cpp` `PlaySound` | `006C22D0` |
| `Race_GameType_Knockout.cpp` `EliminateBackMarker` | `00796F40` |
| `HUDManager.cpp` `HandleMessage`, `cVerticalMenuHelper.cpp` `SetThreeOptionTexts` | `006F69F0`; `0074C8F0` |
| `SlFile.cpp` `FileThread` | `006087F0`, `00607BA0` |
| `SeLight.cpp`, `SeDecal.cpp` `m_graphFlags` | `00548E10`, `00549FE0`, `00549610`, `0054A3A0`; `00539150`, `0053B5E0`, `0053A030`, `0053BA50` |
| `SeCubeMapRenderer.cpp`, `SeDynamicCubeMapRenderer.cpp`, `SeLensFlareNode.cpp` | `0056D690`, `0056DCC0`, `0056DF40`, `0056E310`, `0056E5E0`; `0056BE20`, `0056BED0`, `0056C3B0`, `0056C6D0`; `0052FBD0`, `00531940`, `00533650`, `00535C60` |
| `SlSceneForwardRenderTask.cpp`, `SlSceneForwardRenderAllTask.cpp`, `SlSceneDeferredShadingTask.cpp` | `00637370`, `00637DB0`, `00639D80` |
| `SlSceneRef.h`, `SlResPtr.h` `operator=` | `00460410`, `00531070` |
| `Track.cpp` `FramePositions` | not in the original |
| `RaceHandler.cpp` `RaceHandler_StuntTestKey` | not in the original |
| `SeUtilsManager.cpp`, `SeCubeMapRenderer.cpp` | `0056DB00`, `0056BCD0`, `00577930`, `00577BA0` |
| `PursuitWeaponUI.cpp` destructor | `008902F0` |
| `cCharacterSelectMulti.h` `m_uiSelectedChar`, `m_uiSelectedMod` | room for five at `00C51B90` and `00C51BA4`; constructor `0084F460` |
| `Race_GameTypeAllStarsMechanic.cpp` `ModeUpdate` | `007AED80`, `007ACC00` |
| `cMiniLeaderboard.cpp` `SetLeaderboard` | `008CE560` |
| `Race_GameType_HotLap.cpp` `GetRacerFilenameFromHash`, `Doppelganger.cpp` `Update` | `0079A510`, `0079A740`; `008D2800` |
| `SpectreService.cpp` `Decompress` | `00899640` |
| `SpectreService.cpp` `Compress` | `0089A540` |
| `cLoadingScreen.cpp`, `cTimeAttackSelect.cpp` | `008DAE40`, `008DB550`; `00874180`, `00874A30` |
| `cTimeAttackSelect.cpp` `SetupSpectreMetaData` | `00872730` |
| `cStartGame.cpp`, `cFriendsMenu.cpp` | `008C40F0`, `008C5B50`; `0074E440` |
| `cGameDatabaseHelpers.cpp` `GetPartyPlayEventByIndex` | `00708440` |
| `NetworkFEHelpers.cpp` `Network_LobbyGetStickers` | `00701150` |
| `RaceNetReplay.cpp` `Rewind` | `00701EA0` |
| `User.cpp` `AddFinishPosition` | `006D2E00` |
| `Tournament.cpp` `RoundComplete`, `cProgressUnlockHelpers.cpp` `UpdatePartyPlayStats`, `RaceHandler.cpp` `ForceRacersToFinish`, `PerformTimeOutAction` | `006A97B0`, `006A9820`, `006A7E40`; `00722B50`; `007FD190` |
| `TextObject.cpp` `CText_Utf8ToWide` | `0049A0F0` |
| `NetworkFEHelpers.cpp`, `SumoNetMatch.cpp` local players | `007003A0`, `007007E0`, `00700A70`, `00700AC0`, `00700B20`; `00479750`, `004731C0`, `00473200` |
| `SlCameraPerlinNoise.h` | `004A50B0`; `004C0880`, `004C0CD0`, `004C9CA0` |
| `SumoNetSupport.cpp` `NetSteamLobbyBrowser::FreeLobbies` | `0048A310`; `0048A140`, `0048A220`, `0048A360` |
| `SumoNetVoiceManager.cpp` `AddPeer` | `0047B9E0`; `00475FD0`, `00474CA0` |
| `cWorldTourSelectEvent.cpp`, `cWorldTourChapterSelect.cpp`, `c3dManager.cpp` | `00741CC0`; `008BAC50`, `00805F90`, `00806540`, `008BADD0` |
| `SumoNetMatchPresence.cpp` `Update` | `004785F0` |
| `SumoNetPacketManager.cpp` `UpdateCallbacks` | `0047A250` |
| `cScoreBoards.cpp` `Release` | `008197E0` |
| `Racer.cpp` `OnNetMessage_PerformStunt` | `006B8350`, `006B4430` |
| `Race_GameType_RingRace.cpp` `RacerFinished` | `00788840` |
| `Race_GameType_Overtake.cpp` | `0077B640`, `0077B890`, `0077D2A0` |
| `Race_GameType_Knockout.cpp` | `00795900`, `007964D0`, `00796950` |
| `Race_GameType_PursuitVehicle.cpp` | `00890B80`, `00891CD0`, `00892960` |
| `SeParticleManager.cpp` | `0051A5A0`, `0051A630`, `0051A6C0`, `0051AB00`; `005264F0`, `00525360`, `0051F260` |
| `KeyFrameEntry.cpp` | `00498EA0`, `00498EF0`, `00499440` |
| `NavObject.cpp` | `004E8640`, `004E8750`, `004E8810`, `004E88A0`, `004E8920`, `004E8B50`, `004E8DE0`, `004E9D80` |
| `NavRacingLineTracker.cpp`, `NavRacingLineLocation.cpp` | `004E5D70`, `004E2A20`, `004E30C0` |
| `NavRacingLineLocation.cpp` `GetForwardRespotPosition`, `GetBackwardRespotPosition` | `004E5150`, `004E5250` |
| `GroupObject.cpp` | `0049BD20`, `0049BD80`, `0049BDE0`, `0049BE30` |
| Seen and left, in the text's order | `00819610`; `006107F0`, `00610230`; `00612DD0`; `00488D70`, `00488E50`; `00618280`; `0074F360`; `004759F0`; `00819610`, `008194B0`; `0076F440`; `006CD2B0` |

## 12. Second review

On 2026-12-28 the fixes of parts 2 to 7 (`b64a6a6`) were read again and the rest of the code searched for more of the same kinds. All of
the bugs below are fixed in `enhanced`. `master` (at `7bc5f5f`) and the original executable were only read. Each entry marked O was found in the
original's own code, at the addresses in section 11.

### 12.1 Threads take locks in opposite orders

- **In:** E M O for the resource database against the managers. E only where the scene graph's lock is held round a loaded node's hooks
  (`SeRTTI.cpp`): `enhanced` added that, and the original's hooks run without it.
- **Fault:** the render thread, registering a loaded package, holds `SlResourceDatabase::m_tMutex` and takes a manager's lock in the
  nodes' hooks. The main thread holds a manager's lock and takes the database's, for one every frame in `SeTrailManager::OnPostUpdate`
  (`SgNodeVapourTrail.cpp`), whose trails look up a texture. The same happens between the managers' locks, the graph's, the list of nodes to
  resolve, the limbo and the physics manager's.
- **Effect:** each thread waits for the other for ever: a freeze while something loads. Not seen happening. The rare freeze at a race's end that
  is still unexplained would look like this, but nothing links the two.
- **Proof:** a test build that notes which locks each thread holds as it takes another recorded both orders in ordinary races.
- **Fixed:** the managers, the graph, the resolve list and the limbo share one lock (`SlSceneLock.h`), taken before the physics manager's
  and the database's. The same test build finds no opposite orders in a race, a split screen race or the menus.

### 12.2 Other thread faults (Read)

| Where | In | Fault | Fixed |
|---|---|---|---|
| `SlRenderer.cpp` `TaskQueueAlloc` | E M O | A thread that holds one of the locks of 12.1 waits for room in the full render ring, while the render thread needs that lock to go on. 4.2's fix did not cover it. | The command goes into a block of its own, as for the render thread. |
| `SlParticleSystem.h` `SlInstanceParticleSystem::Lock` | E M O | It takes a semaphore's two counts one after the other. Two threads doing so at once can get one each and wait for ever. | One thread at a time takes the two. |
| `ResourceManager.cpp` `GetResourceEntry` | E M O | The file thread searches `m_entries` from a loaded file's event while the main thread adds and erases entries. | A lock for that map. |
| `SeGlobalNodeStateDirtyFlags_v2.cpp` `DirtyGraph` | E | An omission in 4.1's fix: a graph change by another thread during a cache rebuild could be lost. | It is kept until the rebuild ends, like the other changes. |

### 12.3 Network

All need a hostile peer.

| Where | In | Fault | Proof |
|---|---|---|---|
| `SumoNetPlay.cpp` `RecvReliablePreTurnMessage` | E M O | 4-bit peer count (up to 15) into `m_preTurnPeers[12]`. | Run |
| `SumoNetMatch.cpp` `OnNewPeer` | E M O | `AddPeer` returns null with every slot taken, and the result is used. | Read |
| `SumoNetMatch.cpp` `OnDeadPeer` | E M O | A list without this machine or the host makes `RemovePeer` set `m_pMyPeer` or `m_pHostPeer` to null, and `UpdatePeers` and others use them untested. | Read |
| `Racer.cpp` `OnNetMessage_ChangeNavLine` | E M O | Racing line and point used as indexes unchecked. | Read |
| `NetCollisionManager.cpp` `OnNetMessage_PhantomRacerCollision` | E M O | A plain collision message is read as a weapon pod's, past its end; the listener is not tested for null. | Read |
| `Race_GameType_PursuitMine.cpp`, `Race_GameType_PursuitSweeper.cpp` | E M O | `m_mines[16]` and `m_impulses[16]` indexed by a message's value (0 to 255). | Read |
| `Race_GameType_PursuitMine.cpp`, `Race_GameType_PursuitBarriers.cpp` | E M O | The racer a message names is used without a null test. | Read |

**Fixed:** the values are checked and a bad message is dropped. This machine's and the host's peers are only marked as kicked; the match then ends as
it did before. The packets are unchanged.

### 12.4 How the second review was tested

- Both builds, x86 and x64, compile. The menus, a gate event, two Pursuit events, Capture the Chao and races with one, two and four players ran without a crash or hang.
- The AddressSanitizer inputs of section 10 pass again, except that the server's function still cannot run to its end without Steam. The new
  pre-turn input is accepted without the fix and refused with it.
- Speed is unchanged (x86, one race, two runs each: 182.0 and 178.6 frames a second before, 181.6 and 177.3 after).
- **Not tested:** an online session, and the faults of 12.2 being provoked.
- **Still open:** nothing starts a party in the source, but its packets (`SumoNetParty.cpp`) have similar unchecked values.

### 12.5 Regression review of the fixes

The changes of `b64a6a6`, `e69eef4` and `d988d74` were read again for anything they broke.

- **Found and fixed, E:** `SlSceneLock_Get()` (12.1's fix) made its lock on first use, in statics that have no guard here
  (`/Zc:threadSafeInit-`). Two threads using it first at the same moment could get a null lock or make it twice. Never seen; found by reading. It
  is now made before any thread starts (`SeNodeBase.cpp`).
- **Checked:** the shared lock is held in more places than the locks it replaced, so a thread waiting with it held could stop another that needs it.
  A test build noted every wait for a semaphore, an event, a thread gate or a file with it held: menus, a split screen race, Capture the Chao,
  World Tour events (one with a ghost), races to their end and into the next. The only one is a particle system's own semaphore, whose
  holders (the draw and the bounds job) never take the shared lock.

## 13. Third review

On 2026-12-28, at `fa9eb7b`. The bugs below are fixed in `enhanced`. Each was checked on 2026-12-29 in `master` (at `7bc5f5f`), by comparing the code each fix
replaced, and in the original executable, by reading its code at the addresses in [section 11](#11-addresses-in-the-original). **In** is as at the top.

| Where | In | Fault | Fixed | Proof |
|---|---|---|---|---|
| `SceneManager.cpp`, `FontManager.cpp`, `QuickLookupManager.cpp` | E M O | The file thread, linking a loaded package, adds to the scene tree, the font packs and the quick lookup libraries while the main thread searches them, takes entries out and frees them. The tree rotates as it grows, so a search can go wrong, crash or never end, and two changes at once can damage it. | One lock (`g_SiffRegistryLock`) for each search and change, with no other lock taken inside. | Run, outside the game |
| `FontManager.cpp` `RegisterFontPack` | E M O | The pack is listed before its glyphs are converted. A text made at that moment would use a texture's name as a pointer to it. | It is listed last. | Read |
| `Audio_DynamicSoundBank.cpp` destructor | E M O | The list of sounds is freed before Wwise's callbacks are cancelled, so a callback can write to freed memory. | The callbacks are cancelled first; that waits for one that is running. | Run, forced |
| `Audio_DynamicSoundBank.cpp` `LoadSound`, `UnloadSound` | E M O | The sound's state is set after the call to Wwise. A callback that comes first is ignored, and the sound stays loading or unloading for good. | The state is set first. | Run, outside the game |
| `GameManager.cpp` `PresenceCallBackFunc` | E M O | Once a second the platform's thread reads the racers and the scene tree while the main thread may be deleting them. | The callback is gone: `SumoPresence::Update` never kept what it returned. | Read |
| `SlParticleContainer.cpp` `AddSpawnEvent` | E M O | The particle thread (a dying particle's death emitter) and the main thread (the emitters' spawns) add to one container's events with no lock. With one slot left both can pass the check: the count goes past the end, and the end of the frame reads and writes there. Otherwise an event is lost or half written. | One lock, held while an event is added. | Run, outside the game |
| `SeWindow_Tasks_RenderMain.cpp` `UpdatePvsVolume`, `SeWindow.cpp` `UpdateCombinedItemVisData` | E M O | The main window outlives a track and keeps the visibility volume its camera was last in. If the next track has fewer volumes, its tables are read past their end while it loads and in the first frame drawn. | The volume is dropped when there is no table or it is not in it. | Run, in the game |
| `SeApp_Platform.cpp`, `SlInput_Platform.cpp` | E M O | Windows' messages arrive on the render thread. A plugged in or removed device, or a new screen size, changed the list of input devices there and then, while the main thread's tick walks it: an entry can be read after it is freed. | The message is only noted; the main thread's next input update does the work. | Run, in the game |
| `SlTouchPad_Platform.cpp` | E M O | A touch message makes its list longer on the render thread while the main thread takes the touches: freed memory is read, or the list is written past its end. More than ten fingers write past the table of touches. | The list is swapped and sized under its lock, and only ten touches are kept. | Run, outside the game |
| `SeWindow.h` `m_flags` | E M O | The main thread and the render thread each change bits of a window's flags by reading, changing and writing the whole word. One change can undo the other: a window stays hidden, shown or without its scene. | Bits are changed in one step that cannot lose another's (`ModifyWindowFlags`). | Run, detector |
| `SeWindow.cpp` `UpdateCombinedItemVisData` | E M O | The combined visibility table keeps its first size if a later track needs another. Not reached by the game's tracks; a safeguard. | It is made again when the size differs. | Read |
| `AudioQueueEntry.cpp` `Trigger` | E M O | The sound's number is stored after the sound is posted, and the base's reset comes after it. A sound that ends or fails at once leaves its entry waiting for good, so the queue behind it never plays. | The reset comes first; a failed post ends the entry. | Read |
| `GameAudioManager.h` `m_ambienceIds` | E M O | Room for four ambiences, but there are five: the interior's number was written over `m_splitScreenAudio` beside it, so the boats' underwater sound took a one player race for split screen. | Room for five. | Read; the interior run since |
| `EntityVisibilityManager.cpp` `OnInit` | E M O | When a track starts, the main thread fills each fading entity's lists of nodes and constants while the render thread already draws from them. A list that grows is freed under the reader. | The render thread leaves a record alone until it is filled. | Run, forced |
| `RaceNetworkManager.cpp` lobby messages | E M O | Player name and text go into 64 bytes, and the game stops if they do not fit. In Italian, a player whose name has 31 bytes leaving the lobby needs 65. | 128 bytes. | Measured |
| `WeaponObject.cpp` `PlaySound` | E M O | Reads the owner of a weapon that may have none. Only a malformed network message makes one. | Tested. | Read |
| `Race_GameType_Knockout.cpp` `EliminateBackMarker` | E M O | The ninth elimination of ten racers reads the next round's delay and AI from past the nine rounds. The race is over then, so nothing shows. | The last round's are kept. | Read |
| `HUDManager.cpp` `HandleMessage`, `cVerticalMenuHelper.cpp` `SetThreeOptionTexts` | E M O | The limits let one entry past the end through. No caller asks for it; safeguards. | The limits are right. | Read |
| `SlFile.cpp` `FileThread` | E M O | The file thread takes a job from its queue under a lock, but looks whether it was cancelled, and marks it as running, after letting go. A cancel in between finds it still waiting and returns at once; the caller (`UnloadBinaryResource`, or Wwise) frees or reuses the buffer, and the read then writes into it. | Both are done under the lock, so a cancel waits for the read. | Run, forced |
| `SeLight.cpp`, `SeDecal.cpp` `m_graphFlags` | E M O | The main thread and the render thread each keep one bit of this word and rewrite all of it. One change can undo the other: a removed light or decal stays in the scene and in memory, or an added one is missing. | Bits are changed in one step (`SetGraphFlags`, `ClearGraphFlags`). | Read; not seen in the game |
| `SeCubeMapRenderer.cpp`, `SeDynamicCubeMapRenderer.cpp`, `SeLensFlareNode.cpp` | E M O | The same with the flags of reflections and lens flares: a refresh can be missed or done twice. | The same. | Read |
| `SlSceneForwardRenderTask.cpp`, `SlSceneForwardRenderAllTask.cpp`, `SlSceneDeferredShadingTask.cpp` | E M O | Every light that matches is written to a buffer with room for eight. A ninth is written past its end. At most five were seen in 33 runs over all 20 tracks, twelve events and the menus; a safeguard. | At most eight are taken. | Measured |
| `SlSceneRef.h`, `SlResPtr.h` `operator=` | E M O | The old object is released before the pointer is stored. A water window's record is inside the task it holds, so when a race is quit the task is freed and a null is then written into the freed memory, on the render thread. | The pointer is stored first, as `SePtr` does. | Run, in the game |
| `Track.cpp` `FramePositions` | E | Each frame queues the cars' positions with a plain pointer to the track. Quitting a race frees the track while up to a frame or two of them still wait, and the render thread reads it. | The track waits for the render thread before it goes. | Run, render thread slowed |
| `RaceHandler.cpp` `RaceHandler_StuntTestKey` | E | The stunt test (`SART_STUNTTEST`) keeps its car after the race and reads it when freed. Test runs only. | It is forgotten when the world goes. | Run, in the game |
| `SeUtilsManager.cpp`, `SeCubeMapRenderer.cpp` | E M O | A cube map's render task adds to the list of frame callbacks on the render thread while the main thread walks and empties it. A list that grows is freed under the reader. | One lock (`g_SeUtils_frameCallbackLock`); the main thread takes the list out before it walks it. | Read |
| `PursuitWeaponUI.cpp` destructor | E M O | The tank panel's nine touch objects stay listed after it is freed, so a later touch would call it. Only with a second screen and a pad that has one; a safeguard on PC. | They are taken out, as `ShinobiUI` does. | Read |
| `cCharacterSelectMulti.h` `m_uiSelectedChar`, `m_uiSelectedMod` | E M | Room for four players' choices, but the first character select of a run clears five: the fifth is written past the end. In the release builds it lands on `m_uiSelectedMod`, which is still zero then, so nothing shows. A mistake of the reconstruction, fixed in `master` too (`0667600`): the original's addresses leave room for five. | Room for five. | Run, in the menus |
| `Race_GameTypeAllStarsMechanic.cpp` `ModeUpdate` | E M O | The stage goes up each time one runs out and nothing stops it at the last of four, so the settings are read from further and further past the table. A fault's racer is looked up in a list of four with a number up to nine, and what is read there is then used to choose the record that is written. The mode is only in the developers' menu. | The last stage repeats, and only the list's four take faults. | Read |
| `cMiniLeaderboard.cpp` `SetLeaderboard` | E M O | Time Attack passes a track's board, 0 to 41, and the cache has ten: up to 3.6 KB past its end is read. Time Attack does not use the answer and never starts a read of the board, so nothing is written there. | The board is tested. | Run, in the menus |
| `Race_GameType_HotLap.cpp` `GetRacerFilenameFromHash`, `Doppelganger.cpp` `Update` | E M O | Time Attack loads the character named in a ghost downloaded from another player. One this game does not have gives a null racer, which is read. | The ghost is left without a model. | Run, in the game |
| `SpectreService.cpp` `Decompress` | E M O | The vehicle in a downloaded ghost is three bits, 0 to 7, and picks one of three models. From 3 up, the fields after the models are used as pointers to one. | Anything past the boat is the car. | Run, in the game |
| `SpectreService.cpp` `Compress` | E M O | A Time Attack lap over two minutes fills the ghost's 600 samples, and 601 are saved: the last is read from past the table. The ghost is then refused when it is loaded. | At most 600 are saved. | Read |
| `cLoadingScreen.cpp`, `cTimeAttackSelect.cpp` | E M O | The character of the player's saved ghost, or of a leaderboard entry, is looked up and used without a test. | Tested; without one the picture is the blank one. | Read |
| `cTimeAttackSelect.cpp` `SetupSpectreMetaData` | E M O | A player who is first in the world has no one ahead, and leaderboard record -1 is read for the ghost. | The ghost's details are cleared. | Read |
| `cStartGame.cpp`, `cFriendsMenu.cpp` | E M O | Online, a player's or a friend's character that this game does not have gives a null racer, which is read. | The first character that can be used online, or the blank picture, takes its place. | Read |
| `cGameDatabaseHelpers.cpp` `GetPartyPlayEventByIndex` | E M O | The host's event number, 0 to 255, is looked up in the list of events without a test. | Past the list it is the first event. | Read |
| `NetworkFEHelpers.cpp` `Network_LobbyGetStickers` | E M O | For a player who has just left, the three stickers are not set and the callers use whatever was there. | They start as "no sticker". | Read |
| `RaceNetReplay.cpp` `Rewind` | E M O | Going back copies each earlier frame over the current one, and after 3,000 frames starts from one past the last. The replays are only in the developers' menu. | It only moves the position, and stays inside the frames. | Read |
| `User.cpp` `AddFinishPosition` | E M O | A player's rating goes down with each win and is meant to stop at 0, but it is put through an unsigned byte first. Below 0 is undefined and comes out as 100: two wins from the start are enough, and the fruit machine then treats the player as the weakest instead of the strongest. | It is kept signed, so it stops at 0. | Run, in the game |
| `Tournament.cpp` `RoundComplete`, `cProgressUnlockHelpers.cpp` `UpdatePartyPlayStats`, `RaceHandler.cpp` `ForceRacersToFinish`, `PerformTimeOutAction` | E M O | When a race ends with racers still driving, the rest are listed as finishers from the place after the last one, as if the finishers held the first places. A finisher whose place has dropped back leaves one racer out. Its place is then -1: the Grand Prix table is written one entry before its start, and party play adds an unknown number of points. The finisher itself is given an estimated time, or none, over its own. | Every place is looked at, and -1 is tested for. | Run, forced |
| `TextObject.cpp` `CText_Utf8ToWide` | E M O | A name cut inside a character (names are cut at 15, 16 or 31 bytes), or ending in a four byte character such as an emoji, makes the decoder step over the end of the text and show whatever follows in memory. | It stops at the end. | Run, outside the game |
| `NetworkFEHelpers.cpp`, `SumoNetMatch.cpp` local players | E M O | A pad that is not one of the match's players gives -1, and the vote, score, rank and stickers are written before the list of players. `GetLocalCharacterNetworkId` also takes the pad's number for the player's place in the list, so somebody alone on the second pad reads an empty one. | -1 is tested for, and the place is used. | Read |
| `SlCameraPerlinNoise.h` | E M O | The trackside camera's shake is reset only if it was exactly 0 the time before. One that grows through less than 0.01 first starts from unset values. | A constructor sets them. | Run, in the game |
| `SumoNetSupport.cpp` `NetSteamLobbyBrowser::FreeLobbies` | E M O | A match search frees the lobbies of the one before but leaves them in the list. The next search frees them again, and an update or a lobby's data that comes before Steam's answer reads them. Every search after one that found lobbies does this. | The list is emptied. | Run, functions driven by a test |
| `SumoNetVoiceManager.cpp` `AddPeer` | E M O | It runs for each data packet of a player who is still joining and lists that player again each time. The list has 16 places, so the 17th packet is written past its end. | A listed player is not listed again, and the list stops when full. | Run, functions driven by a test |
| `cWorldTourSelectEvent.cpp`, `cWorldTourChapterSelect.cpp`, `c3dManager.cpp` | E M O | The World Tour menus keep plain pointers to the padlock, trophy and galaxy animations. They are freed when a race loads, and the menu then stops the old ones, which writes into freed memory. Winning an event that unlocks another, racing again and coming back is enough. | The pointers are cleared when the front end's models are unloaded. | Run, padlock only, forced |
| `SumoNetMatchPresence.cpp` `Update` | E M O | When the Steam lobby has a new owner, the old host is read without a test, and an owner who is not a player of the match makes "nobody" the host. | Both are tested. | Read |
| `SumoNetPacketManager.cpp` `UpdateCallbacks` | E M O | The number of players is read once, but a callback can remove one, and the walk then goes past the last. | It is read each time. | Read |
| `cScoreBoards.cpp` `Release` | E M O | The buffer a ghost is downloading into is freed before the download is stopped. | The download is stopped first. | Read |
| `Racer.cpp` `OnNetMessage_PerformStunt` | E M O | The stunt's direction in a player's message is used as an index without a test. | Tested. | Read |
| `Race_GameType_RingRace.cpp` `RacerFinished` | E M O | The finishing time is written to a list of four for any racer. | Only for the first four. | Read |
| `Race_GameType_Overtake.cpp` | E M O | The list of waves is filled, and read by the score, without a test for its 32 places. | Tested. | Read |
| `Race_GameType_Knockout.cpp` | E M O | More lookups by round that can go past the nine rounds. No event uses the mode. | The last round's are kept. | Read |
| `Race_GameType_PursuitVehicle.cpp` | E M O | The tank's level is worked out while its health is still unset: a division by whatever is there, or by zero, turned into a whole number. | The values start at zero, and no health gives level 0. | Run, in the game |
| `SeParticleManager.cpp` | E M O | A particle system waiting to be reset or flushed, or a style change waiting to be applied, can be freed first and is then used. None of over 4,000 systems freed in a Grand Prix was waiting; a safeguard. | It is taken off the lists before it goes. | Measured |
| `KeyFrameEntry.cpp` | E M O | The menus' and the HUD's animations with more than eleven key frames are searched by halving. A time past the last key reads one key past the end of the table; a time before the first would take the search below 0 and far outside it. | The search stays inside the table. | Run, in the game; the time before the first key outside it |
| `NavObject.cpp` | E M O | The computer drivers' path search takes its nodes from pools of 256 and 1,024, and an empty pool gives null, which is written to. A route without nodes is read the same way. At most 49 and 176 were used in 68 races; a safeguard. | Tested; without a node the search goes on with what it has. | Measured |
| `NavRacingLineTracker.cpp`, `NavRacingLineLocation.cpp` | E M O | A tracker that finds no racing line has none, which happens in many races. Its distance to another tracker, and its respot position, read the line without a test. | Tested. | Read; that there is no line, in the game |
| `NavRacingLineLocation.cpp` `GetForwardRespotPosition`, `GetBackwardRespotPosition` | E M O | The search for a waypoint that allows a respot never ends when there is none that way. No track has such a line; a safeguard. | It stops after one round. | Measured |
| `GroupObject.cpp` | E M O | Four of the functions that go through a group's objects use a missing one without a test; the others test for it. | Tested. | Read |

**Proof and tests**

- **Scene tree:** the game's own tree code with two threads failed in five runs of five without a lock (three access violations, two endless loops) and not
  with one. In the game, with each addition slowed to 20 ms, the main thread's searches do come during one, in the menus and in races.
  Only the main thread searches, uses and takes out entries, so what a search finds needs no lock afterwards.
- **Sound bank:** AddressSanitizer reports the freed list in the game when the sounds are made to load as the bank goes (three errors; none with the fix).
  Quitting a race during an all star power does not do it by itself: the sounds were unloaded before the bank went.
- **Spawn events:** the game's own function with two threads, 3 million tries a run: the count went past the end 63,000 to 143,000 times a run, never with
  the lock (three runs each). In races both threads do add to one container in the same frame, at times with three of its four slots used; no clash was caught.
- **Visibility volume:** a race on each of the 20 grand prix tracks, quit after 6 seconds, then another race. Two tracks (cup 0 race 3, cup 4 race 2) leave a volume
  behind. Going on to a track with fewer volumes read past its tables in three runs of three, without a crash; with the fix in none of three. A volume number
  forced far too high crashed `SlModel_DrawCullTreeList` in one run of three.
- **Whole game under AddressSanitizer** (x64, the engine's heap sent to the system's): 19 runs before the fixes, over races, split screen, World Tour events, the
  battle arena, Capture the Chao, the menus and two races past their end: no error. This is the test section 10 says was not done. It does not see thread races.
- **With the fixes:** x86 and x64 build. Races, split screen, a World Tour event, the menus and two Samba Studios races on to the rewards screens ran without a crash
  or hang, and shorter runs under AddressSanitizer without an error. Speed is unchanged. Frames a second without and with the last two fixes, one game at a time, 25 seconds each:
  x64 menu 761 and 755, World Tour event 270 and 280 (averages of four runs, which spread by up to 5% and 13%); one run each: x64 race 143 and 144,
  x86 race 203 and 206, four player split screen 70 and 70, party play event 171 and 175.
  The split screen misses the tick pacing check with and without them (97.5%), as the frames are slower than the ticks there.
- **Varied sample:** 48 runs that change track, event mode (all ten), one to four players, Direct3D 9 or Vulkan, frame cap, vsync, low latency, graphics
  settings, upscaler, render scale, physics rate, processor cores (2 to 16), a simulated device loss, pausing, all star powers and DLC together, over a
  thread race detector (Clang's instrumentation), AddressSanitizer and the x86 build, all with the fixes but the detector's, which lacks the spawn lock.
  No crash of the game and no AddressSanitizer error. One run froze for 15.8 seconds with three games at once; two repeats did not.
- **Input devices:** with the walk of the devices slowed, a mouse plugged in during it changed the list under the main thread. With the fix the list only changes on the main thread.
- **Touch:** a stress test of the game's own functions with two threads crashed in three runs of three; with the fix 8 million made-up touch messages did no harm.
- **Window flags:** the race detector's reports of them, from split screen and other races, are gone with the fix.
- **Fading entities:** with both threads slowed the render thread did read a record that was being filled; with the fix it left out 17 such records and read none. Not seen at normal speed.
- **Cancelled reads:** a file loaded and dropped over and over. With the gap after the lock widened to 0.3 ms, 90 reads began after the cancel had returned in 500 tries, and none in 600 with the fix. At normal speed none did in 2,500.
- **Light and decal flags:** the old code lost no bit in about 2,500 changes in races, 1,500 of them slowed to 3 ms, so this is rare if it happens at all.
- **Texts:** all 2,658 strings of each of the five languages were measured against the buffers they are put in. Only the lobby message does not fit.
- **Tools:** the Clang and Microsoft analysers were run over every source file, and their reports on buffers, null pointers and unset values read.
- **Sweep with these fixes:** all 20 grand prix tracks with one to four players, twelve events and the menus under the race detector, and the same tracks under AddressSanitizer: no crash, hang or AddressSanitizer error.
  The last four rows of the table came after that. With them, 14 shorter runs (one to four players, events, the menus) under both tools were clean too, and the x86 and x64 builds passed every check of three release runs.
- **Quitting races** (after `a0999b0`): ten runs under AddressSanitizer that restart a race, quit it and start another, with the render thread slowed by 15 to 100 ms a frame. They
  found the three rows from `SlSceneRef.h` to `RaceHandler.cpp`. With the fixes the two failing runs were repeated without an error: the water's three times (once at normal speed), the track's twice.
  The water's fault was only seen in a two player party play event.
- **Wide sample with every fix in the table:** 44 runs under AddressSanitizer, all but 12 with the render thread slowed by 20 to 80 ms a frame, over the 20 grand prix
  tracks and nine events with one to four players: no error and no hang. 13 restarted a race and 18 started a second one. Two loaded their event but were too slow to
  reach its race in the time given (party play 5 with three players and 40 with two); both race in the x64 build. No run added to the cube map's list of callbacks, and
  the tank panel needs a second screen, so those two fixes are only read.
- **Menus:** scripted walks with made-up key presses. 14 random and 14 directed ones under AddressSanitizer before the walks were corrected (13 of the random ones found the character select's fault; the directed ones
  had the fix and were clean), then 14 directed ones under AddressSanitizer and 18 with Clang's bounds check, which also sees an overrun inside an object. They reached the World Tour, Grand Prix, Time Attack, Single Race,
  party play up to the lobby, character select, options, credits, licence and stickers. The bounds check found the leaderboard's fault in both Time Attack walks and nothing else; with the fix both were clean.
  Ten walks of the release builds (five x86, five x64) had no crash or hang, but did not reach Time Attack. The developers' All Stars Mechanic mode was not run.
- **After `875a266`** (the rows from `Race_GameType_HotLap.cpp` down): walks through the menus and into races that end after 12 seconds, under AddressSanitizer (A) and Clang's bounds check (B).
  28 before the fixes from `Tournament.cpp` down, over single races, World Tour and Time Attack; 14 more over Grand Prix, party play and made-up ghosts; then 19 with every fix, four of them of the x86 and x64 release builds,
  which got no further than the menus; one race of each release build passed every check. No run with the fixes had an AddressSanitizer error, a crash or a hang, and the bounds check found no index out of bounds.
  A one player Grand Prix went through its four rounds, in B to the podium. Two player Grand Prix and party play with two and four players finished races, with every fix.
- **Made-up ghosts:** a ghost with an unknown character and one with vehicle 7 each crashed the old code in B. With the fixes both raced in B and were clean in A.
- **Missing finisher:** forced by dropping racer 0's distance once it has finished. The old code wrote at index -1 in `RoundComplete` and crashed; the new code listed the other nine and went on, in A and B.
  It was not seen to happen by itself. The finisher's lost time did show in the shortened party play races: in three runs of three before the fix, in none of three after it.
- **Names:** the decoder on its own, old and new: a name ending in an emoji gave 252 characters and now gives 4; whole names come out the same.
- **After `4813c21`** (the rows from `SumoNetSupport.cpp` down): 68 events, one race each, under Clang's bounds check before these fixes: all raced and quit cleanly, no index out of bounds.
  Then 30 runs (18 bounds check, 6 AddressSanitizer, 6 release) and, with the tank and World Tour fixes, 17 more (3 bounds check, 14 release): no crash, hang, AddressSanitizer error or index out of bounds, and the tank's overflow is gone.
  Then 12 with every fix (4 AddressSanitizer, 4 each of x86 and x64): no crash, hang or AddressSanitizer error. Two player Grand Prix races finished in AddressSanitizer and x64, and a four player party play race in AddressSanitizer;
  the three party play walks of the release builds got no further than the character select.
- **Lobbies and voice:** a test inside the game called the real functions with made-up lobbies and players. The old code gave a use after free, a double free, a write past the list and a crash; the new code none.
- **World Tour animations:** a test inside the game held the padlock's animation as the menu does, raced, and stopped it. The old code crashed in `SeInstanceAnimationStreamNode::Stop`; with the fix the pointer was cleared.
  The menu itself was not walked through, and the trophy's and galaxy's pointers, which are cleared in the same place, were not tested.
- **After `d2c2eb9`** (the rows from `KeyFrameEntry.cpp` down): every fix of the five commits from `a0999b0` was read again in the diff, with the code around the doubtful ones; nothing had to be undone.
  68 events, one race each, under the bounds check with counters for the path search and the key frames: the read past the table came four times, in World Tour events 47 and 57.
  The same 68 under AddressSanitizer before these fixes: no error, crash or hang. A check of every line of the tracks they loaded (58 loads) found no respot search and no walk to another line that does not end;
  in 35 of the races a search found no racing line. The key frame search on its own, old and new, over 200,000 made-up tables: the same key wherever the old one stayed in the table or read one past it.
  With the fixes: x86 and x64 build, and 54 runs (36 AddressSanitizer, 20 of them menu walks, 10 bounds check, 4 each of x86 and x64) had no crash, hang, AddressSanitizer error or index out of bounds.
- **Not tested:** an online session, so the rows about other players' data, votes and stickers are only read. The rare crash and freeze while a race's end loads `Stickers` could come from the first bug, but nothing proves it.
- **Seen and left** (all **E M O**; addresses in section 11): leaving Time Attack while a ghost downloads and starting another leaks the first reader, whose late answer still goes into the shared 128 KB buffer, within its bounds; a second XInput pad plugged in during the game is given the first one's number; two fingers lifted in one touch message leave one touch
  held until the next message; each voice chat stream that is closed leaks its 176 KB buffer (the sound thread may still be reading it);
  `SlInput_IsXInputDevice` leaks a few bytes for each device it checks;
  without the DLC track, `cFriendsMenu::GetTrackHash` takes the wrong track for boards 17 to 20 (and their mirrors), so the player's rank is kept under another track;
  a network packet over 1,200 bytes is never taken from Steam's queue (`NetSocket::Recv`), so it blocks those behind it; a replaced or timed out sound clip transfer leaks its object;
  Capture the Chao divides by zero in an arena without Chao markers; if a weapon object cannot be set up, its pool entry stays in use (`WeaponManager::CreateWeaponObject`).
