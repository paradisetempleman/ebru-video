---
name: ebru-video
description: 为土耳其 Ebru 水纹画、水上中国、油性颜料浮水、针尖引墨、水下出水、三维竹筏与撑篙人、锦鲤鱼跃成印、青绿山水等主题设计和制作本地 Coding Video。适合从一段构想或自有透明图案制作可迭代的程序动画，排查水色、黏连、透视和运镜问题。普通视频调色、剪辑或静态水墨图不必启动。
---

# 水纹画 Coding Video

目标是让观众能从针尖、色带、波光的先后关系，看出是谁推动了颜料。优先交付实际可播放的作品和可改参数的场景。

## 选择入口

- 用户新建系列作品时，用随技能携带的 `scripts/ebru.py`。横版从 `river` 改，竖版从 `bloom` 改。水下、鱼跃或撑篙从 `voyage` 改。每集至少改变主轮廓、动作因果和落款位置中的两项，除非用户明确要同版换色。
- 已有作品先确认用户锁定的镜头、时长、颜色和音轨。只改指定区间时保留原工程，检查上下游引用、镜头连接和首尾关键帧。不要拿内置模板覆盖原片。
- 自定义图案、运针和相机参数见 [场景格式](references/scene.md)。做三维舟人、锦鲤或水下镜头时，先读 [镜头手册](references/cinema.md)，运行 `python "$EB" doctor --cine`。按接触时间配置 shots，按 [系列制作手册](references/direction.md) 检查动作因果。
- 解决局部故障时直接查 [《一针山河》调整记录](references/diagnosis.md)。这里的时间码是案例，按本集动作重新定位。

## 执行

把 EB 指向此 SKILL.md 旁边的脚本绝对路径。已安装命令时可直接运行 `ebru`。需要 Python 3.10 以上、NumPy、SciPy、OpenCV、FFmpeg 与 ffprobe。运行 `python "$EB" doctor`。若只缺 Python 依赖，可在独立环境按 `scripts/ebru.py` 开头的清单安装，或用 `uv run --python 3.11 "$EB" doctor`。首次装依赖需要本地缓存或联网。渲染不需要账号。

在用户项目内新建单集目录，输出用新文件名。下面以横版为例。

```sh
python "$EB" init river scene.json
python "$EB" validate scene.json
python "$EB" board scene.json shots.jpg --grid 512 --count 8
python "$EB" still scene.json detail.png --time 3.4 --grid 640 --width 960
python "$EB" render scene.json draft.mp4 --grid 512 --width 768
python "$EB" render scene.json master.mp4
python "$EB" verify master.mp4
```

1. 先把主题写成能看见的动作，列出时间、针尖位置、颜料变化、镜头、原有声音落点。修改场景后验证。需要篆印、行草、地标时，优先采用用户提供或有权使用的透明 PNG。用真实笔顺分别规划轨迹。
2. 查看起幅、受力峰值、转向、离水后和末幅。检查首帧是否有可辨的主体，画面和岸线之间有没有水。发现遮字、截尖或针未到色已成，先修路径和机位。
3. 用小样检查动作节奏。单独测试黏连、回弹或波面时，固定种子、时间和 grid。改 grid 会改变解算细节。只缩输出宽度可以保留原模拟网格。
4. 复看相同位置的轨迹。按正常速度检查全片，必要时把异常点前后各 6–12 帧做同机位慢放。过渡测量要跟随物体，不用整屏均值替代。修改后从零时刻重新积分，避免截断水流历史。
5. 导出、完整解码并读回结果。记录场景、种子、网格、时长、帧数、文件哈希和未验证项。验证器只证明媒体完整性。无法播放时说明检查范围。根据用户要求交付成片、工程和必要的对照，保持未授权的对外发布关闭。
