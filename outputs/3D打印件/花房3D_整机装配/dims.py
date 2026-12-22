"""
dims.py — 实物实测尺寸的唯一真相源（2026-12-06 建）

为什么要这个文件：桶的尺寸以前在 build_assembly.py / check_base_fit.py / p10_tank_lid.py
各写一遍，而且同一个名字 BUCKET_MOUTH_OD 在两个脚本里值相反（132 vs 124）。
现在所有脚本只从这里 import。

命名规则（按物理意义，不按历史）：
  _ID  内径   _OD  外径   _H  高   _T  厚
  RIM  桶身口沿（桶壁顶端，翻边根部）
  LIP  桶口的加强翻边（从 RIM 向外凸出，是桶口真正最外侧）

所有值为 2026-10-23 卡尺实测，单位 mm。改尺寸只改这里。
"""

# ---------- 1L 打包桶 ----------
BUCKET_BOT_OD = 105.0     # 桶底外径
BUCKET_MOUTH_ID = 120.0   # 桶口内径
BUCKET_RIM_OD = 124.0     # 桶身口沿外径 = 桶壁顶端（翻边根部）
BUCKET_LIP_OD = 132.0     # 加强翻边外径 = 桶口最外侧（盖子裙边套这个）
BUCKET_LIP_H = 6.0        # 翻边高度（未精确实测，手估；裙边高必须 ≤ 它）
BUCKET_H = 127.0          # 桶身总高
BUCKET_BOT_T = 2.0        # 桶底厚（未实测，按侧壁厚推算）
BUCKET_WALL = (BUCKET_RIM_OD - BUCKET_MOUTH_ID) / 2   # 侧壁厚 = 2.0（推算）

# ---------- 底盘桶槽 ----------
TANK_SLOT_D = BUCKET_BOT_OD + 2       # 107：桶槽比桶底大 2mm 余量
TANK_FLOOR_Z = 3.0                    # 底盘桶槽槽底高度

# ---------- 推导量（不要手填） ----------
BUCKET_MOUTH_Z = TANK_FLOOR_Z + BUCKET_H       # 桶口沿高度
WATER_Z = TANK_FLOOR_Z + BUCKET_BOT_T          # 桶内底高度

# ---------- 8×8×8 直筒树脂花盆 ----------
POT_OD = 80.0
POT_SLOT_D = POT_OD + 2             # 82：花盆槽

# ---------- 硅胶管 ----------
TUBE_ID = 8.5
TUBE_OD = 10.0

# ---------- 土壤传感器板（2026-10-19 领导手绘实测） ----------
BOARD_W = 23.0            # 头段宽
BOARD_T = 1.5             # PCB 厚
BOARD_LEN = 87.0          # 含尖头总长
