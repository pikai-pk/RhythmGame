# RhythmGame — 满格音浪大作战 (UE 5.9)

一款参考《绝区零》活动「满格音浪大作战」，使用 **Unreal Engine 5.9（UE C++ 核心逻辑 + 原生 UMG/WBP 与 UI 材质）** 复刻的单键七拍节拍序列音游。

## 核心特性
- **单键七拍序列玩法**：7 格横向黑胶圆盘轨道（1–6 格节拍提示，第 7 格 `Rhythm` 打击判定），支持 `1.0x / 2.0x / 4.0x` 多档变速预警（`! 即将加速`）、静/动态空拍 `×` 遮罩，以及 1–6 号盘青色预览环 + 第 7 拍蓄力松手（Hold & Release）。
- **严格两档判定**：复刻极简 `优秀 / 失误` 体验、顶部 `B / A / S` 实时进度条与 `S+ / S / A / B / FAIL` 结算评级。
- **两步法精准校准**：音画同步毫秒微调（Step 1）+ 5 拍输入延迟实测（Step 2），自动保存至本地存档。
- **外部热加载自定义歌单**：独立 `.exe` 同级 `CustomSongs/` 目录热加载任意 `.mp3` / `.wav` 与 JSON 谱面，内置游戏内空格实录 **「● 踩点录制」** 与辅助分析工具。

---

## 下载与快速游玩（Windows 独立版，无需安装 UE）

1. 前往 **[GitHub Releases v1.0.0](https://github.com/pikai-pk/RhythmGame/releases/tag/v1.0.0)** 下载压缩包：
   - 直接下载：**[`RhythmGame_Win64_v1.0.0.zip`](https://github.com/pikai-pk/RhythmGame/releases/download/v1.0.0/RhythmGame_Win64_v1.0.0.zip)**
2. **完整解压**到任意本地目录（请勿在压缩包预览窗口中直接运行）。
3. 双击根目录下的 **`RhythmGame.exe`** 即可启动游戏（Windows 10/11 64-bit，需支持 DirectX 12 的显卡）。
4. **基本操作**：
   - 打击 / 长按：**空格键 (`Space`)** 或鼠标点击右下角橙色 `HIT [SPACE]` 按钮；
   - 返回选歌页：**`ESC`** 键或点击左上角 `← 返回`；
   - 首次游玩建议先点击 **「延迟校准」** 完成音画与按键延迟测试。

> **关于内置 5 首演示关卡的音频**：因音乐版权规范，公开发行包仅附带 5 首关卡的精确双难度谱面（Easy / Hard），不包含商业原曲 `.mp3`。未放 `.mp3` 时游戏会自动播放内置 Funk 合成演示音轨，**开箱即可试玩全部 5 关**；如需切回原曲，按下方「情况 A」拖入对应 `.mp3` 即可。

---

## 如何添加自定义歌曲（两种方法）

### 方法一：纯手动添加（玩家直接上手）

#### 情况 A：给内置的 5 首谱面补齐原曲 MP3
1. 打开游戏解压目录中与 `RhythmGame.exe` 同级的 **`CustomSongs/`** 文件夹（源码开发模式为 `Unreal/RhythmGame/CustomSongs/`），里面已有 5 个关卡目录：
   - `01_LowBatteryGirl/` — *1% Battery Girl 低电量女孩*（93 BPM）
   - `02_Prophecy/` — *预言 Prophecy*（96 BPM）
   - `03_LinkUp/` — *Link Up 血火相连*（120 BPM）
   - `04_TwoToTango/` — *Two to Tango 交缠舞步*（128 BPM）
   - `05_BillyMode/` — *Billy Mode*（123 BPM）
2. 把你本地对应的 `.mp3`（或 `.wav`）直接放进对应关卡文件夹内（游戏会自动识别文件夹内任意单个 `.mp3`/`.wav`，无需严格改名）。
3. 回到游戏选歌页点击 **「↻ 刷新歌单」** 即可自动切换原曲游玩。

#### 情况 B：手动添加一首全新歌曲（支持游戏内实录谱面）
1. 在 `CustomSongs/` 下新建一个按序号命名的文件夹（例如 `06_MySong`）；
2. 把你的 `.mp3` 或 `.wav` 放进去；
3. 从任意现有关卡复制 `meta.json`、`chart_easy.json`、`chart_hard.json` 到新目录，用记事本/VS Code 修改 `meta.json` 中的 `songId`、`title`、`artist`、`audioFile`、`bpm`、`durationSec`；
4. 进游戏点击 **「↻ 刷新歌单」** → 切换到新歌 → 选择简单/困难 → 点击 **「● 踩点录制」**，跟着音乐在重拍处按空格敲第 7 拍（长按松手也会自动记录）即可直接生成并保存谱面！

---

### 方法二：交给 AI Agent 一键加歌（Antigravity / Claude Code / Cursor / Codex 通用）

如果你本地装有 AI 编程助手（如 Antigravity、Claude Code、Cursor、Codex 等），在游戏解压目录（或本仓库目录）打开后，把下面整段提示词发给 Agent，只需填好你的音频路径和曲名，即可自动完成 **BPM/首拍偏移分析 + 段落踩点 + Easy/Hard 双难度谱面生成与校验**：

```text
请帮我给当前目录下的 UE5 音游（CustomSongs 目录在 RhythmGame.exe 同级，源码模式下在 Unreal/RhythmGame/CustomSongs/）添加一首新歌：
- 我的音频路径：<这里粘贴你的 .mp3 或 .wav 绝对路径>
- 曲名/歌手：<填写歌名与歌手>

请严格按以下规范完成：
1. 在 CustomSongs/ 下新建按序号命名的文件夹（如 06_SongName），把音频复制进去。
2. 编写脚本解码该音频，精确测算全曲 BPM、首拍偏移 firstBeatOffsetSec（秒）、总时长 durationSec（秒）以及前奏/主歌/副歌/间奏的能量段落边界（校验全曲前后半段无相位漂移）。
3. 参考 CustomSongs/ 下现有关卡的 JSON 格式，生成 UTF-8（无 BOM）编码的 meta.json、chart_easy.json（3★）与 chart_hard.json（5★）：
   - 7 拍机制：前 6 拍为提示拍，第 7 拍为命中拍（hitBeat = startBeat + 6.0 / speedMult）；Hold 乐句松手拍为 hitBeat + holdBeats / speedMult（建议 holdBeats 设为 2.0）。
   - 判定窗口：Easy 设 perfectWindowMs = 165.0，Hard 设 perfectWindowMs = 125.0。
   - 乐句安全规则：任意相邻两句必须满足 next.startBeat - prev.endBeat >= 0.5 拍（0 重叠），且末句结束时刻须早于歌曲结尾至少 1.5 秒。
   - 遮罩规则（重要）：slotMask 长度为 6（对应第 1~6 拍，1 显示 / 0 遮罩 ×），严禁出现第 5、6 拍同时为 0（即 [...,0,0] 或 [...,0,0,0]），包含 dynamicMaskChanges 触发后的最终状态也必须保证第 5 或第 6 拍至少留一个可见锚点。
   - 演出编排：高潮段可用 speedMult = 2.0（Hard 爆发段可用 4.0）并配 warningText: "! 即将加速"；Hold 乐句配 warningText: "! 长按! 进度条充满就松手!"。
4. 生成后编写校验脚本确认 JSON 语法合法、音频存在、0 重叠、0 违规 5/6 同时遮罩，完成后告知我点击游戏内「刷新歌单」即可试玩。
```

---

## 仓库目录结构
- `Docs/`：游戏设计文档（GDD）、UE 5.9 技术架构与 UEMCP 协作方案、踩点与制谱全流程指南、开发实施路线图。
- `Unreal/RhythmGame/`：Unreal Engine 5.9 C++ 工程源码、配置、UMG 控件与材质资产、以及 5 首关卡谱面（`CustomSongs/`）。
- `Tools/`：离线节拍分析辅助脚本（`beat_analyzer.py`）。

## 开发环境（源码编译）
- Unreal Engine 5.9
- Visual Studio 2022（C++ 游戏开发工作负载）
