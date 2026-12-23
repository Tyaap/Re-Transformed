# Findings for the `master` branch

Things learned while making the 64-bit build that would make the faithful reconstruction on `master` more accurate or
easier to read. None of them changes what the 32-bit game does, unless noted. Line numbers are those of `master` on
2026-12-22. "In the files" means checked in every such file of the Steam game.

## Still to change after `76e21b2`

`76e21b2` made many of the changes below. Merging it into `enhanced` (`f7b6e4e`, 2026-12-23) showed two that need another
look:

- **`MoviePlayer2.cpp`, `PlayMovieCommand`**: the block's size became `offsetof(PlayMovieCommand, m_payload)`, not
  `sizeof(SlRenderCommand)`. Both are 16 in the 32-bit build, so `master` works. In the 64-bit build they are 28 and 32:
  the commands after it are misaligned, and the game crashes as it starts, in `SeEntity_SendInterpolatedWorld`. The struct
  repeats the command header's fields; with an `SlRenderCommand` member in their place the two cannot differ. `enhanced`
  has the right size but still the repeated fields.
- **`SlResourceMesh.h`, `SlResourceMeshMaterial`** (optional): `m_values[4]` shares a union with named fields that end in a
  pointer, which only fits the 32-bit build. `enhanced` has the named fields alone and `CopyTo`, which `SlCollShapeMesh.cpp`
  uses. The same on `master` would avoid a merge conflict.

When merging `master` into `enhanced`, check each new `offsetof` and `sizeof` against the 64-bit layout and run a race in the
64-bit build. The unit tests did not find the first one.

## Wrong or missing types

| Where | Now | Should be | Why |
|---|---|---|---|
| `GameConfig.h:135` `m_markerTextureAircraft` (+0x80), `GameDatabase.cpp:2203` | `int`, `GetInt` | `const char*`, `GetString` | The column `MarkerTextureAircraft` holds a string in all 67 cells. Nothing reads the member. |
| `SlModelResource.h:31` `SlAnimResource`, `:87` `m_pAnimResource` | a class of its own | `SlSkeleton`, `m_pSkeleton` | The resource at +0x0C is the model's skeleton. |
| `SlSkeleton.h:97-98` `m_unknown20`, `m_unknown24` | unnamed | the bind pose's bone matrices and user channel values | A model instance starts from them. |
| `SlResourceMeshMaterial`, fourth word | a value | `const char*` | The material's name, for example `:slideywall.collisionmaterial`. |
| `SlMaterialBinding`, `SlAnimResource`, first 8 bytes | unknown | the resource header's `m_nameHash` and `m_pName` | Same header as every other resource. |
| `SiffLoader.cpp:57`, `KSiffLoader.cpp:27` `m_relocationCount` (+0x10) | a count | the id of the data chunk the relocations belong to | In the files it is always the id of a chunk. |
| `SlShaderConstantDesc` | partly unknown | +0x0 pointer to the structure's `SlConstantBufferDesc`, +0x4 name offset (guessed), +0x8 name hash | |

## Sizes written as numbers

These are the size of a class, so `sizeof` says what they are:

| Where | Number | Is |
|---|---|---|
| `SeParticleEmitter.cpp:40` | `0x100` | `sizeof(SlDefinitionParticleEmitter)` |
| `SeParticleReference.h:23` | `224` | `sizeof(SeSceneManagerTask)` |
| `SlCamera.inl:9` | `80` | `sizeof(SlCamera)` |
| `SlCarDamage.cpp:176` | `752` | `sizeof(CarWheelDamageBody)` |
| `SlDecompBatch_MuxFile.cpp` | `56` | `sizeof(SlDecompressStream)` |
| `SlSceneGBufferTask.cpp:314` | `32` | `sizeof(SlSceneSortList)` |
| `SlRenderer.h:26-27`, `MoviePlayer2.cpp:78` | `0x10` | `sizeof(SlRenderCommand)`, the header before a command's payload |
| `VehicleModel.cpp` (2), `ST_EmTextureManager.cpp` `MakePackageTexture`, `ST_EmRenderer.cpp` | `4` | the size of a pointer payload |

One goes the other way: in `SlAudio_Wwise_AkIOHookAsync.cpp:271` and `SlAudio_Wwise_AkIOHookBlocking.cpp:85` the custom
parameter size `sizeof(SlFileHandle*)` is also taken as the file's **block size** by the file package layer. The packages
need 4 there, so a named constant is clearer.

## Counts and ownership

- `SlConstantBufferDesc::m_pMembers` has `m_count` entries. A constant buffer may have no data.
- `SlMaterial2::m_ppPassStates` has one entry for each technique.
- `TexturePack::m_textures` holds `m_numTextures` entries, and the structures can be in a header the packs share.

## Reads past the end

Found with AddressSanitizer in the 64-bit build; the same code is on `master`. All harmless on x86 unless noted, and maybe
in the original too, so compare with its code before changing them.

| Where | What |
|---|---|
| `RacerCollisionListener.cpp:124` | `memcpy` between overlapping blocks, meant to spread a zero over the eight normals. Only a forward dword copy does that; with today's `memcpy` the normals after the second can keep old values. A `memset` is what is meant. |
| `cFrontEndManager.cpp:158`, `:2583` | `FruitMachineHashes[1]` is read, but the array has one set: the word is whatever follows the array. |
| `SumoFriendList.cpp:21` | `m_id("NOT_SET", 128)`, `m_name("NOT_SET", 512)`: the second argument is the length to copy, so 120 and 504 bytes after the literal are copied too. |
| `SlCameraBase.cpp:21` | 32 bytes copied from a shorter name. |
| `SlRenderer.cpp:276` | `QueueFunctionTask` copies the payload's size rounded up, past the end of the caller's payload. |
| `KSiffLoader.cpp:56`, `SlResourceDatabase.cpp:351` | After the last chunk, the header of one more is read. |
| `SlResourceDatabase.cpp:351` | `UnregisterData` moves the second buffer on by the **next** chunk's `m_secondOffset`, `RegisterData` (`:561`) by the finished chunk's. |

## Lost device

While the graphics device is lost the `Lock` of `SlTexture_Platform`, `SlVertexStream_Platform` and `SlIndexStream_Platform`
gives no memory (`m_deviceLost`), and many callers write to it anyway: `SeGiInstanceCameraVolume::CreateTexturesTask` and its
update in `SeGINodes.cpp`, `CarSkidMarks::CreateIndexBuffer`, `SeWindow_Tasks_Create.cpp` (`m_texture290`),
`SlScenePSSMMaskTask.cpp` (`m_rotations`), `SlSceneSSAOTask.cpp` (the noise) and others. The enhanced version crashed in the
first once, and in the second with a simulated loss.

The check isn't needed: Direct3D 9 lets a buffer or texture be locked while the device is lost, and managed-pool ones keep
what is written. Without the check they are also filled correctly. Only a default pool resource that couldn't be created
is missing until the reset.

## Threads

Read in `master`'s source, not seen to fail there. The enhanced version crashed in both places, where its own changes make
it more likely.

- `WaterManager::AllocTask` has no lock. The render thread writes tasks too (`Water13Renderable::Register` as a track loads,
  `UnRegister`, `WaterTrail::OnDestroyTrail`) while the main thread writes to the same buffer or changes buffers.
- `Water13Renderable_OnUnregisterData` frees `sm_pLodJobData` and `sm_pSortedLodJobData` without waiting for the water
  thread, which may still be drawing the last frame's water with them.

## What the game's files hold

- `WeaponPodDefinitionNode` +0xEC is 0.4 in every file.
- `TriggerPhantomInstanceNode::m_pCameo` holds garbage in some files; `OnCreate` clears it.
- `NavRacingLineSeg` +0x38 to +0x40: two words set in every file and never read.
- Navigation files: 27 are version 9, 11 are version 8 (which the game ignores). Their relocation chunks are empty.
- A relocation chunk's list ends at type 0. There is no `QKLU` chunk; the `INFO` chunk is not used.
- SumoTool object kinds that occur: `TXTR`, `GROP`, `TEXT`, `GORD`, `SCIS`, `PNTR`, `GNRC`, `HELP`.
- A model's work area is all 0. A collision mesh's sections can start at unaligned offsets.
- Padding is filled with `ADADADAD`, `0BADF00D` or `B00B1E55`.
- Files left over with older layouts: the fonts of `pause_menu_*.stz`, the text pack of `worldtour_loading_outrun_*.stz`,
  `viewermodel/viewer*.dat`.
