# 场景格式与常用操作

镜头可选项 shots 见 [出水、锦鲤与撑篙](cinema.md)。只有镜头时可写 `"events": []`。所有时间单位为秒，事件覆盖从 at 开始的 duration 区间。每一帧采样该帧曝光结束时的状态。JSON 使用 UTF-8，色值为 sRGB。完整模板在 [金川晓渡](../scripts/ebru_video/examples/river.json) 和 [朱砂入碧](../scripts/ebru_video/examples/bloom.json)。

## 最小片例

```json
{
  "name": "一滴朱砂", "width": 640, "height": 360, "fps": 24,
  "duration": 3, "seed": 82, "grid": 512,
  "water": {"light":"porcelain", "current":0.7, "waves":0.8, "adhesion":1.2, "rebound":1.1},
  "camera": [[0,0.5,0.5,1,0]],
  "events": [
    {"type":"drop", "at":0, "duration":0.7, "center":[0.32,0.5], "radius":0.16, "palette":"claret"},
    {"type":"drag", "at":0.65, "duration":1.1, "points":[[0.32,0.5],[0.46,0.45],[0.72,0.29]], "width":0.06, "pull":1.5},
    {"type":"burst", "at":1.75, "duration":0.35, "center":[0.72,0.29], "radius":0.09, "force":0.65}
  ]
}
```

## 画布与时间

- width、height 为 128–4096 的偶数，长宽比 0.35–3。fps 为 1–60 的整数。duration 为 0.25–600，乘帧率后须是至少 2 的整数。seed 为 0 至 4294967295 的整数。grid 为模拟网格长边 144–2048。输出分辨率与模拟精度分离，保留细纹优先增加网格。
- 真实水面上的坐标左上为 [0,0]，右下为 [1,1]。中心与路径都在这个空间。radius 与 width 以短边为单位，width 是作用半径。drop 的 aspect 是横向放大倍率。
- camera 每项按 [时刻, 中心横坐标, 中心纵坐标, 放大倍率, 倾角度数] 排列。首项从 0 开始，时刻严格递增。倍率 1–6，倾角 0–58，0 表示正俯视。最后一个关键帧后保持姿态。起幅放大时按投影后的画面检查实际构图。
- water 可省略。light 可取 dawn、dusk 或 porcelain。sun 是日轮在画面中的横向比例 0.12–0.88。porcelain 不显示远山。waves 调节风浪表面坡度，current 调节自然载流，adhesion 调节边缘随流的比例，rebound 调节回收力，均为 0–2，默认 1。零风浪仍有接触余波。
- audio 可填场景旁的合法本地音频相对路径，支持 WAV、FLAC、M4A、MP3、AAC 或 OGG。取第一条音轨，从零开始，长则截短，短则补静音。没有该项就无音轨。对外使用前自行核对授权。

## 动作

每项都要有 type、at 和 duration。按起点排序，单项至少一帧。相邻针段共用上一段的末点，跨区换针时留出提针时间。同一时刻只允许一支可见的工具。

| type | 必填项 | 作用与选项 |
| --- | --- | --- |
| drop | center、radius、palette | 落下层叠色环。rings 控制纹路密度 1–45，实际条数还取决于颜色表。aspect 0.2–5 |
| drag | points | 牵引已有颜料，空白处只起波。起点须落入现有色团 |
| stroke | points、palette | 带色运针，沿轨迹沉积多股颜色，收尾自动减细 |
| burst | center、radius | 破开和回卷。force 为 0–2，默认 1。不会自动生成鱼或灯笼 |
| motif | image、box、points | 沿针尖扫过的部分释放透明图案。image 可为 @peaks、@seal 或自备的 8 位 RGBA PNG |

points 是至少两点的折线，按弧长推进，不允许相邻点重复。可设 tool 为 needle、pole、none。pole 只变更接触工具的外观。width 为 0.001–0.35，默认 0.03。pull 为 0–2，默认 0.7。palette 支持 danxia、claret、ink、jade、sun 或 1–32 个 #RRGGBB 色值。radius 为 0.001–1。

## 图案与书法

```json
{"type":"motif","image":"art/leaf.png","box":[0.25,0.32,0.35,0.24],"at":1.2,"duration":1.3,"width":0.07,"pull":0.35,"points":[[0.25,0.49],[0.42,0.43],[0.6,0.36]]}
```

box 是左上角 x、y 与宽、高，各自相对画幅，图案随框缩放。保比例时令框宽除以框高等于原图宽高比除以画幅宽高比。路径坐标仍基于整片水面。轨迹只显露覆盖到的部分。出现缺角就补轨迹，别靠全图淡入补全。书法交叉笔画建议拆成多个透明图案，避免提前扫到下一笔。文件必须位于场景所在文件夹或子目录。
