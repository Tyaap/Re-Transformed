# Memory, thread and undefined behaviour bugs

Review of the game code in `recon/` on `enhanced` at `a8a3535`, finished 2026-12-27. **Parts 2 to 7 are now fixed in `enhanced`**;
each part says how. `master` keeps the original's bugs on purpose, so there they are still open (except the one marked Fixed in part 7).
A second review on 2026-12-28 found the bugs of [part 12](#12-second-review); they are fixed in `enhanced` too.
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
| 3.7 | `SumoNetMatchPeer.cpp:736` `ReadPeerData`, then `SetupPlayers` (`:418`) | E M O | 3-bit player count (up to 7) into `m_players[4]`. `ReadJoinFlags` (`:271`) takes the count the same way. | Read |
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
| `EntityVisibilityManager::m_infos` | E M O | Render: `AddEntityTask` adds and deletes (`EntityVisibilityManager.cpp:87`) | Main: `OnMainThreadUpdate` walks it (`:451`) | Use of a deleted record or a moved array |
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
| `SumoNetMessageManager.cpp:241-242` `ReceiveMessage` | E M O | `CreateMessage` can return null, used untested. | Hostile peer: the game itself never sends delayed messages |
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
| 6.9 | `RaceNetReplay.cpp:258` `OnLoaded` | E M O | Racer and frame counts from the file are unchecked; this one also writes. | Bad local replay, opened from the debug menu | Read |
| 6.10 | `Tournament.cpp:94` | E M O | Reads 12 entries of `m_placePoints[10]`. Lands in padding: harmless. | Always | Read |
| 6.11 | `Race_GameTypeTargetSmash.cpp:272` | E M O | Types 4 to 12 read past `m_targetValues[4]`. A quirk of the original's layout. | Those target types | Read |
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
  types, logging or comments. For the original, the functions in section 11 were read in a decompiler or disassembler. No bug was run in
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
