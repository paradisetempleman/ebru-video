# Ebru Video · 水纹画 Coding Video

用 JSON 写一支针的路径，让颜色在水面上留下轨迹。这个项目把《一针山河》制作中反复调过的运针、色股回弹、湖面透视和验片方法，整理成一个 **Codex 技能** 和一个 **本地 Python 渲染器**。两者可以分开用。

![金川晓渡，青绿山形、金河与日出](gallery/river.jpg)

[下载横版演示 · 金川晓渡](https://github.com/paradisetempleman/ebru-video/releases/download/v0.1.0/river-1080p.mp4) · [下载竖版演示 · 朱砂入碧](https://github.com/paradisetempleman/ebru-video/releases/download/v0.1.0/bloom-1080p.mp4) · [下载绯鳞渡](https://github.com/paradisetempleman/ebru-video/releases/download/v0.2.0/voyage.mp4) · [最新发布](https://github.com/paradisetempleman/ebru-video/releases/latest)

## 第一支短片

准备 Python 3.10 及以上版本、FFmpeg（含 libx264）和 ffprobe。以下命令适用于 macOS 与 Linux 的常见 shell。建议从 Python 3.11 开始。

```sh
git clone https://github.com/paradisetempleman/ebru-video.git
cd ebru-video
python3.11 -m venv .venv
. .venv/bin/activate
python -m pip install .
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

复制整个 [skills/ebru-video](skills/ebru-video) 到自己的 Codex 技能目录，或将 Release 中的技能 ZIP 解压到该目录。默认位置为 `~/.codex/skills`，已设置 CODEX_HOME 时用其下的 skills。保留已有同名技能，新会话中调用。

> 用 $ebru-video 做一集《潮生》。横版 8 秒，一滴石青被挑成潮头，金色细线回卷成河。用我提供的透明印章 PNG 收尾。先看分镜，再渲染小样，保留 JSON 和验片结果。

技能自带程序。可以直接执行 `python skills/ebru-video/scripts/ebru.py doctor`，也支持 `uv run --python 3.11 skills/ebru-video/scripts/ebru.py doctor`。

## 如何制作系列

- [场景格式和自有 PNG](skills/ebru-video/references/scene.md) 说明五种事件、配色、时间和相机。沿针释放的图案可换成自己的字、城市轮廓或印章。
- [系列制作手册](skills/ebru-video/references/direction.md) 介绍构图、配色和如何分镜。
- [《一针山河》调整记录](skills/ebru-video/references/diagnosis.md) 按时间码整理从针尖抢跑、颜料像布、朱印整块晃动到拉远时水光跳变的复查办法。

工具默认无声。场景可指定一条有权使用的本地混音，自动裁剪或补静音。正式成片、人物和鱼的专用模型、参考视频、书法原件、原曲和商业音源均不在仓库内。

## 实现与边界

[water.py](skills/ebru-video/scripts/ebru_video/water.py) 从方向波谱计算波高、法线和载流，再叠加工具接触引起的余波。[film.py](skills/ebru-video/scripts/ebru_video/film.py) 逐帧搬运预乘颜色与覆盖率，分别计算色根和边缘的响应。[optics.py](skills/ebru-video/scripts/ebru_video/optics.py) 让画面与针尖使用同一投影。[mineral.py](skills/ebru-video/scripts/ebru_video/mineral.py) 提供程序绘制的山形与印记。

这是面向动画的近似解算。grid 控制物理网格，输出分辨率单独设置。放大输出不能替代增加网格细节。公开版提供水下穿越、三维竹筏与撑篙人、重新建模的锦鲤。原片的专属纹理、摄影底图、音轨、书法和朱印编排未打包。保留同一场景、参数和运行环境有助于复现，跨平台不承诺逐字节相同。

## 验证

准备好 C++17 编译器，安装后在仓库根目录运行 `python -m unittest discover -s tests -v`。测试覆盖路径、时序、受力、透明图、竖屏、帧数、音轨和防覆盖。render 自动完整解码并输出 SHA-256。播放流畅度和艺术效果仍需看片判断。

本次发布未指定开源许可。转载、分发或商用前请联系作者。
