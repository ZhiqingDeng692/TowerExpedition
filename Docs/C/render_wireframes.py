"""Render the C-module layout proposal. Requires Pillow and a local CJK font.

AI-generated preparation utility; see README.md for the conversation record.
No external artwork or font file is bundled with the output.
Usage: python Docs/C/render_wireframes.py [--font path/to/font.ttf]
"""

import argparse
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont


parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--font", default="C:/Windows/Fonts/msyh.ttc")
args = parser.parse_args()
font_path = Path(args.font)
if not font_path.is_file():
    parser.error("Choose a local Chinese font with --font.")

OUT = Path(__file__).resolve().parent
INK = "#233342"
MUTED = "#526477"
LINE = "#CAD4DC"
TEAL = "#147D78"
PALE = "#E9F4F1"
ORANGE = "#A35024"
PAPER = "#FFFFFF"
BG = "#F4F6F8"
im = Image.new("RGB", (1600, 1460), BG)
d = ImageDraw.Draw(im)
fonts = {size: ImageFont.truetype(str(font_path), size) for size in (18, 20, 22, 24, 28, 32, 38)}


def text(x, y, value, size=24, color=INK):
    d.text((x, y), value, font=fonts[size], fill=color)


def box(x, y, w, h, fill=PAPER, outline=LINE, radius=12):
    d.rounded_rectangle((x, y, x + w, y + h), radius, fill=fill, outline=outline, width=2)


def button(x, y, w, label, active=False, disabled=False):
    box(x, y, w, 46, PALE if active else BG, TEAL if active else LINE, 8)
    width = d.textlength(label, font=fonts[22])
    text(x + (w - width) / 2, y + 7, label, 22, MUTED if disabled else TEAL if active else INK)


def screen(x, y, w, h, title, note):
    box(x, y, w, h)
    text(x + 24, y + 16, title, 28)
    text(x + 24, y + 57, note, 20, MUTED)
    d.line((x + 24, y + 94, x + w - 24, y + 94), fill=LINE, width=2)


def node(cx, cy, title, state):
    selected = state == "可选"
    d.ellipse((cx - 21, cy - 21, cx + 21, cy + 21), fill=PALE if selected else BG,
              outline=TEAL if selected else LINE, width=3)
    text(cx - d.textlength(title, font=fonts[22]) / 2, cy + 28, title, 22)
    text(cx - d.textlength(state, font=fonts[18]) / 2, cy + 58, state, 18, TEAL if selected else MUTED)


text(40, 28, "尖塔远征  /  C 部分页面草图", 38)
text(42, 82, "布局与交互提案 · 所有数值为示例 · 原创几何占位，无需先找人物动画", 22, MUTED)

# The two supporting screens share the same visual hierarchy.
screen(40, 130, 740, 470, "01  地图", "显示进度，只允许进入可达节点")
text(68, 240, "第一章     生命 62/80     永久牌组 10 张", 22)
edges = [(130, 375, 295, 310), (130, 375, 295, 425),
         (295, 310, 480, 375), (295, 425, 480, 375), (480, 375, 670, 375)]
for edge in edges:
    d.line(edge, fill=LINE, width=3)
node(130, 375, "起点", "已完成")
node(295, 310, "普通战斗 A", "可选")
node(295, 425, "普通战斗 B", "可选")
node(480, 375, "汇合战斗", "锁定")
node(670, 375, "首领", "锁定")
button(68, 534, 190, "选择路线后进入", active=True)
text(282, 543, "不可跳关或重复领取奖励", 20, MUTED)

screen(820, 130, 740, 470, "03  战后奖励", "展示候选卡牌，确认后写入永久牌组")
for x, name, cost, effect in [(850, "重击", "2", "造成伤害"),
                              (1080, "铁壁", "1", "获得护盾"),
                              (1310, "毒刃", "1", "附加中毒")]:
    box(x, 246, 210, 220, PALE if name == "铁壁" else BG,
        TEAL if name == "铁壁" else LINE)
    text(x + 16, 260, "费用 " + cost, 20, MUTED)
    text(x + 16, 300, name, 28)
    d.line((x + 16, 352, x + 192, 352), fill=LINE, width=2)
    text(x + 16, 375, effect, 22)
    text(x + 16, 420, "内容由 B 确认", 18, MUTED)
button(850, 496, 210, "确认选择", active=True)
text(1085, 503, "牌组 10 → 11 张", 24, TEAL)
text(850, 556, "跳过规则待确认；同一奖励只领取一次", 20, MUTED)

text(40, 637, "单机：地图 → 战斗 → 普通胜利选牌 → 地图；首领胜利或失败 → D 的结算", 24)
text(40, 678, "联机：由 D 的房间进入同一战斗界面，操作经适配层提交，按权威状态刷新", 22, MUTED)

# Battle screen uses a wide stage, a clear prompt row, and a separate hand area.
screen(40, 730, 1520, 670, "02  战斗", "第一章 / 普通战斗 A        回合 2 · 你的回合        遗物：守护徽章 / 荆棘之戒")

def fighter(cx, top, name, hp, state, color):
    d.ellipse((cx - 28, top, cx + 28, top + 56), fill=color)
    d.polygon([(cx, top + 43), (cx - 50, top + 132), (cx + 50, top + 132)], fill=color)
    text(cx - 85, top + 148, name, 24)
    box(cx - 90, top + 189, 190, 12, BG, LINE, 5)
    current_hp, max_hp = (int(v.strip()) for v in hp.replace("生命 ", "").split("/"))
    bar_end = cx - 89 + round(188 * current_hp / max_hp)
    d.rounded_rectangle((cx - 89, top + 190, bar_end, top + 200), 4, fill=TEAL)
    text(cx - 90, top + 211, hp, 22)
    text(cx - 90, top + 245, state, 20, MUTED)

fighter(225, 844, "玩家 · 战士", "生命 62 / 80", "护盾 5  |  中毒 0", "#608F9A")
box(388, 883, 195, 195, BG, LINE)
text(410, 925, "联机队友预留", 22, MUTED)
text(410, 967, "公开状态", 20, MUTED)
text(410, 1000, "等待 / 行动者", 20, MUTED)
text(807, 831, "意图：攻击 8", 24, ORANGE)
fighter(900, 861, "敌人 · 史莱姆", "生命 22 / 30", "护盾 0  |  中毒 2", "#7FA48A")
text(1177, 831, "意图：获得护盾 6", 24, ORANGE)
fighter(1270, 861, "敌人 · 哥布林", "生命 35 / 35", "护盾 0  |  中毒 0", "#A18B74")

d.line((68, 1176, 1532, 1176), fill=LINE, width=2)
text(68, 1137, "操作提示：已选择攻击牌，请点击一个合法敌人；Esc 取消", 22, TEAL)
text(68, 1190, "能量  3 / 3", 28, TEAL)
text(68, 1240, "抽牌堆 5", 22)
text(68, 1278, "弃牌堆 0", 22)
text(68, 1345, "日志：回合开始 → 恢复能量 → 抽牌 5 张", 20, MUTED)
for i, (name, desc) in enumerate([("打击", "伤害 6"), ("防御", "护盾 5"),
                                 ("重击", "伤害 12"), ("防御", "护盾 5"), ("打击", "伤害 6")]):
    x = 340 + i * 190
    selected = i == 0
    y = 1190 if selected else 1203
    box(x, y, 170, 132, PALE if selected else BG, TEAL if selected else LINE, 10)
    text(x + 14, y + 10, "2 费" if name == "重击" else "1 费", 20, MUTED)
    text(x + 14, y + 45, name, 28)
    text(x + 14, y + 90, desc, 22)
button(1330, 1210, 190, "结束回合", active=True)
text(1330, 1280, "等待响应时禁用", 20, MUTED)

im.save(OUT / "wireframes.png")
im.crop((40, 730, 1560, 1400)).save(OUT / "battle-wireframe.png")
print("Rendered wireframes.png and battle-wireframe.png")
