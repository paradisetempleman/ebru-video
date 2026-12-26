# Ebru Video · 一针山河

[代码、技能与文档 · MIT](LICENSE) · [原画与成片 · 保留版权](ARTWORK.md)

用一支针在浮墨里牵出青绿山水，戳破灯笼，引出行草。锦鲤从水里带起朱砂，镜头退开，撑篙人从金河上穿过。

[下载《一针山河》无声重绘版](https://github.com/paradisetempleman/ebru-video/releases/download/v0.3.0/shanhe-1080p.mp4) · [下载 Codex 技能和 Python 安装包](https://github.com/paradisetempleman/ebru-video/releases/tag/v0.3.0)

[![安装包实算的末帧，点击下载 1080P 无声全片](gallery/shanhe.jpg)](https://github.com/paradisetempleman/ebru-video/releases/download/v0.3.0/shanhe-1080p.mp4)

## 从零渲染《一针山河》

本片用独立命令 `ebru shanhe` 制作。完整画幅 1920 × 1080，24 fps，39.5 秒，共 948 帧。包里带 10 张自制美术图、针位和运镜两份控制表，以及逐帧计算用的 Python 和 C++17 源码。没有原片视频、音乐或预先算好的水流、印色、画面缓存。代码会在临时目录编译，先算本轮绘画与颜料，再算流体、角色和摄影机。完成后自动逐帧解码检查。

准备 Python 3.11、FFmpeg（带 libx264）、ffprobe 和支持 C++17 的 clang++。实测平台为 macOS。程序也提供 Linux 编译入口，尚未在 Linux 验收。建议给输出目录留出 2 GiB 以上可用空间。完整渲染需要持续占用 CPU，进度按帧打印。

```sh
git clone https://github.com/paradisetempleman/ebru-video.git
cd ebru-video
python3.11 -m venv .venv
. .venv/bin/activate
python -m pip install .
ebru doctor --cine
ebru shanhe shanhe.mp4
ebru verify shanhe.mp4
```

已经安装 wheel 时，直接执行最后三条命令。使用技能 ZIP 时，在独立 Python 环境装好脚本开头的依赖，将 `ebru` 换成 `python ebru-video/scripts/ebru.py`。输出文件存在时换新名字。

- 想先验证编译和入水，运行 `ebru shanhe check.mp4 --smoke`。这只会生成 12 帧，不能验收全片。
- 想换锦鲤颜色或调整水花，运行 `ebru shanhe new.mp4 --fish-color "#B93212" --splash 1.1`。
- 想修改题材、笔触和镜头，阅读 [原片工程说明](skills/ebru-video/references/shanhe.md)。画面的几何和动作由专片脚本控制，不同题材需要重新绑定。
- 本版保留 V90 的机位、主要动作、时长和自制素材。旧工程缺少部分中间阶段的生成代码，本次重新实现了鱼跃牵丝、朱砂成印及部分流场衔接，逐像素会有差异。公开文件都不带原片音轨。

## 其他练习场景

以下 JSON 示例可以练习单个动作。它们的构图、精度、渲染方法和《一针山河》不同。复现主片请用上面的命令。

准备 Python 3.10 及以上版本、FFmpeg（含 libx264）和 ffprobe。以下命令适用于 macOS 与 Linux 的常见 shell。建议从 Python 3.11 开始。

```sh
ebru doctor
ebru init river river.json
ebru validate river.json
ebru board river.json board.jpg --grid 512
```

打开分镜图，看针尖有没有先碰到颜料、主峰与远岸之间有没有一段水。然后做小样，再渲染完整影片。

```sh
ebru render river.json preview.mp4 --grid 512 --width 768
ebru render river.json river.mp4
ebru verify river.mp4
```

也可用 [Release](https://github.com/paradisetempleman/ebru-video/releases/latest) 中的 wheel 安装。渲染在 CPU 上完成，不需要云端视频账号。安装依赖需要联网或已有缓存。结果文件存在时请换一个文件名。

| 模板 | 默认输出 | 可以先改什么 |
| --- | --- | --- |
| [river](skills/ebru-video/scripts/ebru_video/examples/river.json) | 1920 × 1080，8 秒，24 fps | 山脊、金河路径、太阳位置、印记 |
| [bloom](skills/ebru-video/scripts/ebru_video/examples/bloom.json) | 1080 × 1920，6 秒，24 fps | 色环、挑瓣方向、花茎与叶片 |
| [voyage](skills/ebru-video/scripts/ebru_video/examples/voyage.json) | 1280 × 720，6 秒，24 fps | 水下颜料、鱼跃落点、竹筏航线、撑篙次数 |

## 从水下跟着一尾锦鲤出水

![绯鳞渡分镜](gallery/voyage.jpg)

```sh
ebru doctor --cine
ebru init voyage lake.json
ebru board lake.json board.jpg --grid 360
ebru still lake.json tail.png --time 2.16 --width 960
```

看完分镜后运行 `ebru render lake.json lake.mp4`。想让鱼向左跃，交换 koi 的 from 和 to，同时把滴墨点挪到新的起跳位置。想看篙尖激起的波纹，把 raft 的 strokes 改为 2，再比较同一时刻的水面。

三个模块都能单独使用。在 macOS 或 Linux 上准备支持 C++17 的 clang++ 或 g++，按需编译。基础模板 river、bloom 无需编译器。详见 [镜头参数与 Python 接口](skills/ebru-video/references/cinema.md)。

<details><summary>看竖版末幅，试着改一支花</summary>

<img src="gallery/bloom.jpg" width="270" alt="一滴朱砂牵出三瓣花与一片叶">

```sh
ebru init bloom flower.json
ebru still flower.json petal.png --time 2.75 --width 540
ebru render flower.json flower.mp4
```

在 flower.json 中把第三次 drag 的终点向左移，再渲染到新文件。保持 seed 与 grid 一致，能更清楚地比较针路带来的变化。

</details>

## 交给 Codex 做下一集

复制整个 [skills/ebru-video](skills/ebru-video) 到自己的 Codex 技能目录，或将 Release 中的技能 ZIP 解压到该目录。默认位置为 `~/.codex/skills`，已设置 CODEX_HOME 时用其下的 skills。如有同名技能请先保留副本。建议用 `python3 -m zipfile -e ebru-video-skill-v0.3.0.zip skills` 解包，避免部分解压程序破坏中文文件名。新会话中调用。

> 用 $ebru-video 先检查《一针山河》的分镜，用 shanhe 完整重绘无声全片，核对 948 帧和鱼跃成印的衔接。

也可以另做简化练习。

> 用 $ebru-video 做一集《潮生》。横版 8 秒，一滴石青被挑成潮头，金色细线回卷成河。用我提供的透明印章 PNG 收尾。先看分镜，再渲染小样，保留 JSON 和验片结果。

技能自带程序。可以直接执行 `python skills/ebru-video/scripts/ebru.py doctor`，也支持 `uv run --python 3.11 skills/ebru-video/scripts/ebru.py doctor`。

## 如何制作系列

- [场景格式和自有 PNG](skills/ebru-video/references/scene.md) 说明五种事件、配色、时间和相机。沿针释放的图案可换成自己的字、城市轮廓或印章。
- [系列制作手册](skills/ebru-video/references/direction.md) 介绍构图、配色和如何分镜。
- [《一针山河》调整记录](skills/ebru-video/references/diagnosis.md) 按时间码整理从针尖抢跑、颜料像布、朱印整块晃动到拉远时水光跳变的复查办法。

工具默认无声。场景可指定一条有权使用的本地混音，自动裁剪或补静音。正式成片、人物和鱼的专用模型、参考视频、书法原件、原曲和商业音源均不在仓库内。

## 实现与边界

[water.py](skills/ebru-video/scripts/ebru_video/water.py) 从方向波谱计算波高、法线和载流，再叠加工具接触引起的余波。[film.py](skills/ebru-video/scripts/ebru_video/film.py) 逐帧搬运预乘颜色与覆盖率，分别计算色根和边缘的响应。[optics.py](skills/ebru-video/scripts/ebru_video/optics.py) 让画面与针尖使用同一投影。[mineral.py](skills/ebru-video/scripts/ebru_video/mineral.py) 提供程序绘制的山形与印记。

这是面向动画的近似解算。grid 控制物理网格，输出分辨率单独设置。放大输出不能替代增加网格细节。公开版提供水下穿越、三维竹筏与撑篙人、重新建模的锦鲤。JSON 练习场景使用简化材质。专片命令有独立的美术素材和渲染流程。保留同一场景、参数和运行环境有助于复现，跨平台不承诺逐字节相同。

## 验证

准备好 C++17 编译器，安装后在仓库根目录运行 `python -m unittest discover -s tests -v`。测试覆盖路径、时序、受力、透明图、竖屏、帧数、音轨和防覆盖。render 自动完整解码并输出 SHA-256。播放流畅度和艺术效果仍需看片判断。

## 开源许可与作品版权

源代码、Codex 技能说明、文档、JSON 示例配置和 CSV 控制表采用 [MIT 许可证](LICENSE)。

**原画、材质图、预览图和成片保留版权。** 这些文件即使随安装包提供，也不适用 MIT 许可证。详见[素材与成片授权范围](ARTWORK.md)。
