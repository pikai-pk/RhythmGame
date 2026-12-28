# 04｜开发实施路线图与验收清单

> 本路线图对应当前已创建的 UE 5.9 工程 `D:\MyProject\UE5.9\RhythmGame\Unreal\RhythmGame`，严格遵循 **“C++ 写核心逻辑 + UEMCP 建原生 WBP 与材质 + 分阶段实机可验证”** 原则。

---

## Phase 1：工程基础设施与 C++ 零漂移音频/谱面内核

**目标**：打通任意本地 MP3 运行时加载、样本级高精度时钟、JSON 谱面读写与本地存档。

- **待修改 / 新增文件**：
  - `Source/RhythmGame/RhythmGame.Build.cs`（补充 `UMG`, `Slate`, `SlateCore`, `AudioMixer`, `Json`, `JsonUtilities`, `ImageWrapper`）
  - `Source/RhythmGame/ThirdParty/dr_mp3.h` & `dr_wav.h`
  - `Source/RhythmGame/Data/RhythmTypes.h` & `RhythmSaveGame.h/.cpp`
  - `Source/RhythmGame/Audio/RhythmProceduralWave.h/.cpp` & `RhythmAudioSubsystem.h/.cpp`
  - `Source/RhythmGame/Chart/RhythmChartSubsystem.h/.cpp`
- **验收标准**：
  - Live Coding / UBT 编译 0 Error。
  - 能自动扫描 `CustomSongs/` 目录并正确解析 `meta.json`、`chart_*.json`，播放本地 `.mp3` 且音频时钟连续平滑无漂移。

---

## Phase 2：C++ 七拍核心玩法、两步校准与录制器逻辑

**目标**：完成全部核心游戏规则、极简两档判定（优秀/失误）、两步校准算法与空格踩点录制器。

- **待新增文件**：
  - `Source/RhythmGame/Core/RhythmGameplayManager.h/.cpp`（七拍乐句调度、光柱步进、静态/动态 `×` 空拍遮挡、长按起止判定、`! 即将加速` 预警、B/A/S/S+ 评分计算）
  - `Source/RhythmGame/Core/RhythmCalibrationManager.h/.cpp`（Step 1 音画微调 + Step 2 五拍实测去极值平均）
  - `Source/RhythmGame/Chart/RhythmChartRecorder.h/.cpp`（空格实时踩点、短按/长按区分、拍点网格吸附、导出 JSON）
  - `Source/RhythmGame/Core/RhythmPlayerController.h/.cpp` & `RhythmGameMode.h/.cpp`（Enhanced Input 空格绑定 + UI 路由）
  - `Source/RhythmGame/UI/Rhythm*Widget.h/.cpp`（5 个 UMG C++ 基类与 `BindWidget` 接口）
- **验收标准**：
  - C++ 完整编译通过，所有 UPROPERTY / UFUNCTION 暴露给 WBP 继承，委托事件齐全。

---

## Phase 3：通过 UEMCP 构建 UE 原生 UI 材质与全套 WBP 界面

**目标**：利用已连通的 `unreal-mcp`（`MaterialToolset` + `WidgetBlueprintEditorSubsystem` + `BlueprintToolsets`）在编辑器中直接产出美观、可交互的纯 2D 街机风全套 UI。

- **待通过 UEMCP 创建的资产（`/Game/UI/` & `/Game/Materials/`）**：
  - **UI 材质**：
    - `M_UI_NeonBeatBG`（动态霓虹节拍背景）
    - `M_UI_VinylDisc`（黑胶圆盘节点 + 空拍暗化）
    - `M_UI_RadialHoldRing`（Slot 7 顺时针青色长按进度环）
    - `M_UI_LightBeam`（金色/青色垂直光柱）
  - **Widget Blueprints（WBP）**：
    - `WBP_SongSelect`（自由选关、CD-ROM 风格卡片、简单/困难切换、独立 BGM/SFX 音量、刷新歌单、入口按钮）
    - `WBP_Calibration`（两步校准完整界面：Step 1 提前/延后毫秒微调；Step 2 五圆圈实测与结果弹窗）
    - `WBP_GameplayHUD`（顶部 B/A/S 评级条、倒计时、7 格黑胶轨道、光柱、预警横幅、Slot 7 长按圆环、右下大号橙色街机按钮、Perfect/Miss 弹窗）
    - `WBP_ResultScreen`（S+/S/A/B 奖杯、`SUCCESS` 横幅、优秀/失误统计、重开/退出）
    - `WBP_ChartRecorderHUD`（录制控制栏、实时时间/拍数、导出提示）
  - **关卡与输入资产**：
    - `/Game/Maps/L_RhythmMain`（绑定 `ARhythmGameMode` 与 `ARhythmPlayerController`）
    - `/Game/Input/IA_RhythmHit` & `/Game/Input/IMC_Rhythm`（空格键映射）
    - 内置清脆节拍提示音与打击音效（程序化生成高质量 WAV 导入或通过 `SoundWaveToolset` 导入）
- **验收标准**：
  - 所有 WBP 编译无 Warning/Error；PIE 启动后主界面、校准、游玩、结算全流程视觉与点击流畅。

---

## Phase 4：第一关实装与 Python 踩点工具交付

**目标**：交付外部辅助脚本，并把你上传的第一关 MP3 制作成含 **简单 + 困难** 双难度的完整第一关！

- **待新增文件**：
  - `Tools/beat_analyzer.py`（自动测 BPM、首拍 Offset、生成 `meta.json` 与初稿谱面 JSON）
  - `CustomSongs/01_LowBatteryGirl/meta.json`
  - `CustomSongs/01_LowBatteryGirl/chart_easy.json`
  - `CustomSongs/01_LowBatteryGirl/chart_hard.json`
  - （将你的 MP3 放入 `CustomSongs/01_LowBatteryGirl/audio.mp3`）
- **验收标准**：
  - 启动 PIE → 先体验两步校准 → 自由选择第一关（简单/困难）→ 完整打完一曲并触发 `S+` / 对应评价结算 → 验证游戏内录制器导出新谱面流程。

---

## Phase 5：未来演进（可选）

- 接入 3D 舞台关卡与角色动画（监听 `OnBeatStep` / `OnRhythmJudge` / `OnTempoWarning` 委托，替换纯 2D 背景）。
- 扩展自定义唱片封面动态光效与多首新歌歌单包。
