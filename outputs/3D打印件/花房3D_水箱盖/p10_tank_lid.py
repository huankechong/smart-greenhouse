# -*- coding: utf-8 -*-
"""
花房 Final Project · 第 10 件: 水箱替换盖 (1L 打包桶) 参数化建模 v1
====================================================================
背景: 水箱从 118x90 方盒改为市售 1L PP 打包桶 (圆桶), 浮球开关 P52 (M10/常开)
要垂直装在桶顶 —— 桶原装盖没有安装孔, 故做一块 3D 替换盖, 桶本体不打孔 (可逆)。

商品尺寸 [淘宝官方标注图, 到货复测]:
  商品页标注: 上径 136 / 口内径 120 / 底径 106 / 桶身 104.5 / 含盖高 127 / 满口 1200ml
  ★ 2026-10-23 到货实测（领导量具，优先）: 桶底直径 105 / 桶口内径 120 / 桶身口沿 124 / 桶口最外侧 132
    -> 桶口剖面 = 内壁 φ120 | 桶身口沿 φ124（壁厚 2）| 加强翻边最外 φ132（向外凸 4mm）
       → **盖板压在翻边顶面、裙边套翻边外径 132**。按 124 做盖板会浮空 6.4mm。
       商品页标的 136 与实测 132 接近 → 136 应是含提手座的最大外径。
  ✅ 桶身高 127（实测）。⏳ 仍待实测: **翻边高度**（决定裙边能有多深，暂用 6）

结构 (打印朝向 = 使用朝向翻面, Z0 = 盖顶面贴床):
  · 盖板圆盘  φ138.4 x 4   —— = 凸出环 φ132 + 裙壁 2.8x2 + 隙 0.8  [按 D=132 算，实测后跟随]
  · 裙边环    【两级阶梯】—— 上段内 φ124.8 x 高 5（套桶口上段 φ124，紧配 0.4/边）
                            下段内 φ132.8 x 高 2（套向外凸出的环，紧配 0.4/边）
                            总高 7 = 5 + 2，套满两级台阶
                裙边高必须 <= 翻边高, 否则裙边底会顶在翻边下的台阶上装不进
  · 螺母凸台  外 φ20 x 高 0.8, 环形, 在盖板下面 (桶内侧) —— M10 螺母对角 19.6 < 20,
    螺母整个坐在凸台环面上 = 替代垫片 (2026-10-19 定版: 免垫片方案)
  · 中心孔    φ10.5 (M10 + 0.5) 贯穿凸台+盖板 —— P52 浮球开关杆
  · 水管孔    φ12 (管外径 10 + 2) @ 距中心 22mm 泵侧 (-Y) —— 水管穿盖入桶
  · 过线槽    18×9 腰形 @ 距中心 45mm (−Y, 与水管同侧) —— 水泵 USB 线穿盖出桶
  · 指位缺口  2 x φ26 半圆, 在 ±X 裙边+板缘 —— 开盖抠手

打印: 顶面朝下贴床 (首层整圆), 凸台/裙边朝上竖 printed, 全程无桥无支撑。
装配: 打印件翻面使用 (凸台/裙边朝下), 开关法兰坐盖板上表面。

几何账 (从参数反算, 非目测):
  · 浮球杆尖端 (使用态) = 槽底 3 + 桶高 127 + 板厚 3.5 − 杆长 52 = 81.5 —— 泵顶 44.5
    上方余量 37mm, 不碰泵 [AR42 修正：原 +52 符号反了, 算出桶外 141.5 假余量]
  · 水管孔缘距凸台外缘 7mm, 距裙边内壁 41.4mm —— 均不干涉
  · 浮球环 (φ28) 低点与泵体 XY 重叠但 Z 向隔 30mm —— 不干涉
"""
import os
import sys
import json
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "花房3D_整机装配"))
import dims as _D   # [AR42] 实物尺寸唯一真相源
import numpy as np
import trimesh
from trimesh.creation import cylinder
from trimesh.boolean import union, difference

_HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(_HERE, "..", "花房3D_P0"))
from p0_models import validate, render, contact_sheet          # noqa: E402

OUT = _HERE
STL_DIR = os.path.join(OUT, "STL")
PREVIEW_DIR = os.path.join(OUT, "preview")
os.makedirs(STL_DIR, exist_ok=True)
os.makedirs(PREVIEW_DIR, exist_ok=True)

# ============================================================
# 参数 —— 桶尺寸到货后只改这里
# ============================================================
P10 = {
    # [2026-10-23 到货实测·领导量具] 1L 透明打包桶 —— 实测优先于商品页标注
    #   桶底直径 105 / 桶口内径 120 / 桶身口沿 124 / 桶口最外侧 132 / 桶高 127
    #   桶口有加强翻边（外凸 4mm），盖要压在翻边顶面、裙边套 132
    # ★ 2026-10-24 更正：桶口是【两级台阶】，此前把最外圈当成上段顶面是错的
    #   实测 + 手绘图确认：上段 5mm 外径 φ124；下段向外凸出 2mm（φ124~132 之间，待实测）
    #   => 裙边必须做【两级阶梯】才能咬住；单级 φ132.8 会悬空 4.4mm、咬合为 0
    # [AR42] 实物尺寸从 dims.py 派生（唯一真相源）；配合参数（skirt_clear 等）留本地
    "bucket_rim_od": _D.BUCKET_RIM_OD,   # 上段（桶口最上面那圈）外径
    "bucket_lip_od": _D.BUCKET_LIP_OD,   # 下段凸出环外径
    "lip_upper_h": 5.0,       # 上段高度 [手绘图 5mm]
    "lip_lower_h": 2.0,       # 凸出环高度 [手绘图 2mm]
    #   → 盖板压在【翻边顶面】、裙边套【翻边外径132】；按124做盖板会浮空6.4mm
    "bucket_mouth_id": _D.BUCKET_MOUTH_ID,   # 桶口内径
    "bucket_h": _D.BUCKET_H,                 # 桶身高 —— 只影响浮球杆尖高度与装配图, 不影响盖子本体几何

    # 替换盖
    "skirt_clear": 1.6,         # 裙边内径向隙 (FDM)［2026-11-09：0.8→1.6，实打偏小］
    "skirt_h": 7.0,             # 裙边总高 = 上段5 + 凸出环2（套满两级）
    "skirt_wall": 2.8,          # 裙边壁厚 -> 盖外径 = 132 + 0.8 + 5.6 = 138.4
    "plate_t": 3.5,             # 盖板厚 [2026-10-24: 4->3.5 减重；螺纹咬合 3.5+0.8=4.3mm 够]

    "boss_od": 20.0,            # 螺母凸台外径 (M10 六角对角 19.6 内, 整面承力)
    "boss_h": 0.8,              # 凸台高 = 替代垫片
    "float_hole_d": 10.5,       # 浮球杆孔 = M10 + 0.5

    "tube_hole_d": 12.0,        # 水管孔 (管外径 10 + 2) [2026-10-23 实测管径]
    "tube_off": 22.0,           # 水管孔心距盖心, 泵侧 (-Y) [泵在桶心 -Y 12, 折弯可达]
    "wire_hole_d": 9.0,         # 过线孔槽宽（2026-11-09：USB-A 插头最宽 14.5 → 用 18×9 腰形槽）
    "wire_slot_len": 18.0,      # 过线槽长度（X 向），14.5 宽的插头可斜着穿
    "wire_off": -45.0,          # 过线孔心距盖心 (−Y，与水管同侧，电缆不再横跨盖顶)

    "notch_d": 26.0,            # 指位缺口直径 (抠手)
    "sections": 96,
}


def C(cx, cy, cz, r, h, sections=96):
    m = cylinder(radius=r, height=h, sections=sections)
    m.apply_translation([cx, cy, cz])
    return m


def build_lid(p):
    """打印朝向建模: z=0 为盖顶面(贴床), 凸台/裙边朝上。"""
    flange_d = p["bucket_lip_od"] + p["skirt_clear"] + 2 * p["skirt_wall"]
    skirt_id = p["bucket_lip_od"] + p["skirt_clear"]          # 下段孔（最外）
    upper_id = p["bucket_rim_od"] + p["skirt_clear"]           # 上段孔（φ124.8）
    pt = p["plate_t"]
    hu, hl = p["lip_upper_h"], p["lip_lower_h"]
    body = union([
        C(0, 0, pt / 2, flange_d / 2, pt, p["sections"]),                      # 盖板
        C(0, 0, pt + p["boss_h"] / 2, p["boss_od"] / 2, p["boss_h"], 64),      # 凸台
        C(0, 0, pt + p["skirt_h"] / 2, flange_d / 2, p["skirt_h"], p["sections"]),  # 裙外
    ], engine="manifold")
    # 裙边中空 —— 【两级阶梯】：上段套 φ124（5mm 紧配），下段套凸出环（2mm 紧配）
    # 用明确 z 区间构造，避免"中心+高度"算偏导致阶梯位置错误（2026-10-24 踩过）
    # ⚠️ 上段孔只能从【盖板底面】往下切，绝不能往上切进盖板本体
    #    （2026-10-24 踩过：写成 -2 把盖板中心 φ124.8 全挖空，凸台悬空成两个体）
    z_up0, z_up1 = pt - 0.05, pt + hu         # 只切进盖板 0.05mm 保证布尔连通
    z_lo0, z_lo1 = pt + hu, pt + hu + hl + 2  # 下段孔：z=pt+hu → 穿透裙底
    body = difference([body,
        C(0, 0, (z_up0 + z_up1) / 2, upper_id / 2, z_up1 - z_up0, p["sections"]),
        C(0, 0, (z_lo0 + z_lo1) / 2, skirt_id / 2, z_lo1 - z_lo0, p["sections"]),
    ], engine="manifold")
    # 裙口 45° 导入倒角（2026-11-09）：口部单边放宽 1.4，套桶时不用精对
    def _frustum(r0, r1, z0, h, sections=96):
        a = np.linspace(0, 2*np.pi, sections, endpoint=False)
        v0 = np.stack([r0*np.cos(a), r0*np.sin(a), np.full(sections, z0)], 1)
        v1 = np.stack([r1*np.cos(a), r1*np.sin(a), np.full(sections, z0+h)], 1)
        v = np.vstack([v0, v1, [[0,0,z0],[0,0,z0+h]]])
        f = []
        for i in range(sections):
            j = (i+1) % sections
            f += [[i, j, sections+j], [i, sections+j, sections+i],
                  [2*sections, j, i], [2*sections+1, sections+i, sections+j]]
        return trimesh.Trimesh(vertices=v, faces=f, process=True)
    cham = _frustum(skirt_id/2, skirt_id/2 + 1.4, pt + hu + hl - 1.4, 1.4 + 0.5)
    chal_cut = cham     # 在下面 difference 里一起切

    cuts = [
        C(0, 0, pt / 2, p["float_hole_d"] / 2, pt + 2 * p["boss_h"] + 4, 64),  # 中心浮球孔(贯穿凸台)
        C(0, -p["tube_off"], pt / 2, p["tube_hole_d"] / 2, pt + 4, 64),        # 水管孔
        # 过线孔：腰形槽（两圆 + 中间方块），18 × 9
        C(-(p["wire_slot_len"] - p["wire_hole_d"]) / 2, p["wire_off"], pt / 2,
          p["wire_hole_d"] / 2, pt + 4, 48),
        C(+(p["wire_slot_len"] - p["wire_hole_d"]) / 2, p["wire_off"], pt / 2,
          p["wire_hole_d"] / 2, pt + 4, 48),
        trimesh.creation.box(extents=[p["wire_slot_len"] - p["wire_hole_d"],
                                      p["wire_hole_d"], pt + 4]).apply_translation(
            [0, p["wire_off"], (pt + 4) / 2]),
    ]
    for sx in (-1, 1):                                                          # 指位缺口
        cuts.append(C(sx * flange_d / 2, 0, (pt + p["skirt_h"]) / 2,
                      p["notch_d"] / 2, pt + p["skirt_h"] + 4, 64))
    return difference([body, chal_cut] + cuts, engine="manifold")


def check_geometry(p, mesh):
    """参数反算校验, 任一不过返回非空错误串。"""
    errs = []
    flange_d = p["bucket_lip_od"] + p["skirt_clear"] + 2 * p["skirt_wall"]
    skirt_id = p["bucket_rim_od"] + p["skirt_clear"]      # 用【最窄的上段】做保护区判据（更严）
    # ① M10 螺母 (对角 19.6) 必须整个坐在凸台环内
    if 19.6 > p["boss_od"]:
        errs.append(f"螺母对角 19.6 > 凸台外径 {p['boss_od']}")
    # ② 孔间不干涉
    boss_r, tube_r = p["boss_od"] / 2, p["tube_hole_d"] / 2
    gap_tube_boss = p["tube_off"] - tube_r - boss_r
    if gap_tube_boss < 2.0:
        errs.append(f"水管孔缘距凸台 {gap_tube_boss:.1f} < 2")
    if abs(p["wire_off"]) - p["wire_hole_d"] / 2 - boss_r < 2.0:
        errs.append("过线孔距凸台 < 2")
    # ②b 水管孔与过线孔不粘连
    # [AR42] 建孔坐标：水管孔 y=-tube_off、过线孔 y=wire_off（同侧 -Y）。
    # 原式 abs(wire_off - tube_off) 误按异侧算出 67，真实间距 |−45−(−22)|=23。
    gap_holes = abs(p["wire_off"] + p["tube_off"]) - p["wire_hole_d"] / 2 - p["tube_hole_d"] / 2
    if gap_holes < 6.0:
        errs.append(f"水管孔与过线孔间隙 {gap_holes:.1f} < 6")
    # ③ 所有孔都在裙边内圆里 (含水管孔最远缘)
    if p["tube_off"] + tube_r > skirt_id / 2 - 3.0:
        errs.append("水管孔侵入裙边内壁 3mm 保护区")
    # [AR42] 过线腰形槽比水管孔更靠外（45>22），原漏查；最远缘 = |wire_off| + 槽半长
    wire_reach = abs(p["wire_off"]) + (p["wire_slot_len"] - p["wire_hole_d"]) / 2 + p["wire_hole_d"] / 2
    if wire_reach > skirt_id / 2 - 3.0:
        errs.append(f"过线槽最远缘 {wire_reach:.1f} 侵入裙边内壁 3mm 保护区")
    # ④ 浮球杆尖 vs 泵顶 (使用态, 桶坐底盘槽底 z=3)
    # [AR42] 杆从盖板底面向下伸入桶内（见 build_assembly 浮球杆 z=LID_TOP-26、长 52）。
    # 原式 +52 把杆尖算到桶外（间隙 141.5mm，桶总高才 127），防撞泵断言永真——符号反了。
    pump_top = 3.0 + 1.5 + 3.0 + 30.0 + 7.0                    # 槽底+桶底厚+座+泵体+嘴
    stem_tip = 3.0 + p["bucket_h"] + p["plate_t"] - 52.0       # 槽底+桶身+板厚 − 杆长（向下）
    if stem_tip < pump_top + 5.0:
        errs.append(f"浮球杆尖 z={stem_tip:.1f} 距泵顶 {pump_top:.1f} 余量 <5")
    # ⑤ 产物本体
    if not mesh.is_watertight:
        errs.append("not watertight")
    if len(mesh.split(only_watertight=False)) != 1:
        errs.append("not single body")
    if abs(mesh.bounds[0][2]) > 1e-6:
        errs.append(f"z_min={mesh.bounds[0][2]} != 0")
    return errs, gap_tube_boss, stem_tip - pump_top


def main():
    mesh = build_lid(P10)
    mesh.merge_vertices()
    try:
        mesh.update_faces(mesh.nondegenerate_faces())
    except Exception:
        pass
    mesh.fix_normals()
    rep = validate(mesh, "10_tank_lid | 水箱替换盖")
    errs, gap_tb, gap_pump = check_geometry(P10, mesh)

    stl = os.path.join(STL_DIR, "10_tank_lid_v1.stl")
    mesh.export(stl)
    rep["stl"] = stl

    png = os.path.join(PREVIEW_DIR, "10_tank_lid.png")
    contact_sheet(mesh, "10_tank_lid  水箱替换盖 (1L 桶 · P52 浮球 · 顶面朝下打印)", png)
    rep["preview"] = png
    rep["geometry_checks"] = {
        "水管孔缘-凸台间隙": round(gap_tb, 1),
        "浮球杆尖-泵顶间隙": round(gap_pump, 1),
        "errors": errs,
    }
    with open(os.path.join(OUT, "check_report.json"), "w", encoding="utf-8") as f:
        json.dump([rep], f, ensure_ascii=False, indent=1)

    print(json.dumps(rep, ensure_ascii=False, indent=1))
    if errs:
        print("\n!! 几何校验未过:")
        for e in errs:
            print("   !! " + e)
        sys.exit(1)
    print("\nOK  watertight 单体 z0, 几何校验全过 ->", stl)


if __name__ == "__main__":
    main()
