# 02｜UE 5.9 技术架构与 UEMCP 协作开发方案

> **工程路径**：`D:\MyProject\UE5.9\RhythmGame\Unreal\RhythmGame\RhythmGame.uproject`
> **技术分工**：**核心逻辑 100% 使用 UE C++**，**UI 控件与材质通过 `unreal-mcp` 直接调用 UE 5.9 原生 UMG / WBP / Material 工具集生成与维护**。

---

## 1. 总体分层架构

```mermaid
flowchart TB
    subgraph External["外部资产与自定义歌单 (热插拔)"]
        MP3["CustomSongs/&lt;SongId&gt;/audio.mp3"]
        JSON["CustomSongs/&lt;SongId&gt;/chart_easy.json<br/>chart_hard.json"]
        PY["Tools/beat_analyzer.py<br/>(Python BPM/拍点初稿分析)"]
    end

    subgraph CPP["UE 5.9 C++ 核心层 (Source/RhythmGame)"]
        Audio["URhythmAudioSubsystem<br/>dr_mp3/dr_wav解码 + 音频样本零漂移时钟"]
        Chart["URhythmChartSubsystem<br/>歌单扫描 + JSON解析/序列化"]
        Engine["URhythmGameplayComponent / ARhythmGameMode<br/>七拍状态机 + 严苛两档判定 + 评分"]
        Calib["URhythmCalibrationController<br/>两步校准 + URhythmSaveGame存档"]
        Rec["URhythmChartRecorder<br/>空格实时踩点录制 + 拍点吸附"]
        StageIf["IRhythmStageVisualInterface (预留)<br/>未来接3D舞台灯光与角色演出"]
    end

    subgraph UMG["UE 5.9 原生 UMG / 材质层 (通过 UEMCP 构建)"]
        WBP1["WBP_SongSelect (自由选关)"]
        WBP2["WBP_Calibration (两步校准)"]
        WBP3["WBP_GameplayHUD (7格轨道+大橙键)"]
        WBP4["WBP_ResultScreen (S+结算)"]
        WBP5["WBP_ChartRecorderHUD (踩点录制)"]
        MAT["UI 材质: M_RadialHoldRing / M_NeonBeatBG / M_VinylDisc"]
    end

    External --> Audio
    External --> Chart
    Audio --> Engine
    Chart --> Engine
    Calib --> Engine
    Engine -->|Delegate / BlueprintImplementableEvent| UMG
    Engine -.->|未来扩展| StageIf
    Rec --> Chart
```

---

## 2. 关键技术难点与 UE 5.9 工程解法

### 2.1 音游最核心问题：如何做到“绝对零漂移”音画同步？
**严禁使用 `Tick(DeltaTime)` 累加计时！** 帧率波动、GC 顿卡或窗口切后台都会导致 `DeltaTime` 与音乐彻底错位。

本工程采用 **双锚点高精度音频时钟（DSP Sample-Driven Clock）**：
1. **主时钟源**：在自定义 `URhythmProceduralSoundWave`（继承 `USoundWaveProcedural`）中，音频渲染线程每次回调 `OnGeneratePCMAudio()` 消耗 $K$ 帧 PCM 样本时，通过原子变量记录已送入音频混音器的**精确样本总数** `AtomicPlayedSamples` 以及对应系统高精度单调时钟 `FPlatformTime::Seconds()`。
2. **GameThread 帧内插值**：游戏线程每帧查询当前歌曲时间时，在两次音频缓冲回调之间用高精度平台时钟做平滑插值（并钳位在一个音频缓冲块内，防止倒退或跳变）：
   $$T_{\text{song}} = \frac{\text{AtomicPlayedSamples}}{\text{SampleRate}} + \text{Clamp}(T_{\text{now}} - T_{\text{lastAudioCallback}}, 0, \text{BufferDuration})$$
3. **校准偏移应用**：
   - **视觉渲染时间**（驱动光柱位置、黑胶脉冲、长按圆环进度）：
     $$T_{\text{visual}} = T_{\text{song}} - \frac{\text{VisualOffsetMs}}{1000.0}$$
   - **判定比对时间**（玩家按下/松开空格的瞬间采样）：
     $$T_{\text{judge}} = T_{\text{song}} - \frac{\text{InputOffsetMs}}{1000.0}$$
4. **节拍提示音（SFX）零延迟**：将清脆的节拍提示音（Tick 1~6、Hit Perfect、Hit Miss、Hold Loop）以短小未压缩 PCM 资产预加载进内存（或由 `AudioMixer` / `MetaSound` 直接触发），并支持独立调节 `MusicVolume` 与 `RhythmSfxVolume`。

### 2.2 运行时直接加载任意 MP3（免重启编辑器加歌）
UE 原生运行时不直接从磁盘流式解码任意 `.mp3` 文件。为实现**“丢进文件夹就能玩”**：
- 在 `Source/RhythmGame/ThirdParty/dr_libs/` 中引入极简开源单头文件库（Public Domain / MIT-0）：
  - `dr_mp3.h`：直接解码任意磁盘 `.mp3` 为 16-bit PCM 音频缓冲。
  - `dr_wav.h`：直接解码 `.wav` 音频缓冲。
- 歌曲目录约定（优先扫描项目目录下 `CustomSongs/`，打包后同步支持 `Saved/CustomSongs/`）：
  ```text
  RhythmGame/
  └── CustomSongs/
      ├── 01_LowBatteryGirl/
      │   ├── meta.json          # 歌名、作者、BPM、星级、封面路径、难度列表
      │   ├── audio.mp3          # 原始音频（支持 .mp3 / .wav）
      │   ├── cover.png          # 可选唱片封面（运行时 Texture2D 加载）
      │   ├── chart_easy.json    # 简单难度谱面
      │   └── chart_hard.json    # 困难难度谱面
      └── 02_YourNextSong/
          └── ...
  ```
- **热刷新按钮**：选歌页提供“刷新歌单”，游戏运行中随时把新歌文件夹放进去点刷新即可立即游玩！

---

## 3. UE C++ 模块与类设计

### 3.1 `RhythmGame.Build.cs` 依赖模块
将把以下 UE 5.9 内置模块加入 `PublicDependencyModuleNames` / `PrivateDependencyModuleNames`：
- 核心与输入：`Core`, `CoreUObject`, `Engine`, `InputCore`, `EnhancedInput`
- UI 桥接：`UMG`, `Slate`, `SlateCore`
- 音频：`AudioMixer`, `AudioExtensions`, `SignalProcessing`
- 数据与图像：`Json`, `JsonUtilities`, `ImageWrapper`（用于运行时加载自定义曲目 `cover.png` / `.jpg`）

### 3.2 推荐 C++ 目录结构（`Source/RhythmGame/`）
```text
Source/RhythmGame/
├── ThirdParty/
│   ├── dr_mp3.h
│   └── dr_wav.h
├── Data/
│   ├── RhythmTypes.h              # 枚举、谱面结构体 (FRhythmPhrase, FRhythmChart, FRhythmSongMeta)
│   └── RhythmSaveGame.h/.cpp      # 保存 VisualOffsetMs, InputOffsetMs, 音量, 每首曲目最佳评价
├── Audio/
│   ├── RhythmProceduralWave.h/.cpp # PCM 流式播放 + 原子样本时钟
│   └── RhythmAudioSubsystem.h/.cpp # 加载 MP3/WAV、播放/暂停/Seek、触发节拍 SFX、提供精准时间
├── Chart/
│   ├── RhythmChartSubsystem.h/.cpp # 扫描 CustomSongs 目录、解析与导出 JSON 谱面
│   └── RhythmChartRecorder.h/.cpp  # 游戏内按空格实时踩点录制器（带节拍网格吸附）
├── Core/
│   ├── RhythmGameplayManager.h/.cpp # 七拍乐句调度、光柱步进、空拍遮挡、长按判定、严格优秀/失误逻辑
│   ├── RhythmCalibrationManager.h/.cpp # 两步法校准状态机（Step1 音画 / Step2 5拍实测）
│   ├── RhythmPlayerController.h/.cpp   # Enhanced Input 空格绑定 + UI 鼠标模式管理
│   └── RhythmGameMode.h/.cpp           # 关卡状态切换（选歌 / 校准 / 演奏 / 录制 / 结算）
└── UI/
    ├── RhythmSongSelectWidget.h/.cpp     # C++ 基类，供 UEMCP 创建的 WBP_SongSelect 继承
    ├── RhythmCalibrationWidget.h/.cpp    # C++ 基类，供 WBP_Calibration 继承
    ├── RhythmGameplayHUDWidget.h/.cpp    # C++ 基类，供 WBP_GameplayHUD 继承（BindWidget 绑定 7 格槽位）
    ├── RhythmResultWidget.h/.cpp         # C++ 基类，供 WBP_ResultScreen 继承
    └── RhythmRecorderWidget.h/.cpp       # C++ 基类，供 WBP_ChartRecorderHUD 继承
```

> **为什么每个 WBP 都有对应的 C++ `UUserWidget` 基类？**
> 这是 UE 工程最佳实践：**C++ 基类声明 `UPROPERTY(meta=(BindWidget))` 控件指针、逻辑函数和 `BlueprintImplementableEvent` 视觉动效事件；UEMCP 创建的 WBP 子类继承该基类，只负责布局、样式、材质绑定与 WidgetAnimation**。这样 C++ 逻辑零蓝图面条线，UEMCP 修改 UI 布局也不会破坏逻辑！

---

## 4. JSON 谱面数据格式规范（v1.0）

每份谱面（如 `chart_hard.json`）采用清晰易读、方便手修与脚本生成的 JSON：

```json
{
  "version": "1.0",
  "songId": "01_LowBatteryGirl",
  "difficulty": "Hard",
  "stars": 5,
  "bpm": 124.0,
  "firstBeatOffsetSec": 0.48,
  "perfectWindowMs": 75.0,
  "bpmChanges": [
    { "beat": 0.0, "bpm": 124.0 }
  ],
  "phrases": [
    {
      "id": 1,
      "startBeat": 32.0,
      "speedMult": 1.0,
      "type": "Tap",
      "holdBeats": 0.0,
      "slotMask": [1, 1, 1, 1, 1, 1],
      "dynamicMaskChanges": [],
      "warningText": "",
      "warningLeadBeats": 0.0
    },
    {
      "id": 2,
      "startBeat": 48.0,
      "speedMult": 1.0,
      "type": "Tap",
      "holdBeats": 0.0,
      "slotMask": [1, 0, 1, 0, 1, 0],
      "dynamicMaskChanges": [
        { "atStep": 3, "slotIndex": 3, "visible": true }
      ],
      "warningText": "",
      "warningLeadBeats": 0.0
    },
    {
      "id": 3,
      "startBeat": 64.0,
      "speedMult": 1.0,
      "type": "Hold",
      "holdBeats": 2.0,
      "slotMask": [1, 1, 1, 1, 1, 1],
      "warningText": "! 长按! 进度条充满就松手!",
      "warningLeadBeats": 2.0
    },
    {
      "id": 4,
      "startBeat": 96.0,
      "speedMult": 2.0,
      "type": "Tap",
      "holdBeats": 0.0,
      "slotMask": [1, 1, 0, 1, 1, 1],
      "warningText": "! 即将加速",
      "warningLeadBeats": 4.0
    }
  ]
}
```

### 字段说明
- **`startBeat`**：Slot 1 亮起时的节拍号（单位：Beat）。
  - Slot $i$（$i \in \{1..6\}$）亮起拍点：$\text{Beat}_i = \text{startBeat} + \frac{i - 1}{\text{speedMult}}$
  - **Slot 7 (`Rhythm`) 打击拍点**：$\text{Beat}_{\text{hit}} = \text{startBeat} + \frac{6}{\text{speedMult}}$
- **`slotMask`**：长度为 6 的数组，`1` = 彩色黑胶正常提示，`0` = `×` 遮挡静音。
- **`type`**：`"Tap"`（单点）或 `"Hold"`（长按松手）。
- **`holdBeats`**：仅 `Hold` 有效，表示从 Slot 7 按下到青色圆环转满松手持续的**步进拍数**（松手拍点 = $\text{Beat}_{\text{hit}} + \frac{\text{holdBeats}}{\text{speedMult}}$）。
- **`warningText` & `warningLeadBeats`**：提前在轨道上方弹出的预警横幅文案与提前拍数。

---

## 5. UEMCP 自动化搭建工作流（已实测连通）

本工程已验证通过 `unreal-mcp` 直连运行中的 UE 5.9 编辑器，开发期将按如下闭环高效协作：

1. **C++ 编写 & 热编译**：
   - 在 `Source/RhythmGame/` 编写/修改 C++ 源码 → 调用 `LiveCodingToolset` 触发 Live Coding 热编译（新增类/结构变更时用 UBT 完整编译后刷新）。
2. **UI 材质自动化构建（`EditorToolset.MaterialToolset`）**：
   - `M_UI_RadialProgress`：顺时针环形进度条材质（接收标量参数 `Progress [0..1]`、`RingColor`、`GlowIntensity`），专门驱动 Slot 7 长按青色圆环。
   - `M_UI_NeonBeatBG`：纯 2D 垂直切片动态霓虹律动背景材质（接收 `BeatPulse`、`EnergyLevel`、`AccentColor`），随音乐鼓点脉动。
   - `M_UI_VinylDisc`：黑胶唱片质感圆盘材质（带唱片纹路、边缘高光、空拍暗化参数）。
   - `M_UI_LightBeam`：垂直柔和渐隐聚光灯柱材质（金色/青色切换）。
3. **WBP 自动化构建（`UMGEditor.WidgetBlueprintEditorSubsystem`）**：
   - 创建继承自各 C++ `UUserWidget` 基类的 WBP 资产（置于 `/Game/UI/`）。
   - 使用 `WidgetBlueprintEditorSubsystem` 构建完整控件树、精准命名以匹配 `BindWidget`、配置锚点与样式、创建打击缩放与横幅弹出动画并自动编译。
4. **PIE 实机验证（`EditorToolset.EditorAppToolset` + `InputToolset` + `SceneCaptureToolset`）**：
   - 通过 MCP 自动拉起 PIE、模拟按键/点击操作并截取实时画面，核对 UI 布局、光柱动效与校准交互是否无误。

---

## 6. 预留 3D 舞台扩展接口（Phase 5+）

虽然首期使用纯 2D 动态霓虹材质背景，但 `URhythmGameplayManager` 从一开始就会广播统一的舞台节拍事件：
- `OnBeatStep(int32 SlotIndex, bool bIsMasked, float Energy)`
- `OnRhythmJudge(ERhythmJudgeResult Result, bool bIsHold)`
- `OnTempoWarning(FText WarningText, float NewSpeedMult)`

未来只要在 3D 场景中放置灯光控制器和角色动画蓝图，监听这三个 C++ 多播委托，即可零改造无缝升级为 3D 演唱会舞台！
