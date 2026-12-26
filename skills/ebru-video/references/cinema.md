# 水下、鱼跃与撑篙

如需复现《一针山河》，直接使用 [完整工程](shanhe.md)。以下为 JSON 练习。先做一次不依赖原工程的短片，检查水线、尾鳍和篙尖。三个镜头都可以单独使用。[绯鳞渡](../scripts/ebru_video/examples/voyage.json) 提供完整配置，所有图形都由程序生成。

```sh
ebru doctor --cine
ebru init voyage lake.json
ebru validate lake.json
ebru board lake.json board.jpg --width 480 --count 12 --grid 360
ebru still lake.json tail.png --time 2.16 --width 960 --grid 512
```

看完分镜再运行 `ebru render lake.json lake.mp4`。用 `ebru verify lake.mp4` 读回全部帧。示例全长 6 秒，默认无声。需要 C++17 编译器和 macOS 或 Linux。每次启动时按需在临时目录编译随包源码。水下段会计算 3840 × 2160 的光线和 1920 × 1080 的密度，即便输出小图也有这部分开销。单进程按时间顺序渲染，不要用线程同时调用共享的原生画面缓冲区。

## 时间和空间

在场景根对象里增加 shots 数组，最多 16 项。保留 events 字段，只有镜头时填空数组。每项必填 type、at、duration，时间以秒计，至少持续一帧。相机先投影水面上的点，角色跟着相机走。from 和 to 是水面坐标，原点在左上，分别按宽、高归一化。length 和 height 按未推近前画面短边计。

| 类型 | 必填的其他字段 | 可调参数 |
| --- | --- | --- |
| underwater | 无。仅限一次，at 必须为 0 | color 用 #RRGGBB 设置水下颜料，省略保留蓝墨。density 是吸收强度，bubbles 调节背景气泡。两者默认 1，范围 0–2，气泡取样量到 1 饱和 |
| koi | from、to、length、height | color 控制斑纹，phase 调摆尾相位，splash 控制动水与飞溅强度，trail 为可选牵丝色 |
| raft | from、to、length | strokes 为 1–10 次撑篙，默认 1。exposure 控制受光，默认 0.78。deck、person 可独立指定本地材质 |

长度范围 0.03–0.9，跃高范围 0.01–0.85，phase 为 −100 至 100，splash 和 exposure 为 0–2。起止点不可相同，坐标为 0–1。舟的横坐标可用 −0.5 至 1.5 安排画外出入。锦鲤支持左右两个方向，横向位移必须大于 0.001。

## 先定接触，再画颜料

- **出水**。duration 包括上浮和穿过水线。出水前约四成时间仍有水下景物。水下的体积墨和水面的浮墨分开计算。在水线跨过主体时安排同色 drop，检查光束、落点、色温是否衔接。竖屏会裁去两侧，先看构图。
- **鱼跃**。at 是鱼吻出水，at + duration 是鱼吻触水。鱼尾约迟 0.38 个 duration。给起跳前留 0.13 个 duration，给落水后留至少 0.55 个 duration，若要完整余波可留到 at + 2.39 × duration。起跳、入水、尾拍会向水面注入局部冲量。trail 跟随尾鳍并收回。它不替代水面的颜料，在 from 附近用 drop 留下色团，用 drag 或 motif 组织落水后的流向。想做方印，另备印文和显露路径。
- **撑篙**。duration 是整段航行时间。舟中心沿直线前进，方向由路径决定。把舟首留在画外起步，若结尾仍在画内，让航行覆盖到最后一帧。篙尖入水与船首都扰动波面。真实的断金要先把金色颜料铺到篙尖经过的区域。不要让额外的可见针尖抢动作。
- **材质**。默认使用程序材质。可添加自己的 8 位 RGBA 图集，路径相对于场景目录。竹材、绳结取样按 2172 × 724 布局，衣料、肤色按 1536 × 1024。透明处回到程序材质。图集会缩放，采样区域见 [mesh.h](../scripts/ebru_video/native/mesh.h) 的 lookup。普通整身照片需先做材质布局。

## 接入已有工程

在有独立机位和流场的项目里，可直接使用下列接口。每帧用新取得的底图。传入 RGB uint8 画面，坐标和长度均为输出像素。leap 和 vessel 会原地修改画面，surface_frame 返回画面。p 为鱼吻的飞行进度。anchor 可随时间传入已跟踪的色团末端。

```python
import numpy as np
from ebru_video.cine import actors, dive

def shot(rgb, p, phase, progress):
    out = np.ascontiguousarray(rgb.copy())
    actors.leap(out, p, (370, 430), (680, 480), 180, 132,
                trail="#B63510", anchor=(373, 425))
    field = np.zeros((96, 96, 3), dtype="f")
    pose = actors.vessel(out, (850, 340), 0.06, 235, phase, 0.57, field)
    return dive.surface_frame(out, progress, pigment="#AB291E"), pose
```

field 为方形高度、横坡、纵坡三通道数组，覆盖以舟中心为原点的 240 × 240 局部单位，舟长约 144。示例用静水，实际应从每帧水面取样。航向角、相机俯角用弧度。一次撑篙的 phase 从 −0.59 到 2.23。用 actors.tip(phase) 读出局部横纵坐标与入水权重。vessel 返回的前 3 项是吃水、纵倾、横倾，第 8–10 项是篙尖位置。progress 是水下镜头的独立进度，达到 1 后原样返回水上画面。

原工程的岸线、专属图集、行草笔顺、朱砂合印和混音需要另行准备。用旧底片时先看移除旧角色后的空水面，特别检查斜穿前景的针、鱼尾附近的残影和下方的镜像纹路。重做后按相同时码并排查看，保留音轨时逐包核对时间戳与内容。
