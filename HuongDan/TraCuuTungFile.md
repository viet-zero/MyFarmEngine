# Tra cứu theo từng file mã nguồn và kiểm chứng

Ngày rà: 20/11/2026. Đối chiếu 161 file .h/.cpp dưới Engine, Game, Gameplay, Tests và target trong CMakeLists.txt. Bảng này chỉ mô tả file có trong bản hiện tại; file zero-byte được ghi rõ là không có implementation. Để biết API/biến chủ chốt và call flow, đọc phần tương ứng trong HuongDanChiTiet.md. Để sửa không cần đoán, đi theo từng hàng: file → caller → dữ liệu → test.

Phân loại:
- BUILD: được CMake đưa vào engine/game/tool.
- TEST: executable/test CTest.
- HEADER: contract/header-only utility.
- SCAFFOLD: rỗng hoặc chưa được target/caller dùng; chưa phải feature.
- VENDOR/asset không nằm trong phạm vi 159 file first-party này.

## A. Engine

| File | Nhóm/tác dụng | API/state cần hiểu; sửa khi |
|---|---|---|
| Engine/Animation/Animator.h | BUILD, contract clip/timeline | AnimationMarker{name,time}; AnimationMarkerHit{name,occurrences}; AnimationClip{firstFrame,frameCount,framesPerSecond,loop,markers}; AnimatorSnapshot{clipKey,elapsed,paused,started}; Animator methods Play/Update/MarkerHits/Pause/Finished/Frame/Save/Restore/Reset. |
| Engine/Animation/Animator.cpp | BUILD, timeline thật | IsValid validates range/fps/markers; Play preserves identical clip; Update counts markers over loops and clamps non-loop; Frame maps elapsed to atlas frame; Restore clamps saved elapsed; Reset clears state. Change timing/event logic here; VisualCatalog defines clip data. |
| Engine/Audio/AudioFeedback.h/.cpp | BUILD, minimal Windows SFX | PlayPortalSound(opening): true selects portal_open.wav, false selects portal_close.wav; resolves from AssetRoot/Audio, calls WinMM PlaySoundW async on Windows, no-op elsewhere. Call after successful action only. Replace WAV at same path to change cue; add a new API/asset/call for new event. No mixer, volume or error return yet. |
| Engine/Core/Application.h/.cpp | BUILD, app loop | Initialize, Run, Shutdown, AdvanceFrame; private Refresh, DrawFrame. Members game/window/renderer, lifecycle/reentry/suspend flags, FixedStepClock, cached framebuffer size. Modify lifecycle/pause/resize only with Lifecycle/FixedStep tests. |
| Engine/Core/Window.h/.cpp | BUILD, GLFW | Create/destroy/poll/swap/close/framebuffer/native window; m_Window and m_GlfwInitialized. Context is required before GL resource creation. |
| Engine/Core/Time.h/.cpp | BUILD, wall/fixed time | Time Reset/Update/GetDeltaTime/GetFrameDeltaTime/GetTime; FixedStepClock Advance/Alpha/TotalSteps/DroppedSeconds. Constants MaxDeltaTime=.1, StepSeconds=1/60, MaxFrameSeconds=.25, MaxSteps=6. |
| Engine/Core/IGame.h | HEADER | Lifecycle virtual contract: Initialize, ProcessInput, SimulationPaused, SynchronizePresentation, ResizeViewport, Update, Render(alpha), Shutdown. Add app-level hook only if Application calls it. |
| Engine/Core/Engine.h/.cpp | SCAFFOLD (0 bytes) | No symbols or implementation; not the active Application. Do not place changes here unless intentionally implementing new abstraction and adding CMake target/callers. |
| Engine/Core/EntryPoint.h | SCAFFOLD (0 bytes) | No entry-point implementation; actual main/WinMain in Game/main.cpp. |
| Engine/Event/EventBus.h/.cpp | BUILD | GameEvent kind/target/pos/amount/actionId; Publish bounded at 256, Take, Events, Pending, Clear. Add event types only when producer and consumer/tests are defined. |
| Engine/Graphics/Camera2D.h | HEADER | Resize, SetWorldSize/Position/Zoom, Follow, ViewSize, ViewProjection, WorldToScreen, ScreenToWorld; fields viewport pixels, zoom, center, world size. |
| Engine/Graphics/Canvas2D.h/.cpp | BUILD | Initialize/Shutdown, Begin/BeginWorld, Image/Sprite/SpriteEllipse/Ellipse/Cover/Rectangle/End; Submit/Flush/SetProjection; instance {rect,uv,tint}; GL handles, current texture/mask, draw count, capacity1024. Modify batching/shader state; CanvasTests pixel-check. |
| Engine/Graphics/Renderer.h/.cpp | BUILD | Initialize, Resize, BeginFrame, EndFrame, Shutdown. Only viewport/frame clear state (m_Width/Height); sprite submission is Canvas2D. |
| Engine/Graphics/Shader.h/.cpp | BUILD | Load vertex/fragment, Reset, Id; m_Id. Compile helper emits shader log. GLSL at Assets/Shaders. |
| Engine/Graphics/Texture2D.h/.cpp | BUILD | Load path, Upload ImageData, Reset, Id/Width/Height; owns GL id, dimensions; noncopyable. Ensure context alive on Reset. |
| Engine/Input/Input.h/.cpp | BUILD | Initialize GLFW callbacks; held state IsKeyPressed; edge ConsumeKeyPress/ConsumeMousePress; ClearPresses on focus loss. Static window + bounded edge arrays. Gameplay mapping is outside this file. |
| Engine/Resources/AssetPath.h/.cpp | BUILD | AssetRoot and FindAsset resolve runtime assets near executable; avoid current working directory hard-code. |
| Engine/Resources/ImageData.h/.cpp | BUILD | ImageData pixel buffer/dimensions/channels; DecodePng(path,out,error) CPU decode via stb; GPU upload is Texture2D, separate failure stage. |

## B. App wrapper and tools

| File | Group/function | Where to edit |
|---|---|---|
| Game/main.cpp | BUILD entry | Run parses supported CLI flags, constructs RuntimeLog/Game/Application, handles errors and orderly shutdown; ShowFailure message. Add command-line option here and SceneOptions/GameConfig only if runtime behavior needs it. |
| Game/RuntimeLog.h/.cpp | BUILD diagnostics | Tee preserves stdout/stderr and file; EnvironmentPath reads MYFARM_LOG_DIR; RuntimeLog ctor/dtor redirects/restores streams; Ready/Path inspect output. |
| Game/GameApp/Game.h/.cpp | BUILD adapter | Game implements IGame by forwarding lifecycle/input/pause/resize/update/render to GameplayState; m_gameplayState owns current state. Add no duplicated gameplay rules here. |
| Game/GameApp/GameConfig.h | HEADER config | windowWidth1280, windowHeight720, title, vsync=true, SceneOptions scene. Start window defaults here. |
| Game/GameApp/GameInitializer.cpp | SCAFFOLD/unlinked | 6-line legacy initializer; confirm CMake target/callsite before using. |
| Gameplay/Assets/AssetAudit.cpp | BUILD tool | CLI validates manifest, clips, coverage and outputs diagnostics/exit code. Change validation invocation/command-line only when schema changes; logic belongs AssetManifest/VisualCatalog. |


## C. Gameplay runtime, asset, world

| File | Group/status | API, state and where to modify |
|---|---|---|
| Gameplay/Assets/AssetManifest.h | BUILD contract | AssetRecord fields id/kind/source/exportPath/status, grid/frame dims, anchor/alpha, frame window/margin/spacing; AssetValidation(valid/reason/path/image); AssetManifest Load/Find/Validate/ResolveInside/FrameUv plus Records/Errors. |
| Gameplay/Assets/AssetManifest.cpp | BUILD parser/validator | CsvRow handles quoted CSV; Number/Identifier validate typed data and ID; Load parses into temporary list, rejects duplicates/schema/path/status; Find ID; ResolveInside constrains to allowed directory; FrameUv atlas rectangle. Schema changes belong here and AssetTests/AssetAudit. |
| Gameplay/Graphics/AssetTextures.h/.cpp | BUILD runtime resource cache | Initialize root; Load(id) lazy-loads and caches texture; Loaded/Record/FrameBounds query; Shutdown frees owners. m_Textures unique_ptr owner, m_ById non-owning pointer, m_Warned suppresses duplicate warning, m_Bounds cached alpha bounds. |
| Gameplay/Assets/AssetAudit.cpp | BUILD CLI | Reads compile-time manifest/visual/coverage paths; validates catalog, emits errors and nonzero exit when invalid. |
| Gameplay/Graphics/SpriteGeometry.h/.cpp | BUILD placement | SpriteFrameBounds pixel alpha and canvas/reference dimensions; SpritePlacement full/visible rectangles; MeasureSpriteFrames; PlaceSprite(feet,height,flip,pivot); FitSprite; HotbarLayout::ForViewport. HumanHeight132/PetHeight72. Presentation only, never collision. |
| Gameplay/Graphics/VisualCatalog.h/.cpp | BUILD clips | VisualState Idle/Walk/Run/Action/Hurt/Sleep; Facing Any/Down/Left/Right/Up; VisualClip asset/timeline/direction/availableFrames/flip/profile/kind/state/sourceRow. Load/Find/AssetIds/ValidateAgainst; AnimationController Select/Update/Frame/MarkerHits/Finished/Save/Rebuild; FacingFromVelocity; ResolvePlayerState; GrowthFrame. Parse helpers State/Direction/Number/Split/AssetKind/ActionMarkersValid/Key. |
| Gameplay/Graphics/WorldArt.h/.cpp | BUILD art atlas | CanonicalTerrainMask, ArtDirection; ArtAtlas Load/Reset/Find/Draw and texture/frame map; VisualScale human/tree/house/gate/fence and Load; WorldArt Load/Reset/LoadCozy/Ready/Terrain/Sprites/Actor. |
| Gameplay/Graphics/RenderOrder.h/.cpp | BUILD depth queue | RenderKind enum; RenderEntry{kind,index,footY,sequence}; Begin resets viewport/entries; Submit validates finite positive bounds/culls; Sort footY then stable sequence; Entries read-only. |
| Gameplay/Graphics/HotbarVisibility.h | HEADER utility | VisibleSeconds=4, FadeSeconds=.6; Update(seconds,activity) resets/decrements timer; Alpha clamps. m_Remaining UI-only. |
| Gameplay/Graphics/HudText.h | HEADER utility | HudGlyph returns 7-segment bitmap rows for UI text. Edit glyph table/character mapping to support glyphs; no font asset or shaping system. |
| Gameplay/Events/BuyItemEvent.h | SCAFFOLD (0 bytes) | No event definition; current trade is direct typed function, not event-driven through this file. |
| Gameplay/Events/DamageEvent.h | SCAFFOLD (0 bytes) | No definition/caller. |
| Gameplay/Events/HarvestCropEvent.h | SCAFFOLD (0 bytes) | No definition/caller; current GameEventKind::CropHarvested is used. |
| Gameplay/Events/PlantCropEvent.h | SCAFFOLD (0 bytes) | No definition/caller; current GameEventKind::CropPlanted is used. |
| Gameplay/World/WorldMap.h/.cpp | BUILD world model | Zone/Terrain/WorldCell/TileRange/WorldChunk/WorldObject/DynamicCollider/WorldPortal; constants map geometry; LoadObjects/LoadStaticColliders, TryCell, CanMoveTo/CanOccupy, HasLineOfSight, VisibleTiles/Chunks, ChunkAt, ZoneAt, Spawn, LoadPortals/Portal/SetPortalOpen/ResetPortals/TickPortals/SetObjectActive/Intersects. |
| Gameplay/World/WorldPortals.cpp | BUILD portal implementation | LoadPortals checks CSV, unique ID, bounds and containing blocker; Portal lookup; PortalPassage exception when open; SetPortalOpen checks occupant on close; Reset; Tick progress. See Portal data/save tests. |
| Gameplay/World/ForegroundTrees.h/.cpp | BUILD canopy config | ForegroundTree fields gameplayId, canopyOrigin/Size, footY, interaction, fruitCount; Load(csv,world) requires matching blocked tree object and valid fields; Entries, Contains. |
| Gameplay/World/WorldDistribution.h/.cpp | BUILD decor algorithm | VisualHash deterministic variation; PoissonDiskPoints(extent,radius,seed) deterministic spacing. Change output distribution here, filtering/zone cache in DemoScene2D::CacheDecor. |
| Gameplay/World/DemoScene2D.h/.cpp | BUILD active scene | Public API and all important state are itemized in HuongDanChiTiet.md; chronological UpdateSimulation and render passes are in the section “Đọc DemoScene2D theo đúng luồng source”. This file owns scene composition, not reusable gameplay rules. |
| Gameplay/World/SceneOptions.h | HEADER settings | demoMode, npcAI, petFollow, debugOverlay; all false by default. |
| Gameplay/Systems/CollisionSystem.h/.cpp | BUILD movement solver | MoveAndSlide(world,pos,direction,speed,dt,collider,otherActors); normalize, clamp, substep, X then Y. Speed units world/sec, collider halfSize. |
| Gameplay/Systems/InteractionSystem.h/.cpp | BUILD gameplay rules | InteractionTarget/Actor/Action and enums detailed in HuongDanChiTiet.md; Operation/Reward/ToStorage/Nearest/CheckOwned/Check/Use/UseGarden/Apply/Start/Activate/Impact/Complete/TickAction/Cancel/Tick. Constants Range100,Cooldown.35,StaminaCost2. |
| Gameplay/Systems/Trade.h | HEADER-only transaction | Market 4 rows, TradeKind/Result; TransferProduce withdraw/deposit, Trade buy/sell. Request monotonic anti-replay; validate ownership, funds, capacity, overflow before changing actor. |
| Gameplay/Crops/Crop.h/.cpp | BUILD crop catalog | CropId None/Turnip/Carrot/Potato; CropState; CropDefinition id/seed/produce/growthSeconds/waterSeconds; FindCrop and CropFromSeed. |
| Gameplay/Inventory/Inventory.h/.cpp | BUILD typed stack model | ItemId stable values; ItemDefinition key/maxStack/tool; ItemStack item/quantity; Inventory slot methods/count/add/remove; MaxSlots48/DefaultSlots12; Starter inventory; DefaultHotbar. Atomic TryAdd/Remove. |
| Gameplay/Inventory/HomeStorage.h | HEADER ownership/region | enabled,ownerId,origin,size,items; Contains finite half-open bounds; Receives checks actor owner and both positions; PlayerGarden defaults owner1/origin(1400,640)/size(2440,1664). |
| Gameplay/Save/Save.h/.cpp | BUILD save codec/SQL | SavedPortal; FarmSave position/money/slot/seed/bag/home/targets/portals; SaveResult message/state/success; EncodeSave/DecodeSave validation; SaveManager Write/Read ODBC. Helpers Write/ReadInventory, Finite, Connection Open/Execute. |
| Gameplay/Effects/EffectPool.h/.cpp | BUILD feedback | Effect kind/position/velocity/age/lifetime/value; Spawn finite/cap checks; Consume converts events; Update moves/expires/shake; Clear/Active/Shake. Capacity128. |
| Gameplay/States/GameState.h | HEADER state interface | Enter/Update/Render/Exit virtual contract. Derived GameplayState implements. |
| Gameplay/States/GameplayState.h/.cpp | BUILD state/preview | Enter, ProcessInput, Update, Render(alpha), Exit, SetMode, LoadPreview, UpdateTitle; owns canvas/assets/demo. m_Mode values 0/1/2/3 landscape/library/history/gameplay; m_Selected, m_Ready. Pause/input ownership is set here. |
| Gameplay/Player/SceneInput.h | HEADER input buffering | SceneInput held movement/running plus edges and pointer/mode; SceneInputBuffer Capture/Consume/Clear merges edges across frames until fixed tick. |
| Gameplay/Player/Movement2D.h | HEADER math helper | Movement direction/speed helper; check exact callsites via rg before changing, active scene movement is CollisionSystem::MoveAndSlide. |

## D. File khai báo nhưng chưa có hệ thống đang chạy

Danh sách dưới đây là các file zero-byte trong lần kiểm kê. Không có hàm, field hay hành vi nào để sửa. Tên class/method ở một số header khác có thể chỉ là ý định cũ. Nếu muốn triển khai feature, trước tiên viết contract/state ownership, thêm .cpp vào CMake target, caller thật, asset/data, test và docs.

| File | Hiện trạng |
|---|---|
| Engine/Core/Engine.cpp, Engine/Core/Engine.h, Engine/Core/EntryPoint.h | Rỗng; runtime dùng Application và Game/main.cpp. |
| Gameplay/Animals/Animal.cpp | Rỗng; header khai báo Update/Move/Eat/Produce nhưng chưa có định nghĩa/link/caller. |
| Gameplay/Building/Building.cpp | Rỗng; Place/Upgrade/Destroy mới là declaration. |
| Gameplay/Components/AnimalComponent.h, BuildingComponent.h, CropComponent.h, HealthComponent.h, InventoryComponent.h, NPCComponent.h, PlayerComponent.h, PositionComponent.h, ToolComponent.h, VelocityComponent.h | Tất cả rỗng; component/ECS chưa được triển khai qua các file này. |
| Gameplay/Events/BuyItemEvent.h, DamageEvent.h, HarvestCropEvent.h, PlantCropEvent.h | Rỗng; runtime events hiện ở Engine/Event/EventBus.h. |
| Gameplay/Fishing/FishingSystem.cpp | Rỗng; Cast/Reel/CatchFish ở header không phải gameplay đang chạy. |
| Gameplay/MIning/MiningSystem.cpp | Rỗng; BreakRock/SpawnOre declaration-only. |
| Gameplay/NPC/NPC.cpp | Rỗng; Update/Talk/Trade/FollowSchedule declaration-only. |
| Gameplay/Player/Player.cpp | Rỗng; Player.h Update/Move/Interact/UseTool/OpenInventory declaration-only. Runtime player ở DemoScene2D + InteractionActor. |
| Gameplay/Quest/Quest.cpp | Rỗng; Accept/Update/Complete declaration-only. |
| Gameplay/Systems/AnimalSystem.h, BuildingSystem.h, CraftingSystem.h, CropSystem.h, DayNightSystem.h, EconomySystem.h, FishingSystem.h, InventorySystem.h, MiningSystem.h, NPCSystem.h, PlayerSystem.h, QuestSystem.h, ToolComponent.h, ToolSystem.h, WeatherSystem.h | Rỗng. Có header trùng tên CraftingSystem tại Gameplay/Crafting với declaration; không đồng nghĩa hệ crafting có logic. |
| Gameplay/World/Beach.cpp/.h, Farm.cpp/.h, Forest.cpp/.h, Mine.cpp/.h, Town.cpp/.h, World.cpp/.h | Rỗng hoặc declaration-only; world thực thi trong WorldMap, WorldDistribution, WorldPortals, DemoScene2D. |

Các non-empty declaration-only nên thận trọng:
- Gameplay/Crafting/CraftingSystem.h chỉ class/method declaration, không implementation/target.
- Gameplay/Fishing/FishingSystem.h khai báo Cast/Reel/CatchFish, .cpp rỗng.
- Gameplay/MIning/MiningSystem.h khai báo BreakRock/SpawnOre, .cpp rỗng.
- Gameplay/NPC/NPC.h và Gameplay/Player/Player.h là lớp cũ không được dùng làm nguồn state của runtime.
- Gameplay/Building/Building.h, Animals/Animal.h, Quest/Quest.h declarations only.
- Gameplay/World headers empty hoặc class-only; không thêm logic vào chúng nếu không đồng thời tạo implementation và target.

## E. Tất cả test files và loại bằng chứng

Tên executable CTest tra trong CMakeLists; mỗi test bảo vệ một lớp hành vi, không thay nhau.

| File/test | Ý nghĩa kiểm tra / không chứng minh |
|---|---|
| Tests/ActionTransactionTests.cpp — gameplay.action_transaction | Start/impact exactly-once, cancel/target change/action IDs; không kiểm art đẹp. |
| Tests/AnimatorTests.cpp — engine.animator | frame bounds, timeline/loop/pause/dt/markers/snapshot. |
| Tests/AssetTests.cpp — assets.validation | manifest, file/path/PNG/atlas/record validation. |
| Tests/CameraTests.cpp — engine.camera | projection, zoom, constrain, world-screen inverse, viewport. |
| Tests/CanvasTests.cpp — engine.canvas | OpenGL output/pixel, texture batching/alpha/mask reset; cần graphics context. |
| Tests/CollisionTests.cpp — gameplay.collision | collider footprint, substep/slide, static/dynamic obstruction and scene examples. |
| Tests/EffectTests.cpp — gameplay.effects | effect capacity, invalid data, lifetime/update/shake. |
| Tests/FarmingTests.cpp — gameplay.farming | crop lifecycle, water/growth/harvest/storage boundaries. |
| Tests/FixedStepTests.cpp — engine.fixed_step | accumulator, max steps, dropped time, alpha. |
| Tests/ForegroundTreeTests.cpp — gameplay.foreground_trees | CSV/tree ID ↔ blocker, field validation. |
| Tests/GameplayFixedRateTests.cpp — gameplay.fixed_rate | scene input/replay behavior at fixed rate. |
| Tests/GameplayRuntimeTests.cpp — gameplay.runtime | integrated scene input, camera, UI, farm/shop/save/render behavior; uses real scene code. |
| Tests/InteractionTests.cpp — gameplay.interaction | range/facing/tool/stamina/capacity/result rules. |
| Tests/InventoryTests.cpp — gameplay.inventory | typed stacks, capacity, atomic add/remove. |
| Tests/LifecycleTests.cpp — engine.lifecycle | initialize/shutdown/reentry/pause/refresh/resource lifetime. |
| Tests/RenderOrderTests.cpp — gameplay.render_order | cull, foot-Y order, stable ties. |
| Tests/SaveTests.cpp — gameplay.save_codec | Encode/Decode version, valid/corrupt bounds and roundtrip; not proof of user's SQL server connectivity. |
| Tests/SpriteGeometryTests.cpp — gameplay.sprite_geometry | alpha bounds, pivot/feet placement/fit/flip. |
| Tests/TimeTests.cpp — engine.time | wall clock delta clamp and invalid clocks. |
| Tests/VisualAssetValidationTests.cpp — assets.visual_cross_validation | asset manifest + clip + coverage cross references. |
| Tests/VisualCatalogTests.cpp — gameplay.visuals | CSV parsing, state/facing lookup, markers, catalog logic. |
| Tests/WorldMapTests.cpp — gameplay.world | terrain/cells, CSV objects/colliders, bounds/LOS/chunk/portal world geometry. |

Optional CMake tests also include assets.visual_audit_cli, game.windows_launch (Windows only), game.smoke, assets.fallback. See exact add_test block to know args/labels. Test executable success is only the assertions in that file; visual acceptance, long playthrough, FPS, SQL Express setup and packaged clean-machine behavior need separate manual/integration evidence.

## F. Phần đường dẫn còn lại, ghi rõ từng file

Các cặp .h/.cpp ở bảng C vẫn mô tả cùng một subsystem; dưới đây tách các đường dẫn có thể bị hiểu là chỉ tồn tại một file. Đây là mục lục kiểm tra path, không hàm ý header-only/scaffold có logic.

| Path thật | Ý nghĩa/hàm cần tìm |
|---|---|
| Game/RuntimeLog.cpp | EnvironmentPath, tạo thư mục log, chọn MYFARM_LOG_DIR/LocalAppData và lắp tee streams. |
| Game/GameApp/Game.cpp | Game::Initialize/Update/Render/Shutdown; adapter mỏng chuyển lời gọi tới GameplayState. |
| Engine/Input/Input.cpp | GLFW callbacks và edge buffers; key presses được consume một lần. |
| Engine/Core/Application.cpp | Vòng lặp, fixed-step dispatch, suspend/refresh/teardown. |
| Engine/Core/Window.cpp | GLFW init/context/window, focus/framebuffer, destroy. |
| Engine/Core/Time.cpp | wall time và accumulator; xem constants trong Time.h. |
| Engine/Event/EventBus.cpp | Publish/Take và bounded vector event implementation. |
| Engine/Graphics/Renderer.cpp | OpenGL viewport/frame clear; không có gameplay draw dispatch. |
| Engine/Graphics/Canvas2D.cpp | GL instance buffer, projection, texture/mask batching, draw calls. |
| Engine/Graphics/Shader.cpp | Shader file read/compile/link/log và Reset. |
| Engine/Graphics/Texture2D.cpp | PNG decode/upload, GL texture parameters, Reset. |
| Engine/Resources/AssetPath.cpp | Tìm root assets từ executable/runtime location, không CMD current folder. |
| Engine/Resources/ImageData.cpp | PNG decode và error string; CPU pixel memory. |
| Gameplay/Assets/AssetManifest.cpp | CSV parser, ID/path safety, image and atlas validation, UV. |
| Gameplay/Graphics/AssetTextures.cpp | Owner/cache textures, bounds and warning dedup. |
| Gameplay/Graphics/SpriteGeometry.cpp | Alpha bounds, foot pivot, fit, hotbar layout. |
| Gameplay/Graphics/VisualCatalog.cpp | State/direction parser, clip+event validation, coverage, controller, facing/state helpers. |
| Gameplay/Graphics/WorldArt.cpp | Art atlas parser/draw, visual scale, terrain mask and actor frames. |
| Gameplay/Graphics/RenderOrder.cpp | viewport culling and stable foot-Y sort. |
| Gameplay/Effects/EffectPool.cpp | event-to-effect conversion, bounded spawn/update/expire/shake. |
| Gameplay/Crops/Crop.cpp | exact three CropDefinition table and lookup by CropId/seed. |
| Gameplay/Inventory/Inventory.cpp | ItemDefinition table, Starter, slot counting and atomic stacks. |
| Gameplay/Systems/CollisionSystem.cpp | MoveAndSlide finite validation/substeps/X-Y slide. |
| Gameplay/Systems/InteractionSystem.cpp | target selection, checks, operation, action reservation, apply, ticking. |
| Gameplay/Save/Save.cpp | inventory codec, payload version/validation, ODBC Connection/Write/Read. |
| Gameplay/World/WorldMap.cpp | terrain grid, object/static CSV, tile/LOS/culling/zone/spawn/AABB. |
| Gameplay/World/WorldPortals.cpp | portal CSV, passage opening and occupancy-safe closing. |
| Gameplay/World/WorldDistribution.cpp | deterministic hash and Poisson disk candidate generator. |
| Gameplay/World/ForegroundTrees.cpp | canopy manifest parse and tree-blocker cross-check. |
| Gameplay/World/DemoScene2D.cpp | active simulation+render composition; detailed chronological walkthrough in main guide. |
| Gameplay/States/GameplayState.cpp | preview/mode input, scene pause, render route, title update. |
| Gameplay/Assets/AssetAudit.cpp | CLI entry and reporting for cross-validator. |

### File rỗng/declaration-only — từng path

| Path(s) | Hiện trạng |
|---|---|
| Engine/Core/Engine.h; Engine/Core/Engine.cpp; Engine/Core/EntryPoint.h | 0 bytes. |
| Gameplay/Animals/Animal.cpp | 0 bytes; Animal.h only declares Update/Move/Eat/Produce. |
| Gameplay/Building/Building.cpp | 0 bytes; Building.h declares Place/Upgrade/Destroy. |
| Gameplay/Components/AnimalComponent.h; Gameplay/Components/BuildingComponent.h; Gameplay/Components/CropComponent.h; Gameplay/Components/HealthComponent.h; Gameplay/Components/InventoryComponent.h; Gameplay/Components/NPCComponent.h; Gameplay/Components/PlayerComponent.h; Gameplay/Components/PositionComponent.h; Gameplay/Components/ToolComponent.h; Gameplay/Components/VelocityComponent.h | All 0 bytes; no component fields currently defined in these paths. |
| Gameplay/Events/BuyItemEvent.h; Gameplay/Events/DamageEvent.h; Gameplay/Events/HarvestCropEvent.h; Gameplay/Events/PlantCropEvent.h | All 0 bytes; use Engine/Event/EventBus current GameEvent instead. |
| Gameplay/Fishing/FishingSystem.cpp | 0 bytes; header-only declarations do not link to an implementation. |
| Gameplay/MIning/MiningSystem.cpp | 0 bytes; header methods declaration only. |
| Gameplay/NPC/NPC.cpp | 0 bytes; NPC.h declarations only. |
| Gameplay/Player/Player.cpp | 0 bytes; Player.h declarations only; runtime is InteractionActor in scene. |
| Gameplay/Quest/Quest.cpp | 0 bytes; Quest.h declarations only. |
| Gameplay/Systems/AnimalSystem.h; Gameplay/Systems/BuildingSystem.h; Gameplay/Systems/CraftingSystem.h; Gameplay/Systems/CropSystem.h; Gameplay/Systems/DayNightSystem.h; Gameplay/Systems/EconomySystem.h; Gameplay/Systems/FishingSystem.h; Gameplay/Systems/InventorySystem.h; Gameplay/Systems/MiningSystem.h; Gameplay/Systems/NPCSystem.h; Gameplay/Systems/PlayerSystem.h; Gameplay/Systems/QuestSystem.h; Gameplay/Systems/ToolComponent.h; Gameplay/Systems/ToolSystem.h; Gameplay/Systems/WeatherSystem.h | All 0 bytes; no system API or implementation. |
| Gameplay/World/Beach.cpp; Gameplay/World/Beach.h; Gameplay/World/Farm.cpp; Gameplay/World/Farm.h; Gameplay/World/Forest.cpp; Gameplay/World/Forest.h; Gameplay/World/Mine.cpp; Gameplay/World/Mine.h; Gameplay/World/Town.cpp; Gameplay/World/Town.h; Gameplay/World/World.cpp; Gameplay/World/World.h | All 0 bytes; actual map in WorldMap and scene, not these named-zone stubs. |
| Gameplay/Crafting/CraftingSystem.h; Gameplay/Fishing/FishingSystem.h; Gameplay/MIning/MiningSystem.h; Gameplay/NPC/NPC.h; Gameplay/Player/Player.h; Gameplay/Quest/Quest.h; Gameplay/Building/Building.h; Gameplay/Animals/Animal.h; Gameplay/World/WorldDistribution.h; Gameplay/World/SceneOptions.h; Gameplay/Player/Movement2D.h | Non-empty header/declarations; check CMake and rg callsites before treating as runtime. They do not make their corresponding game system complete. |

| Gameplay/Components/ColliderComponent.h | HEADER BUILD dependency: ColliderComponent.halfSize defaults (18,12), half extents around foot center; scene supplies player/dog/NPC specific values. |
| Tests/WindowsLaunchTests.ps1 | TEST harness on Windows: launch/exit behavior; Windows integration, not portable unit test. |
| Tests/VisualAuditCli.cmake | TEST harness: runs AssetAudit CLI and checks expected success/failure output for invalid catalog. |

## G. Từ điển field dữ liệu: ý nghĩa, đơn vị và quyền sở hữu

Quy tắc: field là state/data tồn tại qua nhiều hàm; local variable chỉ là biến tính toán tạm trong một lần gọi. Không đổi local chỉ vì tên quen mắt. Mọi field có thể ảnh hưởng save cần qua FarmSave codec; mọi field ảnh hưởng collision phải có test và không suy ra từ sprite bounds.

### Engine/assets/animation/render

- ImageData: width/height pixels; alphaChannel có alpha thật; alphaMin/alphaMax thống kê alpha; rgba pixel buffer CPU (4 bytes/pixel sau decode).
- AssetRecord: id stable lookup; kind consumer type; source provenance; exportPath runtime relative path; status acceptance; columns/rows atlas grid; frameWidth/frameHeight pixels; anchorX/anchorY normalized authored pivot; hasAlpha metadata; firstFrame/frameCount valid window; marginX/Y border; spacingX/Y gap giữa cell.
- AssetValidation: valid bool; reason diagnostic token; path resolved absolute/runtime path; image decoded bytes/meta.
- AnimationMarker: name event token; time seconds trong clip. AnimationMarkerHit.occurrences số lần marker crossed kể cả loop wrap.
- AnimationClip: firstFrame atlas index 0-based; frameCount; framesPerSecond; loop; markers ordered. Duration=count/FPS.
- AnimatorSnapshot: clipKey stable composite key; elapsed seconds; paused; started để time-zero marker one-shot.
- VisualClip: assetId; timeline; facing; availableFrames atlas grid total; flipX UV mirror; profile entity identity; kind asset family; state animation mode; sourceRow diagnostics.
- VisualAnimationSnapshot: profile/state/facing + timeline, rebuild sau khi catalog reload.
- SpriteFrameBounds: left/top/width/height visible alpha pixel bounds; frameWidth/frameHeight full canvas; referenceHeight authored scale. SpritePlacement: origin/size full quad, visibleOrigin/visibleSize alpha-cropped draw bounds. HotbarLayout: slot/gap/padding/x/y/width/height logical framebuffer pixels.
- RenderEntry: kind dispatch, index source vector index, footY depth key, sequence stable tie break. World units.
- ArtFrame: uv normalized atlas rectangle, alpha bounds, pivot. VisualScale human/tree/house/gate/fence are display heights in world units, not collision sizes.
- AssetTextures m_Textures unique_ptr owns Texture2D; m_ById raw pointers borrow from owner; m_Warned IDs warning once; m_Bounds cached sprite geometry.

### World/scene/collision

- WorldCell: zone/terrain enum and blocked flag; data indexed row-major y*Width+x.
- TileRange left/top inclusive, right/bottom exclusive. WorldChunk x/y chunk indices + tile range.
- WorldObject: gameplayId logical stable identity; visualId asset selection; position top-left world units; size full width/height world units; blocked collision flag; active toggles existence.
- DynamicCollider: center world coordinate + collider component.
- WorldPortal: id save-stable; colliderId parent blocker; position/size rect; ownerId; door chooses corridor rule; open requested state; progress 0..1 animation/collision gate; pickRise render lift.
- ForegroundTree: gameplayId must match blocker; canopyOrigin/canopySize visual rect; footY depth key; interaction point; fruitCount initial stock.
- ColliderComponent.halfSize is half-width/half-height around foot-center; player (18,12), dog (22,13), NPC (18,12) at scene constants.
- SceneInput.movement held normalized-ish vector; pointerWorld click edge coordinate; hoverWorld current pointer; toggleGardenControl; running held; interact/action/hurt/reset/switchCharacter and cancel are edge actions; teleport/zoom/selectedItem are command values; paused suppresses/clears pending; toggleStorage/Market/save/load/grid/season are edge commands.
- SceneInputBuffer.m_Pending merges edge booleans across zero-tick render frames, retains held movement/running, accumulates/clamps zoom; Consume returns edges once while preserving held state; Clear discards all pending state.
- PresentationSnapshot player/npc/pet/camera positions only for interpolation. SceneSnapshot is read-only test DTO: positions, states/frames, inventory/effects/action/result/money/UI flags. Do not treat as persistence.
- DemoScene2D m_TargetTiles is index into m_Targets; indices invalidate after vector layout changes. m_Previous is interpolation origin. m_PickCamera is exact prior-render camera for click conversion. m_GameAge fixed simulation seconds. m_ArtSeason is review-only art selector. m_Scale is presentation, no physics.
- DecorStamp feet world point, height display size, phase deterministic wind phase. FencePanel origin/size geometry. TileFocus cell + pointer to target valid only while target vector layout stable. SpriteDraw borrowed texture pointer + UV + placement.

### Gameplay/events/animation/save

- GameEvent kind enum, targetId stable logical ID, position world, amount quantity/damage, actionId dedupe token. EventBus capacity 256; events are transient outbox and are cleared after consumers.
- Effect: kind; position/velocity world; age/lifetime seconds; value display quantity. EffectPool is presentation bounded capacity128; never authoritative.
- InteractionTarget: id stable/save key; kind; position target point; health; active; planted/ready; age/moisture seconds; stock/maxStock counts; regrowSeconds; item reward; crop ID; tilled state; revision increments when logical target state changes.
- InteractionActor: position/facing vectors; stamina/cooldown seconds; inventory/home; ownerId authorization; money; lastTradeId replay protection; hotbar IDs; busy/uiCapturesInput gating; nextActionId monotonic; activeActionId in-flight; lastImpactActionId exactly-once guard.
- InteractionAction: id; targetId/kind; selectedItem is hotbar slot index; item and targetItem frozen IDs; operation; crop; targetRevision; storageOwner/toStorage destination snapshot; cropWasPlanted; impactConsumed; phase/result; recoveryRemaining seconds. Transient reservation; cancel before replacing world.
- CropDefinition: CropId, seed ItemId, produce ItemId, growthSeconds, waterSeconds. CropState derived, do not save duplicated if derivable.
- ItemDefinition: ItemId, key string; maxStack; tool flag. ItemStack item ID/quantity. Inventory m_SlotCount count active slots; m_Slots fixed backing array 48.
- HomeStorage enabled/ownerId/origin/size/items: region is half-open in world units; items is separate Inventory.
- FarmSave position world units, money integer, selectedSlot 0..3, seed ItemId, bag, home, targets, portals. No GPU pointers, atlas coords, renderer objects.
- SavedPortal id must match portal definition; open state saved, progress is reconstructed visual interpolation.
- SaveResult message UI diagnostic, optional state loaded payload, success flag.

### Tạm hay cấu hình?

Sửa lâu dài ở constants/config/CSV/manifest, stable IDs, clip rows, function owners. Không nên đưa số tạm của thuật toán ra setting nếu chưa có yêu cầu thiết kế. Ví dụ local distance, iterator index, UV scratch, candidate vector trong CacheDecor chỉ phục vụ hàm; trước khi thay đổi phải đọc toàn bộ function và test boundary. Tài liệu không gọi local tạm là “biến chỉnh game”.
