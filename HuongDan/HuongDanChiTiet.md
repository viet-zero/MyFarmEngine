# Hướng dẫn MyFarmEngine: tiến độ, mã nguồn, sửa lỗi và mở rộng

Cập nhật theo repo `D:\my_code\MyFarmEngine`, ngày 20/11/2026. Đây là bản hướng dẫn tổng quan nối vào các hướng dẫn chi tiết theo từng phase. Tên file/hàm được nêu theo source hiện có. Đã có backend cue cổng tối giản qua WinMM; phần 5 phân biệt rõ code hiện tại với các nâng cấp đề xuất.

## 1. Dự án đang ở đâu?

Đây là prototype game nông trại C++20, dùng CMake, GLFW, GLAD/OpenGL 3.3, GLM và pipeline ảnh/CSV riêng. Repo có source, test, executable build sẵn và nhiều tài liệu hướng dẫn. Mốc hoạt động mới nhất ghi trong `Docs/PROGRESS.md` là 10/11/2026: CozyV2, phân bố trang trí có seed, cổng/cửa dùng chung cho F và chuột, save v2 vẫn đọc save v1. Debug và Release mỗi cấu hình chạy 27/27 test ở lần xác minh đó. Đây là kết quả lịch sử đã ghi, chưa phải kiểm tra mới trong lần đọc repo này.

`TIEN_DO.txt` có phần đầu Phase F với ngày 03/11, cũ hơn `Docs/PROGRESS.md`; README cũng còn một số mô tả phase cũ. Khi cần tình trạng mới, ưu tiên mục đầu của `Docs/PROGRESS.md`, sau đó `Docs/PROJECT_HANDOVER.md`, rồi kiểm tra source/build thực tế. Không cộng các phase lịch sử thành phần trăm tiến độ.

Đã có: vòng đời ứng dụng và renderer OpenGL; world ba vùng và camera; input có buffer; fixed timestep; animation marker; collision; farming/inventory/trade; effect/event; SQL Server local save; cây/tán, Y-sort; garden control bằng chuột; Cozy art theo pipeline; cổng/cửa và save version.

Chưa hoàn chỉnh: chấp nhận artwork toàn game; ánh sáng/thời tiết/mùa gameplay; gesture nhân vật hoàn chỉnh; nội thất/chuyển scene vào nhà; item Apple riêng và một số tương tác; tối ưu theo benchmark toàn cảnh. **Âm thanh chưa có backend/call trong target game**. Online/chat/voice là kế hoạch, không phải tính năng đang chạy. Không có số FPS được xác nhận mới.

> Thư mục `.git` có trong repo; `git rev-parse --show-toplevel` nhận đúng root, `git rev-parse --is-bare-repository` trả false và `git branch --show-current` trả `feat/gameplay10-phase-f-depth-directional-harvest`. Tuy nhiên `git status --short` lỗi `fatal: this operation must be run in a work tree`, nên chưa thể xác nhận file thay đổi/clean state. Không commit hoặc reset dựa trên giả định trạng thái sạch.

## 2. Cách chạy/build và kiểm tra

Yêu cầu Windows, Visual Studio workload C++, CMake/Ninja; Python + Pillow khi pipeline Cozy cần stage ảnh. Mở PowerShell tại repo:

```powershell
.\Scripts\Build.ps1 -Phase phase-f -Configuration Debug
.\out\build\phase-f-debug\MyFarmEngine.exe
.\Scripts\Build.ps1 -Phase phase-f -Configuration Release
```

Build script thực tế là điểm khởi đầu tốt vì nó cấu hình preset, stage asset, build và chạy CTest theo cấu hình. Xem `HuongDan/BuildVaChay.md` trước khi thay cách build. Cần OpenGL desktop để chạy game/test pixel; một số test CPU có thể chạy không cần desktop. Log Release nằm trong `%LOCALAPPDATA%/MyFarmEngine/Logs`. Không nhấn J trong lúc thử nếu không muốn ghi slot SQL local cá nhân.

Khi thêm hoặc sửa tính năng: chạy test mục tiêu, sau đó toàn bộ test của Debug/Release theo script; mở game và kiểm tra trực quan nếu thay art/render/input; cuối cùng chạy `Scripts/CheckAssets.ps1` và đọc diff. Test 27/27 của lần trước không chứng minh thay đổi mới đúng. Không benchmark bằng FPS cảm nhận, VSync hoặc số draw call; ghi rõ loại đo và cấu hình nếu đo.

## 3. Bản đồ file thật và nơi nên sửa

### Khởi động và engine

- `Game/main.cpp`, `Game/RuntimeLog.*`: entry point, tham số dòng lệnh, exception/log. Release dùng GUI entry point; Debug có console.
- `Game/GameApp/Game.cpp`, `Game/GameApp/Game.h`, `Game/GameApp/GameConfig.h`: cấu hình game, cửa sổ và kết nối lớp game với engine. Kích thước mặc định ở GameConfig.
- `Engine/Core/Application.*`, `Engine/Core/Window.*`: khởi tạo/hủy cửa sổ/context và vòng lặp. `Engine/Core/Time.*`: đồng hồ/fixed step. `Engine/Core/IGame.h`: giao diện lifecycle.
- `Engine/Input/Input.*`: GLFW callback, trạng thái phím/chuột, edge press/release, focus. `Gameplay/Player/SceneInput.h`: buffer input của scene qua frame không có fixed tick; click không được phát lặp cho mỗi catch-up tick.
- `Engine/Core/Engine.h/.cpp` và `EntryPoint.h` có thể rỗng/không nằm trong target; sự tồn tại của file không có nghĩa runtime gọi file đó.

### Hình ảnh và animation

- `Engine/Graphics/Canvas2D.*`: primitive/sprite, instancing và batching. `Shader.*`, `Texture2D.*`: shader/OpenGL texture.
- `Engine/Resources/ImageData.*`, `AssetPath.*`: decode ảnh/path. `Gameplay/Assets/AssetManifest.*`: ID và metadata asset; `Gameplay/Graphics/AssetTextures.*`: nạp/cache texture; `VisualCatalog.*`: ánh xạ profile/state/hướng sang clip.
- `Engine/Animation/Animator.h/.cpp`: định nghĩa `AnimationClip`, marker, timeline và snapshot. `AnimationClip::IsValid(availableFrames)` kiểm frame range, FPS và marker; `Animator::Play(key,clip,availableFrames)` giữ timeline nếu clip y hệt clip hiện tại; `Update(deltaTime)` tiến thời gian và tạo `MarkerHits`; `Frame()` quy đổi elapsed/FPS thành frame atlas; `Finished()`, `Save()`, `Restore()`, `Reset()` hỗ trợ trạng thái. Các member quan trọng: `m_Key` ID clip, `m_Clip` bản clip đang chạy, `m_Elapsed` thời gian tích lũy (giây), `m_Paused`, `m_Ready`, `m_Started`, `m_Hits` marker vừa xảy ra. `Animator::Update` nhận delta hữu hạn dương; không gọi Play với restart mỗi frame.
- `Gameplay/Graphics/RenderOrder.h/.cpp`: `RenderKind`, `RenderEntry{kind,index,footY,sequence}`; `Begin(viewOrigin,viewSize)` reset queue; `Submit(...)` loại dữ liệu sai và vật ngoài viewport; `Sort()` sắp footY tăng, sequence giữ thứ tự ổn định khi bằng nhau; `Entries()` trả queue để renderer vẽ. `footY` là chân theo world Y tăng xuống dưới, không phải tâm sprite.
- `Gameplay/Graphics/SpriteGeometry.*`: alpha bounds/pivot/layout; `WorldArt.*`: terrain/art atlas/mask/scale. `Gameplay/Data/Assets.csv`, `VisualClips.csv`, `VisualCoverage.csv`, `VisualScale.csv`: dữ liệu runtime, nên sửa ID/metadata ở đây hoặc pipeline thay vì hard-code đường dẫn trong renderer.

### Gameplay và world

- `Gameplay/World/DemoScene2D.*`: scene prototype đang nối input, mô phỏng, camera, entity, render/UI, animation, portals/save. Đây là điểm điều phối lớn; tránh thêm luật gameplay dồn hết vào đây.
- `Gameplay/World/WorldMap.*`: tile/zone/biên/nước/LOS/culling. `ForegroundTrees.*`, `Objects.csv`, `StaticColliders.csv`, `ForegroundTrees.csv`, `Portals.csv`: dữ liệu vật thể/tán/collider/portal. ID gameplay phải ổn định vì save/tương tác dùng ID.
- `Gameplay/World/WorldDistribution.*`: Poisson disk có seed để đặt decor; `World.*`, `Farm.*`, `Town.*`, `Forest.*`, `Beach.*`, `Mine.*`: world/zone. Kiểm tra `WorldDistribution` và handover trước khi thay spacing/keepout.
- `Gameplay/Systems/InteractionSystem.*`: kiểm tra quyền/range/facing/cooldown/stamina/capacity và transaction tương tác. `CollisionSystem.*`: move-and-slide; collider chân tách khỏi hình vẽ.
- `Gameplay/Crops/Crop.*`: định nghĩa và quy tắc crop. `Gameplay/Inventory/Inventory.*`, `HomeStorage.h`: stack/capacity/kho có owner. `Gameplay/Systems/Trade.*`: mua/bán/chuyển đồ; giữ thao tác all-or-nothing và request ID chống lặp.
- `Gameplay/Events/*`, `Engine/Event/EventBus.*`, `Gameplay/Effects/EffectPool.*`: gameplay phát event; FX đọc event. Không để renderer tự quyết định có trừ stock, HP hay inventory.
- `Gameplay/Save/Save.*`: encode/validate và ODBC SQL Server; kiểm tra contract `Docs/TASKS/P4-002.md` và `Docs/PROGRESS.md` trước migration. Dữ liệu transient (ví dụ mode review) không tự động là dữ liệu save.
- `Gameplay/States/GameplayState.*`, `Gameplay/Player/*`, `Gameplay/Graphics/HudText.h`: nối state/input và HUD.

### Dữ liệu, asset và scripts

- `Assets/Original/`: nguồn được giữ nguyên; không ghi đè. `Assets/Workspace/`: bản làm việc. `Assets/Export/`: asset runtime đã duyệt/stage. AssetLibrary_Review là kho review lớn, không phải mọi file đều được game nạp.
- `Gameplay/Data/*.csv`: world/collision/animation/asset. Giữ header, ID và đơn vị; CSV sai thường khiến loader fallback hoặc bỏ cả nhóm dữ liệu, xem log.
- `Scripts/Build.ps1`: build/test chính. `PrepareAssets.ps1`, `CheckAssets.ps1`: chuẩn bị/kiểm nguồn và hash. `StageCozyAssets.py`, `StageV4Assets.py`: đóng gói atlas từ bộ nguồn tương ứng; không sửa source khi tạo atlas. `GenerateProjectIndex.py` tái tạo `Docs/FILE_INDEX.csv`.
- `Docs/FILE_INDEX.csv` là danh mục chi tiết 2,700+ dòng cho cả file rỗng/vendor/asset. Dùng nó để tìm *mọi đường dẫn*, nhưng sửa code theo các nhóm runtime ở trên. Source trong `ThirdParty/` là vendor, không sửa nếu chưa có lý do upstream rõ ràng.

## 4. Thời gian, thứ tự cập nhật và dữ liệu

Luồng khái quát: platform/input → buffer input → fixed simulation tick → interaction/model mutation → events → animator/effect → camera/culling/render queue → canvas/OpenGL → UI/present. Input edge được buffer để không mất khi frame không tạo fixed tick và không bị chạy lại nhiều lần do catch-up. UI/focus sở hữu input trước gameplay.

World logic dùng world units. Ảnh có pixel dimensions riêng; mapping pixel sang world phụ thuộc scale và metadata, không tự nhân tọa độ bằng mắt. `position` thường đặt ở root/foot; collider dùng nửa kích thước chân; bounds sprite dùng để vẽ/cull. Đừng dùng kích thước sprite làm collider nếu không đổi gameplay contract.

Animation marker như `IMPACT` là thời điểm áp dụng một action đã bắt đầu. Transaction cần chụp mục tiêu/loại hành động/quyền trước khi animation chờ; lúc impact xác nhận rồi áp dụng đúng một lần. Marker chỉ cho feedback đồng bộ, không được biến thành nguồn vô hạn gọi gameplay mỗi frame.

Render queue phải cull trước khi sort. Sort theo `footY`, tie-break bằng sequence ổn định. Nền vẽ trước queue; UI sau queue. Alpha blending có nghĩa batching không được đổi thứ tự khiến sprite trong suốt che sai.

## 5. Âm thanh hiện có và cách mở rộng

Đã tích hợp cue mở/đóng cổng tối giản. Đây là nền ban đầu để kiểm tra luồng phát; chưa phải audio system hoàn chỉnh (chưa có bus âm lượng, music, ambience, spatial audio, mixer, thiết bị cấu hình hoặc tùy chọn mute).

### File, hàm và luồng gọi

- `Engine/Audio/AudioFeedback.h`: khai báo `MyEngine::PlayPortalSound(bool opening)`. `opening=true` chọn cue mở, `false` chọn cue đóng. Đây là API presentation một lần; gameplay chỉ gọi sau khi hành động thành công.
- `Engine/Audio/AudioFeedback.cpp`: `PlayPortalSound` nối ID hành động vào asset path và backend. Windows dùng `AssetRoot()/Audio/portal_open.wav` hoặc `portal_close.wav`; `PlaySoundW(..., SND_FILENAME | SND_ASYNC | SND_NODEFAULT)` phát không chặn simulation và không phát beep hệ thống nếu file thiếu. Nền tảng không phải Windows hiện chạy nhánh im lặng. Hàm không trả lỗi, nên muốn quan sát file thiếu cần thêm log/return status.
- `Gameplay/World/DemoScene2D.cpp`, `DemoScene2D::HandlePortal`: sau `SetPortalOpen(...)` trả `true`, đặt cooldown, gọi `PlayPortalSound(open)`, rồi đặt thông báo `DA MO`/`DA DONG`. Những nhánh `DANG BAN`, `CHO MOT CHUT`, `KHONG CO QUYEN`, `DUONG BI CHAN`, `LOI DANG CO VAT` return trước đó nên không có âm báo thành công giả.
- `Assets/Audio/portal_open.wav` và `portal_close.wav`: WAV mono PCM 16-bit/22.05 kHz ngắn, cue tổng hợp tạm thời để hoạt động ngay; thay file bằng asset có cùng tên để đổi âm mà không sửa code. Giữ tên/định dạng này nếu dùng backend hiện tại.
- `CMakeLists.txt`: thêm `AudioFeedback.cpp` vào executable, link `winmm` trên Windows, copy `Assets/Audio` cạnh executable vào `Assets/Audio`. Nếu thêm thư mục con, lệnh `copy_directory` đã copy toàn cây.

Luồng cụ thể: người chơi bấm F hoặc click → `HandlePortal` tìm cổng hợp lệ → kiểm tra action/busy, cooldown, quyền, LOS → yêu cầu `WorldMap::SetPortalOpen` đổi trạng thái và kiểm tra actor khi đóng → nếu thất bại thì hiện lỗi, không play → nếu thành công thì cập nhật cooldown, phát đúng một cue, cập nhật UI. Không gọi play trong `TickPortals`/render vì các hàm đó chạy lặp theo frame.

### Đổi âm hoặc thêm cue mới ngay bây giờ

1. Thay WAV hiện tại tại đúng đường dẫn/tên file; file phải là WAV PCM mà Windows `PlaySoundW` hỗ trợ. Giữ file mono/PCM hiện tại là lựa chọn tương thích đơn giản.
2. Nếu thêm cue ID, định nghĩa hàm/API có tên rõ trong `AudioFeedback.h`, nối ID → tên file trong `AudioFeedback.cpp`, đặt asset dưới `Assets/Audio`, và thêm call tại nhánh gameplay xác nhận thành công (không đặt trong nhánh render).
3. Ví dụ âm thu hoạch: đặt call sau khi transaction `InteractionSystem` trả kết quả thành công ở nơi xử lý `ActionPhase::Impact`; không play lúc chỉ bắt đầu vung cuốc. Ví dụ bước chân: phát từ animation footstep marker khi marker vượt qua một lần trong simulation; không kiểm tra “đang đi” mỗi frame.
4. File không tồn tại hiện im lặng. Khi chuyển từ placeholder sang nội dung sản phẩm, nâng API thành `bool/AudioResult Play...`, kiểm tra file/backend lúc khởi tạo, log ID + path một lần, có volume/mute và voice policy. Không log mỗi frame.
5. `PlaySoundW` là backend đơn giản, không cung cấp mixer/bus, voice handle, spatialization hay volume độc lập. Nếu cần nhiều âm đồng thời, cross-platform/audio-device support, streaming nhạc hoặc mix volume, tạo `AudioSystem` sở hữu backend (ví dụ miniaudio/OpenAL sau khi kiểm license/build), asset catalog ID ổn định, cache clip và voice handles; đổi các call site gameplay sang event/API đó. Không đưa audio vào `Canvas2D` hoặc renderer.

### Hướng nâng cấp có thể làm theo thứ tự

- Mốc A — hoàn tất cue: footstep theo marker và công cụ/thu hoạch theo transaction; thêm UI mute/volume SFX; xác minh package và chạy không có audio device.
- Mốc B — hệ thống thật: backend đa nền tảng, `AudioBus` Master/Music/SFX/Ambience/UI, `AudioClip`, `VoiceHandle`, giới hạn voice, ưu tiên/cooldown, config có giá trị mặc định.
- Mốc C — trải nghiệm: ambience theo zone/thời tiết, nhạc theo trạng thái, âm thanh theo bề mặt, listener camera/player, attenuation/pan; sau đó mới cân nhắc occlusion.
- Mỗi asset mới cần ID ổn định, file nguồn/license/provenance, thông số loop/volume, và đường dẫn được đóng gói. Không lưu absolute path trong save game.

## 6. Thêm hoạt họa/nhân vật mới

1. Chốt brief: nhân vật, state, hướng cần vẽ, frame/canvas, scale world, root/pivot, license và hướng mirror hợp lệ.
2. Tạo ảnh trong Workspace/source riêng, không lấy ảnh chụp game làm sprite. Giữ root chân ổn định qua frame và outfit layer cùng canvas.
3. Đăng ký asset ID + frame metadata trong `Gameplay/Data/Assets.csv`; clip trong `VisualClips.csv` hoặc VisualCatalog source tương ứng; coverage trong `VisualCoverage.csv`. Kiểm `AssetManifest`/catalog validation trước khi runtime dùng.
4. Mỗi clip cần `first_frame`, `frame_count`, `fps`, `loop`, `flip_x`; đảm bảo `first_frame >= 0`, frame_count dương, hết clip không vượt `total_frames`, FPS dương hữu hạn. Hướng thiếu phải có quy tắc fallback rõ, không giả định có đủ tám hướng.
5. Chọn clip bằng `VisualCatalog`, giữ một `Animator` riêng cho từng entity. Chỉ restart khi action mới; pose chuyển theo vận tốc/state/hướng. Đặt marker `IMPACT`, `COMPLETE` hoặc footstep theo thời điểm hình.
6. Build/stage, chạy `gameplay.visuals`/asset validation và mở game ở zoom gần/xa, đi đổi hướng, pause/unfocus, đổi state, lặp action. Kiểm chân không trượt, pivot không nhảy, UV/alpha không viền.
7. Nếu action thay đổi đồ vật, interaction transaction vẫn kiểm quyền, stamina, capacity, target revision; marker chỉ quyết định thời điểm apply. Test action bị hủy/mục tiêu đổi/mất focus/catch-up để không nhân đôi kết quả.

## 7. Sửa lỗi theo quy trình

- Game không mở: đọc RuntimeLog trước; xác nhận OpenGL 3.3, DLL/working directory và asset runtime cạnh EXE; chạy `--smoke-test` nếu bản build hỗ trợ.
- Hình trắng/mất: kiểm asset ID → CSV/manifest → path được stage → log fallback → texture/shader. Không đổi Original.
- Nhân vật vẽ sai trước/sau: kiểm foot root, `RenderOrder::Submit` footY, sequence và loại entry; không chỉ sửa z-order ngẫu nhiên.
- Đi xuyên/khựng ở vật: kiểm footprint collider trong Objects/StaticColliders, world coordinate, substep và `CollisionSystem`; hình tán không phải collider thân.
- Animation khởi động lại liên tục: kiểm callsite `Animator::Play`, giữ clip key/profile/state/facing ổn định; chỉ retrigger theo input mới.
- Action/thu hoạch chạy hai lần: kiểm edge input, request/action ID, marker IMPACT, pending transaction và event consumer; cần exactly-once.
- Click tác động nhầm world: kiểm DPI pixel conversion, camera đã render, buffer pointer, input focus ownership và UI hit test.
- Save cũ không đọc: không xóa DB; kiểm version, validation và tương thích migration. Save v2 hiện được ghi là đọc v1; thử trên slot test/DB backup, không phải slot người chơi.
- Cozy asset không lên: kiểm script staging tương ứng, Python/Pillow nếu yêu cầu, asset role/region, path export. Không commit cả thư viện Review lớn.
- Test fail: giữ log đầy đủ, tìm test CTest liên quan, sửa nguyên nhân rồi chạy lại Debug/Release. Không tắt `/W4 /WX` hay bỏ test để biến lỗi thành xanh.

Trước mỗi thay đổi, lưu bản diff/backup và xác nhận đúng repo. Git metadata/branch hiện có, nhưng status lỗi như ghi ở phần đầu; trước khi commit cần khắc phục và xác nhận working tree. Không có commit mới được tạo trong lần rà soát này.

## 8. Bản đồ tài liệu theo nhu cầu

Danh mục mọi 159 file C++ (đường dẫn từng file), API chính, file rỗng/scaffold, test và field/biến có đơn vị: [TraCuuTungFile.md](TraCuuTungFile.md). Dùng sổ này để tra đường dẫn; dùng các phần dưới đây để hiểu luồng hoạt động.

- Bắt đầu/chạy/test: `HuongDan/BuildVaChay.md`, `README.md`.
- Kiến trúc và điểm bàn giao: `Docs/ARCHITECTURE.md`, `Docs/PROJECT_HANDOVER.md`.
- Mốc mới, giới hạn: đầu `Docs/PROGRESS.md`.
- File/function/parameter Phase F: `HuongDan/RenderOrderAnimationInteraction.md`.
- Collision và hình: `HuongDan/CollisionVaDoHoa.md`.
- World/chunk: `HuongDan/WorldMap.md`, `Docs/PhaseC/HUONG_DAN_WORLD_MAP.md`.
- Input/interaction/effect: `HuongDan/Interaction.md`, `HuongDan/BuildVaChay.md`.
- Asset/animation validation: `Docs/ASSET_ANIMATION_VALIDATION.md`, `Docs/ANIMATION_SPEC.md`, `Docs/PhaseA/README.md`, `Docs/PhaseB/README.md`.
- Y-sort/collider alignment/visual algorithm: `Docs/COLLISION_VISUAL_ALIGNMENT.md`, `Docs/WORLD_VISUAL_ALGORITHMS.md`.
- Farming, inventory, storage, SQL: `Docs/FARMING_HOME_STORAGE.md`, `Docs/TYPED_INVENTORY.md`, `Docs/TASKS/P4-002.md`.
- File list đầy đủ: `Docs/FILE_INDEX.csv`; file này bao gồm file rỗng và thư viện bên thứ ba, không biểu thị mức độ dùng trong runtime.
- Online/chat/voice kế hoạch: `Docs/KeHoachOnline.md`; không phải hệ thống đã chạy.

## 9. Thứ tự nâng cấp đề xuất

1. Chốt handover và đồng bộ tài liệu tiến độ (README/TIEN_DO/PROGRESS) theo một nguồn mốc mới.
2. Hoàn thiện gesture/action frames và nối audio cho footstep/công cụ; cue cổng đã có backend WinMM tối giản. Chỉ thêm backend/dependency lớn khi yêu cầu mixer, đa nền tảng hoặc music/ambience đã rõ.
3. Hoàn thiện nội thất và chuyển scene; lưu version/migration và phục hồi lỗi.
4. Duyệt art/biome/mùa, alpha edge, đường/rào và collision visual alignment.
5. Đo profiling trên cấu hình đã ghi; mới quyết định tối ưu/worker/chunk streaming.
6. Sau offline vertical slice ổn định mới đánh giá multiplayer server-authoritative, chat và thoại.

Đây là thứ tự đề xuất theo phụ thuộc, không phải lịch cam kết. Mọi dòng “DONE” mới cần đường dẫn, commit hoặc kết quả build/test/quan sát cụ thể.
# Sổ tay thực hành tự sửa MyFarmEngine — phần bổ sung

Rà source và cập nhật tích hợp ngày 20/11/2026. Phần này là bổ sung chi tiết vào hướng dẫn tổng quan trước đó; mốc test dưới đây là ghi nhận lịch sử ngày 10/11, chưa chạy lại hôm nay.

## Tiến độ đúng và giới hạn

Docs/PROGRESS.md có mốc code cue cổng ngày 20/11/2026; kết quả Debug/Release 27/27 là lịch sử xác minh ngày 10/11, chưa chạy lại. TIEN_DO.txt đầu file cũ hơn (Phase F, 03/11), README còn mô tả phase lịch sử. Ưu tiên PROGRESS, PROJECT_HANDOVER, ARCHITECTURE, rồi source hiện tại. Repo branch là `feat/gameplay10-phase-f-depth-directional-harvest`; status hiện có các file âm thanh/tài liệu mới và các file review asset tồn tại sẵn, chưa tạo commit.

Đã có: GLFW/OpenGL renderer, camera/world 3 vùng, fixed 60 Hz, animation marker, collision, crops/inventory/trade, events/effects, SQL Server local save, asset pipeline, portals/doors, hai cue cổng qua WinMM trên Windows. Partial/chưa có: artwork acceptance, action/gesture hoàn thiện, interior, gameplay weather/seasons/full lighting, benchmark, audio mixer/volume/music/ambience và backend đa nền tảng. Multiplayer/chat/voice mới là kế hoạch.

Không thể cam kết một file văn bản thay thế source, hàng trăm file và asset để dựng lại bản y hệt. Hướng dẫn có hiệu lực cùng repo, toolchain, asset. Docs/FILE_INDEX.csv (2747 dòng) liệt kê cả vendor/file rỗng; không chứng minh file được build. Scaffold phải xác minh trong CMakeLists, callsite và test.

## Truy dấu mục tiêu đến source

PowerShell tại repo:
- rg -n "TênHàm|TênID|TênBiến" Engine Game Gameplay Tests Docs HuongDan
- rg -n "TênHàm\(" Engine Game Gameplay Tests để xem caller
- Get-Content Gameplay\Systems\InteractionSystem.cpp
- rg -n "FixedUpdate|CaptureInput|Render\(" Gameplay\World\DemoScene2D.h Gameplay\World\DemoScene2D.cpp

Đọc theo chuỗi header contract → cpp logic → caller → CSV/data → test → guide. State mới cần kiểm Reset, Snapshot, CaptureSave/RestoreSave, EncodeSave/DecodeSave nếu persist.

## Build và chạy

PowerShell tại D:\my_code\MyFarmEngine:
.\Scripts\Build.ps1 -Phase phase-f -Configuration Debug
.\out\build\phase-f-debug\MyFarmEngine.exe
.\Scripts\Build.ps1 -Phase phase-f -Configuration Release
.\Scripts\Build.ps1 -Phase phase-f -Configuration Debug -SkipGraphicsTests
.\out\build\phase-f-debug\MyFarmEngine.exe --smoke-test

Build.ps1 tìm Visual Studio C++, CMake/Ninja; prepare/stage asset rồi configure/build/CTest. Cần OpenGL 3.3 desktop cho đồ họa; SQL Express + ODBC18 cho save. Smoke 5 frame không chứng minh gameplay. Không nhấn J nếu không muốn ghi slot 1 thật.

## Luồng từ main đến frame

1. Game/main.cpp::Run tạo RuntimeLog, parse cờ sang GameConfig/SceneOptions, tạo Game và Application. Cờ: --smoke-test, --no-vsync, --demo, --npc-ai, --pet-follow, --debug-overlay.
2. Application::Initialize khởi tạo Window → Input → Renderer → IGame.
3. Run poll event; minimize/unfocus pause, không nhảy simulation.
4. AdvanceFrame process input, gọi FixedStepClock, Update từng tick 1/60, sau đó DrawFrame.
5. DrawFrame resize framebuffer, BeginFrame → Game.Render(alpha) → EndFrame → swap.
6. Game chuyển sang GameplayState; state mode 3 mới cập nhật DemoScene2D; preview chiếm input.
7. DemoScene2D.FixedUpdate thay model; Render chỉ đọc model và submit Canvas/OpenGL.
8. Shutdown hủy game/GL resource trước khi window context mất.

Time::GetFrameDeltaTime là elapsed raw; GetDeltaTime clamp .1. FixedStepClock StepSeconds=1/60, MaxFrameSeconds=.25, MaxSteps=6, Alpha dùng interpolation. Chỉnh tick phải xem FixedStepTests, GameplayFixedRateTests, pause/focus và crop/action timing.

## Hàm/member quan trọng: engine và state

Application (Engine/Core/Application.*):
- Initialize(width,height,title,vsync): init subsystem, cleanup khi fail.
- Run(maxFrames=0): main loop; 0 chạy tới close.
- AdvanceFrame(seconds,suspended): dispatcher runtime/test, ngăn reentry.
- Refresh: repaint modal resize, không update; reset clock để kéo cửa sổ không tạo jump.
- DrawFrame: resize viewport rồi render/present.
- Shutdown: gỡ callback, game, input, renderer, window.
- m_Game reference không owning; m_Window/m_Renderer lifecycle; m_GameStarted/m_Initialized/m_Running flags; m_InFrame chống callback lồng; m_WasSuspended bỏ dt sau resume; m_FixedClock accumulator; m_ViewWidth/Height cache.

Input (Engine/Input/Input.*): Initialize cài GLFW callbacks; IsKeyPressed đọc held; ConsumeKeyPress/MousePress lấy edge một lần; ClearPresses khi focus mất. s_Window cửa sổ active; keyPresses/mousePresses edge pending. Thêm key ở GameplayState/DemoScene, không nhét luật vào callback.

GameplayState: Enter nạp Canvas/assets/scene; ProcessInput điều F9-F12/gallery/ownership; Update chỉ mode 3; Render route world/preview; Exit shutdown. m_Mode 0 landscape, 1 library, 2 history, 3 gameplay; m_Selected preview index; m_Ready; m_Demo; m_Assets/m_Canvas. Thêm mode thì sửa pause/input/update/render/title và test.

Camera2D: Resize framebuffer; SetWorldSize/Position/Zoom gọi Constrain; Follow easing 1-exp(-8*dt); ViewSize chuẩn chiều cao 720/zoom; WorldToScreen/ScreenToWorld cặp nghịch đảo; world Y tăng xuống. Members m_Width/Height framebuffer; m_Zoom clamp .5–2.5 nhưng minimum có thể tăng theo world; m_Position center; m_WorldSize. Đổi camera kiểm CameraTests, DPI picking, resize, map edge. Canvas2D: Begin/BeginWorld; Image/Sprite/SpriteEllipse/Ellipse/Cover/Rectangle; End flush batch. BatchCapacity=1024; DrawCalls không phải FPS; mask ellipse phải reset.

## DemoScene2D — API và member state

Public API: SetOptions; UpdateSimulation(dt,input) dùng chung test/runtime; Snapshot (test inspection, không phải save); Bag/Storage/HotbarAlpha/SelectedItem; TargetState(id); Initialize(assets,dataRoot); CaptureInput; FixedUpdate; SynchronizePresentation; SetViewport; Presentation(alpha); Render(canvas,w,h,alpha); Shutdown; Reset; PortalState; CaptureSave; RestoreSave.

Private helpers: FocusedTile (target trước mặt); PointerTile (mouse world→tile); FocusedPortal; HandlePortal; IndexTargetTiles; CacheTerrainArt/CacheDecor; DrawWorldObject/DrawFencePanel/DrawStaticObject; CurrentPresentation/Presentation interpolation; CancelInteraction; SpriteFor (asset/frame/pivot/UV); ActorSprite; DrawActor/DrawDog/DrawCrop.

Member map:
- m_Camera hiển thị; m_PickCamera/m_HavePickCamera dùng camera đã render để click đúng zoom/DPI.
- m_Scale chỉ scale hình, không collider; m_GardenControl/m_HoverWorld mode và pointer transient.
- m_Input buffer input; m_Previous presentation snapshot/interpolation.
- m_World collision/zones; m_WorldArt/m_TerrainArt atlas/cache; m_ArtSeason chỉ review palette; m_Trees canopy; m_RenderOrder; m_FencePanels; m_DecorChunks 24 chunks.
- m_Actor position/facing/stamina/cooldown/bag/home/money/hotbar/action IDs; m_Targets gameplay state; m_TargetTiles index phải rebuild khi đổi vị trí.
- m_Action reservation animation transaction; m_Events outbox; m_Effects presentation; m_LastAction/m_FeedbackTime UI.
- m_Hotbar; m_StorageOpen/Row/Result; m_MarketOpen/Row/TradeResult quản lý UI input.
- m_SaveJob future; m_Loading; m_SaveMessage/Time async SQL, không block render.
- m_Assets pointer mượn; m_Map/m_Items/m_DogTexture/m_CropTexture/m_Characters và m_Local* resources; scene không delete pointer của manager.
- m_Visuals catalog; m_PlayerAnimation/m_NpcAnimation/m_DogAnimation/m_CropAnimation clocks riêng.
- m_Player/m_Dog/m_Npc simulation position; m_Facing/m_NpcFacing; m_PlayerState/m_Moving; m_Character/m_SelectedItem; m_FruitHarvested; m_GameAge; m_Options; m_Ready.
Thêm field phải kiểm Initialize, Reset, Snapshot, CaptureSave/RestoreSave, render/caller/test. Không sửa m_Player một chỗ mà quên interpolation, collision, camera, action.

## InteractionSystem — F đến mutation đúng một lần

InteractionTarget: id stable, kind Object/Crop/Pickup/FruitTree, position, health, active, planted/ready, age/moisture, stock/maxStock/regrowSeconds, item/crop/tilled, revision. State() suy từ flags/age. Revision tăng khi crop thay đổi để action cũ bị từ chối.
InteractionActor: position/facing, stamina/cooldown, inventory/home, ownerId, money/lastTradeId, hotbar[4], busy/uiCapturesInput, nextActionId/activeActionId/lastImpactActionId.
InteractionAction snapshot: id/targetId/kind/slot/item/targetItem/operation/crop/revision/storage owner/cropWasPlanted, phase/result/recoveryRemaining/impactConsumed. Không sửa snapshot giữa Start và Impact.

Flow: Nearest → Check → Start (reserve, chưa trừ đồ) → marker IMPACT → Impact kiểm ID/revision/tool/owner/LOS/one-shot → Apply mutate + event → Complete/TickAction recovery .15s → release busy. Cancel trước impact không mutate; UseGarden chia sẻ luật nhưng bỏ range/facing cho garden owner flow.
- Constants: Range=100, CooldownSeconds=.35, StaminaCost=2; regen/cap 20 trong Tick; front cone dot threshold .5.
- Nearest: finite active target nearest trong range/phía trước.
- CheckOwned: UI/busy, target, finite, garden ownership, range/facing, cooldown/stamina/tool/seed/crop readiness/capacity.
- Operation suy Hit/Plant/Water/Harvest/Pickup/FruitHarvest.
- ToStorage cần đúng owner và cả actor+harvest trong vườn.
- Start gán action ID/busy; Activate Start→Active; Impact exactly once; Apply transaction; Complete chỉ sau impact; TickAction recovery/release; Cancel; Tick hồi timer, crop chỉ lớn khi ẩm và fruit regrow.
Result TooFar/WrongFacing/Busy/Cooldown/NoStamina/WrongTool/NoSeeds/NotReady/InventoryFull/StorageFull/Blocked/TargetChanged/NoAnimation xác định nhánh cần xem. Result mới cần UI text + test.

## World/collision/portal/render

WorldMap constants: tile64, chunk16 tile, width96,height64 → 6144×4096; TownEndX32,FarmEndX64; hồ center(81,19), radius(15,10) tính theo tile. Đổi dimension rà mảng y*Width+x, CSV bounds, spawn, terrain art, chunk, camera, save, tests.

WorldMap API: LoadObjects/LoadStaticColliders/LoadPortals (parse tạm rồi swap nếu hợp lệ); TryCell; CanMoveTo/CanOccupy; HasLineOfSight; VisibleTiles/VisibleChunks/ChunkAt; ZoneAt/Spawn; SetPortalOpen/ResetPortals/TickPortals; SetObjectActive; Intersects.
- Objects.csv header gameplay_id,visual_id,x,y,width,height,blocked. Logic/save ID khác art ID.
- StaticColliders.csv id,x,y,width,height.
- Portals.csv id,collider_id,x,y,width,height,owner,door,pick_rise. Phải nằm trong collider; ID được save.
- ForegroundTrees.csv canopy/footY/interaction point/stock, xem Phase F guide cho cột.

CanOccupy center + collider half-size; kiểm tile/object/static/portal. CollisionSystem::MoveAndSlide normalize vector, clamp dt .1/speed 2000, substep ≤8, try X then Y để slide. Speed chỉnh ở DemoScene callsite, hitbox ở ColliderComponent/callsite/CSV. Không scale collider để sửa sprite. LOS bước ray 8 units. Test WorldMap/Collision/ForegroundTree và thử đi sát vật với F9.
Portal close reject actor overlap; progress 4x dt clamp .1, passable khi gần .999; test occupancy/corridor.
RenderOrder Begin clear; Submit validate/cull; Sort footY ↑ rồi sequence; Entries vẽ. Kinds Crop/Pickup/Actor/Animal/TreeCanopy/WorldObject/StaticObject/FencePanel. Background trước, UI sau; alpha order không được batch reorder. SpriteEllipse canopy chỉ xấp xỉ; chính xác cần alpha mask/foreground layer.
WorldDistribution::PoissonDiskPoints(extent,radius,seed), VisualHash deterministic. CacheDecor 24 chunk và keepout roads/water/collider/plants/portal. Decor không sửa layout gameplay.

## Farming/inventory/shop/save

CropId None/Turnip/Carrot/Potato. CropDefinition {id,seed,produce,growthSeconds,waterSeconds}; hiện growth 5/8/12 giây, nước 6 giây. FindCrop/CropFromSeed lookup chuẩn. Tuổi là simulation time; crop chỉ lớn lúc có moisture.
ItemId save-stable: 1001 turnip seed,1002 turnip,1003 apple,1004 cake,1005 wood,1006 carrot seed,1007 carrot,1008 potato seed,1009 potato,2001 watering can,2002 axe. ItemDefinition key/maxStack/tool; sửa ID có thể phá save.
Inventory MaxSlots48, DefaultSlots12; Starter có can/axe/3 turnip seeds. UsedSlots/Count/TotalCount/ResourceCount; CanAdd/CanRemove không mutate; TryAdd/Remove atomic. Item mới cần enum+definition+save+market+icon+tests.
HomeStorage::PlayerGarden owner1, origin(1400,640), size(2440,1664), capacity48. Rect biên phải/dưới exclusive; Receives yêu cầu actor+harvest cùng vùng, owner đúng.
Trade.h market: turnip 3/6, carrot5/10, potato7/14, apple sell4; request ID chống replay; mua/bán atomic và overflow checked. TransferProduce chỉ trong home.

FarmSave gồm pos/money/slot/seed/bag/home/targets/portals. Encode version1 khi không portal, version2 khi có; Decode v1/v2; max payload32768, targets512; finite, ID unique, crop/item/state consistency. SaveManager ODBC SQL Server: MyFarmEngineLocal, slot1 user, slot2 test; previous_payload backup. Scene chạy worker từ immutable snapshot, load pause rồi apply safe point. Không thử slot1.
Thêm save field: FarmSave → CaptureSave/RestoreSave → Encode/Decode version mới → default/migrate phiên bản cũ → validate size/range/ID → SaveTests roundtrip/v1/v2/corrupt/oversize → SQL test slot.

## Animation/assets — thay sprite từ đầu

AssetRecord: id/kind/source/exportPath/status, columns/rows/frame size, anchorX/Y, hasAlpha, firstFrame/frameCount, margin/spacing. AssetManifest::Load; Find; Validate; ResolveInside path containment; FrameUv.
VisualClips.csv: profile,kind,state,direction,asset_id,first_frame,frame_count,fps,loop,total_frames,flip_x; schema events mở rộng marker. Current enum directions Any/Down/Left/Right/Up; không có diagonal dù ảnh có thể tám hướng.
VisualCatalog::Load parse và validate; Find exact→Any; AssetIds preload; ValidateAgainst kiểm coverage/kind/grid/clip window/pivot/layer. Coverage header schema_version,profile,kind,state,directions,pivot_policy,layer_policy. AnimationClip::IsValid bounds/FPS/marker; Duration=count/fps. Animator::Play identical clip không reset; Update(dt) tiến và trả MarkerHits; Frame=floor(elapsed*fps) clamp; Finished non-loop; Save/Restore là RAM timeline. MarkerHits span sống tới update/play/reset kế tiếp. AnimationController::Select(restart=false) giữ timeline; true chỉ action mới. FacingFromVelocity giữ previous lúc đứng; ResolvePlayerState ưu tiên hurt/action; GrowthFrame tính stage.
SpriteGeometry::MeasureSpriteFrames lấy alpha bounds; PlaceSprite căn theo chân/height/flip/pivot; FitSprite cho box icon.

Thêm hoạt họa:
1) Art hợp pháp + license/hash vào Workspace, Original bất biến.
2) Giữ canvas/frame grid/pivot chân và scale nhất quán.
3) Thêm ID/metadata Gameplay/Data/Assets.csv.
4) Thêm clip rows VisualClips.csv + coverage; action non-loop có đúng một IMPACT nội duration và COMPLETE cuối.
5) Stage qua pipeline, không sửa atlas generated.
6) AssetAudit/CheckAssets + AssetTests/VisualCatalogTests/VisualAssetValidationTests/AnimatorTests/SpriteGeometryTests.
7) Mở game zoom gần/xa, kiểm alpha, UV, pivot, flip, transition, pause, marker.

## Bảng mục tiêu → đúng điểm sửa

- Cửa sổ/title/vsync: Game/GameApp/GameConfig.h → Game/main.cpp → Application.Initialize.
- Thêm phím: GameplayState.cpp (preview/toggles) hoặc DemoScene2D.cpp + SceneInput; test quick tap/focus/UI owner.
- Tốc độ đi/chạy: DemoScene2D.cpp gọi MoveAndSlide; speed units/s; collider riêng.
- Map/zone/spawn: WorldMap.h constants + WorldMap.cpp; cập nhật CSV/art/chunks/camera/tests.
- Terrain/water: WorldMap cell + WorldArt/atlas; CanOccupy/LOS khớp hình.
- Object/tree: Objects.csv + StaticColliders.csv + asset ID; gameplay_id != visual_id; canopy CSV tách thân.
- Portal: collider + Portals.csv + WorldPortals logic + Save v2; test close occupied.
- Tầm/facing/stamina/cooldown: InteractionSystem constants/Nearest/CheckOwned/Tick + UI feedback/test.
- Thêm crop: Crop enum/definitions + ItemId + VisualClips/Assets + Market + save decode/tests.
- Thêm item: Inventory enum/definitions + Save validation + icon/catalog + Trade.
- Bag/home capacity: Inventory constants; HomeStorage::PlayerGarden/Contains; save and edge tests.
- Giá shop: Trade.h Market.
- Animation: Assets.csv → VisualClips/VisualCoverage → Manifest/Catalog/Controller/Animator → scene renderer.
- HUD/click: DemoScene2D Render, SpriteGeometry, HudText, HotbarVisibility; UI hitbox owns input.
- Camera/time: Camera2D/FixedStepClock; test resize/DPI/pause/interpolation/edges.
- Save: FarmSave, Capture/Restore, Encode/Decode versioned, SQL test slot.
- Audio: chưa có implementation, xem thiết kế ở mục kế tiếp.
- FPS: không có benchmark baseline; đo CPU/GPU frame time, machine/resolution/scene/VSync; DrawCalls không phải FPS.
- Weather/DayNight/Quest/Fishing/Mining/Animal/Building: scaffold có thể rỗng; kiểm target/callsite/test trước khi triển khai.

## Âm thanh — thiết kế tương lai, KHÔNG phải API hiện tại

Architecture xác nhận chưa có dependency/backend/call. Đừng chỉ chép wav vào Assets. Chọn library/license/platform/threading rồi pin version, thêm CMake, package và license notice.
Đề xuất file Engine/Audio/AudioSystem.h/.cpp, AudioClip, VoiceHandle, AudioBus (Master/Music/Ambience/SFX/UI), AudioSettings; catalog stable sound_id/path/codec/bus/loop/volume/provenance. API tương lai: Initialize/Shutdown, Load/Preload, Play(id,params)->handle, Stop(handle), SetBusVolume, SetListener. AudioParams volume[0,1], pitch>0 finite, loop, bus, position, priority.
Phát event một lần khi InteractionSystem Impact thành công; bước chân từ animation marker; click từ UI edge. Không play mỗi frame theo state Walk. Không decode/I/O trong render; missing device/file log rồi tiếp tục im lặng. Chống lặp action ID, voice cap/cooldown, test no-device, file lỗi, init/shutdown, loop/stop, volume/mute, catch-up spam, package asset.
Lộ trình: click UI → hoe/pickup → footstep → ambience/music → spatial. Tất cả tên trên là proposal, chưa có function thật.

## Scaffold, tests và tự học

Animal/Building/Fishing/MIning/Quest/Crafting/Weather/DayNight headers có thể scaffold/rỗng. Engine/Core/Engine.* cũng chưa chắc target. Trước sửa: inspect .h/.cpp + file size + CMake target + rg callsite + test. Tên thư mục không phải bằng chứng.
Test map: time FixedStep/GameplayFixedRate/Time; camera Canvas SpriteGeometry; animation Asset/Animator/VisualCatalog/VisualAssetValidation; world WorldMap/Collision/RenderOrder/ForegroundTree; gameplay Interaction/ActionTransaction/Farming/Effect/GameplayRuntime; inventory/save Inventory/Save; launch WindowsLaunch. Tên CTest xem CMakeLists. Log LastTest.log trong out/build/<preset>/Testing/Temporary.

Workflow cho mỗi bug/feature:
1) viết input, kết quả đúng, reject/boundary; 2) rg tên và caller; 3) xác định owner của state; 4) sửa nhỏ, giữ stable ID/Original; 5) thêm regression success/fail/boundary/replay; 6) build Debug/Release; 7) visual/input thay đổi phải mở exe; 8) CheckAssets/hash/diff; 9) cập nhật PROGRESS với lệnh thật; 10) ghi rõ phần chưa chạy.
Không tắt /W4 /WX hay test để làm xanh. Repo có Git metadata/branch nhưng `git status` báo không nằm trong working tree; sửa tình trạng Git trước khi commit hoặc đánh giá diff.

## Docs theo việc

Build/control: HuongDan/BuildVaChay.md. Input/interaction: HuongDan/Interaction.md, Docs/ACTION_ANIMATION_EVENTS.md. Time/animation: Docs/FIXED_TIMESTEP.md, ANIMATION_SPEC.md, ASSET_ANIMATION_VALIDATION.md. Y-sort: HuongDan/RenderOrderAnimationInteraction.md. World: HuongDan/WorldMap.md + Docs/PhaseC. Collision: HuongDan/CollisionVaDoHoa.md + COLLISION_VISUAL_ALIGNMENT.md. Farm/inventory/save: FARMING_HOME_STORAGE.md, TYPED_INVENTORY.md, TASKS/P4-002.md. Art/scale/decor: CHARACTER_SCALE_STYLE_STANDARD.md, WORLD_ASSET_BIBLE.md, WORLD_VISUAL_ALGORITHMS.md. Status: PROGRESS.md, PROJECT_HANDOVER.md. Online: KeHoachOnline.md, chưa implement.

Hướng dẫn này bổ sung map mục tiêu→file, call sequence, member/API và quy trình để tự lần sửa. Nó không thay source/CMake/assets và không đánh dấu scaffold/audio là tính năng.




# Appendix — bản đồ target, API và biến cấu hình runtime

Đọc cùng HuongDanChiTiet.md. Đây là danh sách source C++ được đưa vào target theo CMakeLists.txt; file nằm cạnh source nhưng không có ở danh sách target chưa chắc được runtime gọi.

## 1. CMake target graph đã xác nhận

- glad: ThirdParty/glad/src/glad.c.
- MyFarmEngineCore: Engine/Animation/Animator.cpp; Engine/Core/Application.cpp, Window.cpp, Time.cpp; Engine/Graphics/Renderer.cpp, Texture2D.cpp, Canvas2D.cpp, Shader.cpp; Engine/Resources/AssetPath.cpp; Engine/Input/Input.cpp.
- MyFarmAssetData: Engine/Resources/ImageData.cpp, Gameplay/Assets/AssetManifest.cpp.
- MyFarmGameplayAnimation: Gameplay/Graphics/VisualCatalog.cpp.
- MyFarmRenderOrder: Gameplay/Graphics/RenderOrder.cpp.
- MyFarmWorld: WorldDistribution.cpp, WorldPortals.cpp, WorldMap.cpp, ForegroundTrees.cpp, CollisionSystem.cpp.
- MyFarmGameplayLogic: Save.cpp, Crop.cpp, Inventory.cpp, EventBus.cpp, EffectPool.cpp, InteractionSystem.cpp.
- MyFarmVisualAssets: WorldArt.cpp, AssetTextures.cpp, SpriteGeometry.cpp.
- MyFarmEngine executable: Game/main.cpp, RuntimeLog.cpp, Game.cpp, GameplayState.cpp, DemoScene2D.cpp; links above libraries. AssetAudit là executable tool.
- MyFarmRuntimeAssets post-build copy: Assets.csv, VisualClips.csv, Objects.csv, ForegroundTrees.csv, StaticColliders.csv, Portals.csv, VisualScale.csv cạnh EXE.
CMakeLists là nguồn chuẩn build graph; nếu đưa cpp mới vào folder mà không add vào target, class có thể compile trong test riêng nhưng không link vào game. Khi thêm source, nối include/dependency, target, runtime data deploy, tests và packaging.

## 2. Resource/render API và member dictionary

Renderer (Engine/Graphics/Renderer.*): Initialize tạo default frame state; Resize lưu kích thước; BeginFrame clear/setup; EndFrame hoàn tất; Shutdown giải phóng. m_Width/m_Height là viewport pixels. Đây không phải nơi vẽ luật game.

Shader: Load(vertexPath,fragmentPath) compile/link; Reset xóa program; Id trả OpenGL handle; m_Id=0 nghĩa chưa sẵn sàng. Shader.cpp helper Compile đọc log lỗi compile. Khi sửa GLSL, kiểm Assets/Shaders/canvas.vert/.frag được copy vào runtime và test Canvas.

Texture2D: Load(path) decode rồi Upload(ImageData); Reset/delete GL texture; Id/Width/Height. m_Id=0 invalid, m_Width/m_Height dimensions pixel. Không copy object vì noncopyable, quản ownership rõ. ImageData::DecodePng output bytes/format/dimensions; giải mã file không có nghĩa GPU upload thành công.

Canvas2D:
Initialize/Shutdown, Begin(screen), BeginWorld(camera), Cover, Image, Sprite(texture,rect,UV,tint), SpriteEllipse(mask ellipse), Ellipse, Rectangle, End. Submit thêm instance; Flush batch texture/mask/capacity; SetProjection matrix. Instance gồm rect/uv/tint; BatchCapacity 1024. m_Texture là texture hiện đang batch; m_Ellipse và shader uniform là mask mode; m_DrawCalls chỉ đếm lần draw. Texture đổi thì flush để giữ thứ tự. Đổi capacity phải đo memory/GPU/test, không tự tăng vô hạn.

AssetManifest:
Load(csv,assetsRoot) toàn catalog; Find(id) lookup; Validate(record) file/PNG/frame; ResolveInside(root,relative,directory,out) path safety; FrameUv(record,relativeFrame) atlas UV.
AssetRecord field: id logic stable; kind phải khớp consumer; source provenance; exportPath runtime tương đối; status acceptance gate; columns/rows; frameWidth/Height; anchorX/Y normalized pivot; hasAlpha; firstFrame/frameCount window; marginX/Y/spacingX/Y atlas geometry.
AssetValidation.valid, reason, path, image là kết quả kiểm thực tế. Đừng thay status thành ready để giấu lỗi file; parser/tool phải tạo trạng thái hợp lệ.

AssetTextures:
Initialize(assetsRoot) manifest/cache; Load(id) tạo/nạp texture một lần và trả pointer mượn; Loaded chỉ lookup; Record catalog; FrameBounds cache alpha metadata; CachedCount; Shutdown hủy owner resources. m_Textures sở hữu unique_ptr; m_ById là non-owning pointer; m_Warned chống spam log; m_Bounds alpha frame. Pointer chỉ còn sống đến Shutdown/reload.
SpriteGeometry:
MeasureSpriteFrames(image,record) ra bounds pixel; PlaceSprite(frame,feet,height,flipX,pivot?) placement full + visible; FitSprite fit trong box; HotbarLayout::ForViewport(width,height). SpriteFrameBounds.left/top/width/height visible alpha; frameWidth/frameHeight canvas; referenceHeight scale anchor. SpritePlacement.origin/size full quad và visibleOrigin/visibleSize. HumanHeight=132, PetHeight=72 baseline constants. Không dùng alpha bounds làm collider.
WorldArt:
CanonicalTerrainMask(mask) canonical autotile mask; ArtDirection(movement,previous); ArtAtlas.Load(base)/Reset/Find/Texture/Draw; m_Frames map ID→UV/bounds/pivot. VisualScale defaults human112 tree336 house420 gate80 fence64; Load(path) config. WorldArt.Load(root)/LoadCozy(root)/Reset; Ready/CozyReady status; Terrain(season), Sprites, Details/Ground/Props and Actor(direction,walking,frame). m_Terrain[4] season atlas; m_Sprites character/world sprites; CozyReady distinguishes Cozy assets from fallback. CSV VisualScale is preferred simple tuning surface.

## 3. Event, effect, UI helper API

EventBus::Publish(event) bounded, false on queue full; Take moves/copies pending list and clears; Events span read-only; Pending; Clear. GameEvent fields kind,targetId,position,amount,actionId. actionId allows downstream dedupe; event queue MaxPending=256.
EffectPool::Spawn validates finite/lifetime/capacity; Consume(events) translates gameplay events to visual effects; Update(dt) moves/expires and decays shake; Clear; Active read-only; Shake camera impulse. Effect fields kind,position,velocity,age,lifetime,value. Capacity128; no gameplay success may depend on FX capacity.
HotbarVisibility::Update(seconds,activity): activity resets visible timer 4s; otherwise finite positive dt decrements; Alpha clamps remaining/.6s. m_Remaining initial 4s. This is UI-only, not simulation.
GameConfig windowWidth1280/windowHeight720/title/vsync=true/SceneOptions. SceneOptions demoMode/npcAI/petFollow/debugOverlay false defaults; F10/F11/F12/F9 toggles optional demos. Never treat optional NPC patrol as production AI.
ColliderComponent.halfSize default (18,12), measured from actor foot center; half extents, not full width. Object CSV width/height are full extents.

## 4. Data schema quick reference

Gameplay/Data/Assets.csv fields:
id,kind,source,export_path,columns,rows,frame_width,frame_height,anchor_x,anchor_y,has_alpha,status,first_frame,frame_count,margin_x,margin_y,spacing_x,spacing_y.
VisualClips.csv:
profile,kind,state,direction,asset_id,first_frame,frame_count,fps,loop,total_frames,flip_x; optional events extension. events syntax is marker@seconds separated by |. Example concept: IMPACT@0.2|COMPLETE@0.5 (must match nonloop clip duration).
VisualCoverage.csv:
schema_version,profile,kind,state,directions,pivot_policy,layer_policy. Current accepted policies alpha_bounds_v1 and single_sprite_v1.
VisualScale.csv:
key,value; keys human/tree/house/gate/fence. Loader validates complete known set; invalid file retains defaults.
Objects.csv: gameplay_id,visual_id,x,y,width,height,blocked.
StaticColliders.csv: id,x,y,width,height.
Portals.csv: id,collider_id,x,y,width,height,owner,door,pick_rise.
Keep exact header. Loaders frequently reject whole candidate dataset rather than partially applying malformed data; inspect logs before changing more rows.

## 5. Test interpretation and build troubleshooting

CTest registered names from CMake include: assets.validation, assets.catalog, engine.camera, engine.time, engine.fixed_step, engine.animator, gameplay.visuals, assets.visual_cross_validation, assets.visual_audit_cli, gameplay.render_order, gameplay.world, gameplay.collision, gameplay.foreground_trees, gameplay.effects, gameplay.farming, gameplay.save_codec, gameplay.inventory, gameplay.interaction, gameplay.sprite_geometry, gameplay.runtime, gameplay.action_transaction, gameplay.fixed_rate, engine.lifecycle, game.smoke, engine.canvas, assets.fallback, and Windows launch when applicable.
Use ctest --preset phase-f-debug -R gameplay.interaction --output-on-failure to isolate after an existing build; same for release. Build script reruns full suite. A PASS means test's assertions held, not visual art approved, SQL server configured, save button manually used or FPS measured.
Configure fail: VS/CMake/Ninja/preset. Build fail: compiler diagnostics first, preserve /W4 /WX. Test fail: LastTest.log and exact test; don't edit test expectation before checking behavior. Launch fail: RuntimeLog, OpenGL 3.3, runtime assets beside exe, SQL only relevant to save. Asset fallback: manifest path/status/hash/staging, not current working directory.

## 6. Checklist kiểm tra độ đầy đủ cho mỗi hướng dẫn

Can a reader identify: (a) file to edit and why; (b) each field's unit/lifetime/owner; (c) caller order; (d) data file header and stable IDs; (e) exact build command and executable; (f) relevant test and what it proves; (g) manual play action; (h) old-save behavior; (i) asset license/source/export path; (j) failure diagnostics? If one answer is missing, document that gap before marking feature fully self-maintainable.


# Đọc DemoScene2D theo đúng luồng source

Tệp: Gameplay/World/DemoScene2D.cpp. Đây là scene prototype dài, nơi input, simulation, presentation, render và save được nối. Luật nên để trong InteractionSystem, WorldMap, Crop, Inventory, Trade, Save; tránh nhồi luật mới vào scene.

## Khởi tạo/reset/lifecycle

- Initialize(AssetTextures&,dataRoot): giữ pointer mượn AssetTextures; đọc Objects.csv, StaticColliders.csv, Portals.csv, ForegroundTrees.csv, VisualClips.csv; preload clip asset IDs; nạp map/characters/dog/crop/items; thử LocalReview carrot/icon/soil; tính UV items; nạp LocalV4 rồi Cozy; tạo fence panels theo đoạn 64 world units; m_Ready true dù thiếu art để fallback; load VisualScale rồi Reset và CacheDecor. Missing art log warning, thường không fatal.
- Reset(): đóng portal, tắt garden/pointer; spawn ở farm; giữ nextActionId không tái sử dụng; reset actor/home/UI/action; dựng targets từ objects bị chặn, fruit trees, một plot cũ, sáu ô garden, pickup; reindex tiles; clear events/effects; reset NPC/time/player animators; camera world-size, zoom .85, position spawn; sync interpolation. Target mới cần stable ID.
- SetOptions gán demo/NPC/pet/debug flags; không biến patrol demo thành production AI.
- Snapshot trả test inspection, không phải save. TargetState/PortalState lookup ID và trả copy optional.
- CancelInteraction chỉ hủy action pending, đặt feedback/idle.
- CurrentPresentation snapshot hiện tại; Presentation(alpha) clamp 0..1 rồi trộn previous/current vị trí/camera; không mutate simulation.
- SetViewport bỏ width/height <=0; resize camera và giữ player follow trừ garden mode.
- SynchronizePresentation đặt previous=current và clear input buffer; gọi sau pause/resize/load.
- FixedUpdate gọi UpdateSimulation với input đã buffer.
- CaptureInput đọc GLFW held/edge và pointer; đổi window/framebuffer/world bằng camera vừa render trong m_PickCamera; cần đúng camera snapshot khi có zoom/move giữa frame.
- Shutdown chờ Save future; sau đó dọn local textures, pointers/state trước khi GL context mất.
- CaptureSave lấy persistent model. RestoreSave áp state an toàn, cancel action, cập nhật target/portal/inventory/position, rebuild index và interpolation. Thêm field persistent phải đổi cả codec, capture và restore.

## UpdateSimulation: thứ tự chính xác

Hàm được gọi live và tests; thứ tự ảnh hưởng gameplay:
1. Bỏ nếu chưa Ready. dt không hữu hạn thành 0, còn lại clamp 0..0.1. Reset chỉ khi không loading. Paused: actor UI ownership, pause animators, sync previous rồi return.
2. Chụp previous. Giảm timer message. Nếu async SaveJob ready: lấy kết quả; thông báo; restore load payload nếu có; clear loading; hiển thị 4s rồi return. Nếu load còn pending thì return: không tick game.
3. Tick portals/message; ghi hoverWorld. Toggle Garden chỉ khi action/menu đóng; clear pointer/sync. Toggle grid. T đổi art season review, không đổi gameplay season.
4. J/L chỉ khi không có save job, pending action, market. std::async Read hoặc immutable CaptureSave + Write. Load đặt m_Loading; cập nhật status và return.
5. Toggle M nếu action trống: mở/đóng market, đóng storage, reset result. Market sở hữu input: chọn row 0..3; F mua, C bán bag, K bán home; gọi Trade với request lastTradeId+1. Space/chọn seed có thể gắn seed vào hotbar index 2; return.
6. Update hotbar visibility. Developer gate = demoMode || debugOverlay; teleport/hurt/switch chỉ trong gate. Cancel khi cancel/hurt/switch/teleport. Tick cooldown/stamina/crop/regrow và recovery.
7. Zoom factor 1.15^zoom qua Camera clamp. Chọn hotbar khi storage không sở hữu. Action/Hurt chưa Finished khóa movement/facing. Facing/ArtDirection lấy velocity.
8. Move player bằng MoveAndSlide: direction 0 trong garden/action; run 300, walk 180; collider chân; NPC/dog obstacle chỉ trong demo. m_Moving tính từ displacement, không từ phím.
9. Dev teleport 4..10 chỉ QA; đặt pos/facing/dog/camera. Đồng bộ actor.position. atHome yêu cầu owner và vị trí hợp lệ. Rời vườn tự đóng kho; K mở/đóng; F/C chuyển sản phẩm theo row.
10. Cập nhật Actor facing vector. HandlePortal chỉ khi không bị storage/UI/cancel/hurt/teleport chiếm. Garden click→PointerTile→UseGarden. Character F→FocusedTile→tìm Action clip→Start (chưa mutate).
11. ResolvePlayerState; Select clip và restart chỉ action/hurt mới. Nếu thiếu clip sau Start thì cancel NoAnimation. Activate sau frame nhấn. Animator update phát IMPACT/COMPLETE. IMPACT kiểm LOS và gọi InteractionSystem. Chỉ Success mới tăng fruit count hoặc deactivate collider object. COMPLETE gọi Complete. Clip kết thúc trước impact thì cancel NoAnimation.
12. Consume events→EffectPool, clear EventBus; update effects/feedback.
13. NPC patrol chỉ demoMode+npcAI, đi trong khoảng 160, speed65, collision; facing/anim theo displacement.
14. Dog follow chỉ petFollow và khoảng cách >80; chạy >180; speed120/210; collision và animation theo vận tốc.
15. Tăng game age bằng fixed dt. Garden camera pan 400/650; character camera Follow. Teleport sync previous để không nội suy xuyên map.

Giữ invariant: nhấn chỉ tạo reservation; mutation ở impact exactly-once; event sau mutation; render chỉ đọc. Đảo thứ tự dễ duplicate input hoặc apply lên target cũ.

## Render và các helper scene

Render không thay gameplay:
1. Return nếu chưa ready. Tạo interpolated presentation, copy/rescale camera, đặt camera interpolated + shake sin/cos từ simulation age; lưu camera vào m_PickCamera cho click; BeginWorld.
2. Ground chỉ visit VisibleTiles. Nếu Cozy xuân bật: grass atlas trải theo tile + tint địa lý; dirt path ribbon và texture road; hồ ellipse dùng cùng center/radius với WorldMap; ripples từ m_GameAge; decor từ cache visible chunks. Nếu không, dùng terrain atlas. Thiếu atlas thì baked map một quad; thiếu map thì tile color rectangles.
3. Tính visible bounds và Begin RenderOrder. Focus lấy pointer tile ở Garden mode, actor facing ở Character mode. Grid debug pass.
4. Duyệt targets: crop vẽ nền soil khô/ướt, bed autotile theo hàng xóm, label state; planted crop submit queue theo feet Y. Pickup submit queue. Canopy chỉ fallback baked map; world objects, static objects, mỗi panel fence submit với bounds culling.
5. Vẽ focus tile outline: vàng target, đỏ blocked, trắng ô trống. Tính alpha-visible sprite bounds actor/NPC/pet rồi Submit. Sort footY + stable sequence. Switch RenderKind vẽ FencePanel/Crop/Pickup/Actor/Animal/TreeCanopy/StaticObject/WorldObject. Thêm loại mới cần Submit + switch renderer + test.
6. Vẽ effect và collider outline debug; End world.
7. Begin screen UI projection không zoom: prompt mode, hotbar/stamina/count/feedback, shop, storage, debug portraits, target hint, season review, portal prompt, save message; End.

Helpers:
- SpriteFor(id,frame,feet,height,flip): tìm texture/cache bounds/UV rồi PlaceSprite; empty nếu asset thiếu.
- ActorSprite(character,feet,animation): resolve profile/clip/frame/pivot.
- DrawActor/DrawDog/DrawCrop: chỉ render pose/state hiện có; không chạy simulation.
- CacheTerrainArt: map cell+neighbor mask sang ArtFrame, cache presentation.
- CacheDecor: Poisson candidate theo zone/density, lọc keepout roads/water/collider/plots/portals, chia 24 chunks; không gọi mỗi frame.
- DrawWorldObject/DrawFencePanel/DrawStaticObject: ánh xạ visual ID/scale/orientation; không đổi collider.
- IndexTargetTiles: sparse map TileKey→target indices; rebuild khi targets/vị trí cell đổi.
- FocusedTile: tile trước mặt; PointerTile: mouse world→tile; FocusedPortal và HandlePortal: focus/open/close/prompt/cooldown/owner.

Chỉnh nhanh:
- Movement speed: UpdateSimulation call MoveAndSlide (180/300); camera pan 400/650; pet 120/210; NPC65.
- Tọa độ: đầu file anonymous namespace: NpcPosition(2360,1950); GardenCells x={2208,2272,2336}, y={2016,2080}; GardenCellId crop.home.1..6; PlayerCollider half=(18,12), Dog=(22,13), NPC=(18,12). Chỉnh cùng spawn, owner region, collision, save, tests.
- Sprite scale: VisualScale/data/pivot; không sửa hitbox.
- Crop visual: DrawCrop/terrain data; luật age ở InteractionSystem.
- Hướng depth: Submit footY/RenderOrder; không đổi z offset ngẫu nhiên.
- Click sai: CaptureInput dùng m_PickCamera, DPI conversions; PointerTile và focus rectangles cần trùng.
- Menu/input conflict: GameplayState::ProcessInput và đầu UpdateSimulation market/storage early returns.
- Save/load: CaptureSave/RestoreSave + async block đầu UpdateSimulation; codec ở Gameplay/Save.
