---
spec: workbuddy/hardware-spec
spec_version: "1.0.0"
project: foc双驱
board: 【FOC】无刷电机驱动器 ODrive AP1.0-DRV8303 版（copy）
mcu: STM32F405VGT6
gate_driver: DRV8303 x2
channels: 2
bus_voltage_v: 24
copper_layers: 4
components: 229
nets: 181
source_file: "D:/work/application/SZJLC/projects_data/projects/foc双驱.eprj2"
machine_readable: ./foc双驱.hardware.json
generated_at: 2026-12-08T15:32:35+08:00
---

# foc双驱 —— 硬件规格说明（机器可读）

> 本文件是 `foc双驱.eprj2`（嘉立创EDA专业版工程库）的**结构化摘要**。
> 需要精确数据时请直接读同目录的 `foc双驱.hardware.json`，**不必再解析原始 .eprj2**。
> 全部数字均从设计数据（网表 / 器件属性 / PCB 叠层）程序化提取，未人工誊写。

## 0. 给 AI 的读取指引

| 想知道什么 | 从 JSON 取 |
|---|---|
| 工程身份、版本、来源 | `$.project`、`$.source` |
| 有几张图纸 / 几块 PCB | `$.documents` |
| 板层、叠层、板厚 | `$.board.layer_stack`、`$.board.stackup` |
| 某个引脚接什么 | `$.pinmaps.U3[]`、`$.pinmaps.U7[]`（键 `pin`/`name`/`net`） |
| 某个网络连了谁 | `$.nets["M0_SH_A"].members[]`（`ref` + `pad`） |
| 电源怎么走 | `$.power_tree` |
| 某个料用什么 | `$.bom[]`（`value`/`mpn`/`lcsc`/`package`/`refs`） |
| 有什么坑 | `$.issues` |

**一句话结论**：4 层板、双通道（M0/M1）BLDC 驱动器；STM32F405VGT6 主控，两片 DRV8303 各驱动一组 3 相 H 桥（KNY3406C ×6），B/C 相各串 0.5 mΩ 采样电阻做双电阻电流采样，A 相源极直接回 PGND；24 V 母线经两路 TPS54160 降压出 5 V / 12 V，再由 RT9193 与 LP5907 分别出数字 3.3 V（VCC）与模拟 3.3 V（AVCC）；带制动斩波（Q14/Q15 + 外挂铝基板耗散电阻）、CAN、USB-Type-C、SWD、编码器接口与 1.14″ TFT。

## 1. 溯源与版本

| 项 | 值 |
|---|---|
| 工程文件 | `D:/work/application/SZJLC/projects_data/projects/foc双驱.eprj2` |
| 文件格式 | SQLite 3 / 嘉立创EDA专业版 工程库(.eprj2) |
| 文件大小 / SHA256 | 3674112 B / `aa4d064c2b2d636f9fad7be22d3ff844…` |
| 编辑器版本 | 4.1.126（文档 editVersion 4.1.117） |
| 工程 UUID | `0a73106d62b16e159ec0949b9ae757f5f254527a43b7fbed4fc2c9663c782068` |
| 板卡 UUID | `3e4e5d87c113e90e` |
| 原理图 UUID | `240b9c508235f5e1` |
| 分支 | `main`（`5d64f216f18d437892084f3cbb9d4c2a`，父分支 `start`） |
| 工程创建 / 更新 | 2026-12-04 01:42:43 / 2026-12-04 09:42:44 |
| 设计版本时间戳 | 1796348555936 → 2026-12-04T09:42:35.936+08:00 |
| 图框信息 | 项目名 `Controller`，REV `0.1.1`，日期 `2021-01-14`，绘制 `矛盾聚合体`，公司 `信标电子工作室` |

**数据来源说明**：`.eprj2` 内部是 SQLite 库，设计内容存放在 `history_data.dataStr` 的 **AES-128-GCM 加密 + gzip 快照**中（密钥为 `project_history_*.key`，明文结构为 `iv||ciphertext||tag`）。本次明文设计流取自同工程自动备份
`D:/work/application/SZJLC/projects_data/projects/foc双驱_backup/foc双驱_2026-12-05-18-47.epro2` 内的 `foc双驱.epru`（17605011 B 明文），再用下述规则解析，与库内 `project_structures` 的板/图/PCB 清单完全一致。

## 2. 文档树

| 类型 | 名称 | UUID | 内容 |
|---|---|---|---|
| board | 【FOC】无刷电机驱动器ODrive AP1.0-DRV8303版 copy | `3e4e5d87c113e90e` | — |
| schematic | 【FOC】无刷电机驱动器ODrive AP1.0-DRV8303版 copy | `240b9c508235f5e1` | 4 张图纸 |
| sch_sheet | AUX copy | `30968987fbc1647d` | 符号 14 / 导线 20 |
| sch_sheet | Main copy | `8fa31840ba825b92` | 符号 103 / 导线 276 |
| sch_sheet | M0_Motor copy | `bbbca101b360e299` | 符号 59 / 导线 115 |
| sch_sheet | M1_Motor copy | `9e364700c984f124` | 符号 59 / 导线 115 |
| pcb | 1-PCB_PCB 拼板 copy | `52caa9452ee66dee` | 4 层 / 229 元件 / 431 焊盘 / 422 过孔（拼板 2-up） |
| pcb | 2-PCB_PCB copy | `6e495d90e2f821fd` | 4 层 / 229 元件 / 431 焊盘 / 422 过孔 |
| pcb | 3-PCB_铝基板功率耗散电阻 copy | `4c6d574bd7320452` | 2 层 / 1 元件 / 6 焊盘 / 1 过孔 |
| pcb | 4-PCB_铝基板功率耗散电阻_第二类型 copy | `a14ef34ce1cdeb05` | 2 层 / 1 元件 / 6 焊盘 / 1 过孔 |

### 图纸分工

| 图纸 | 主要位号 | 职责 |
|---|---|---|
| AUX copy | U11(LM5109B)、Q14/Q15、D5、C86/C87、R63/R64/R65/R66、RT3 | 制动斩波：12 V 供电的栅极驱动 + 半桥，斩波 RES1 上的外挂耗散电阻；AUX 温度 |
| Main copy | U3、U1(Flash)、U2(CH340K)、U4(SN65HVD232)、U5/U6(LDO)、USBC1、P2、TFT1/P1、KEY、SW1、X1、CN1-CN6、H1/H2 | 主控、USB 转串口、CAN、3.3 V 电源、人机接口（TFT + 五向键）、扩展排针、电源入口 |
| M0_Motor copy | U7(DRV8303)、Q2-Q7、R40/R41、U10(TPS54160)+L2(5 V buck)、RT1、CN7、H8 | 电机 0 功率级 + 电流采样 + 5 V 降压 |
| M1_Motor copy | U9(DRV8303)、Q8-Q13、R61/R62、U8(TPS54160)+L1(12 V buck)、RT2、CN8、H9 | 电机 1 功率级 + 电流采样 + 12 V 降压 |

## 3. 板级参数

| 项 | 值 |
|---|---|
| 铜层数 | 4（Top / Inner1 / Inner2 / Bottom） |
| 叠层总厚 | 3.545 mm（FR4，εr=3.3，tanδ=0.02） |
| 板外形 | ≈90.0 × 56.0 mm（焊盘/过孔包络；板框层只有标注线，实际外形略大） |
| 拼板 | 2 行 × 1 列，间距 7.874 mm，带邮票孔（仅 `1-PCB_PCB 拼板`） |
| 元件 / 网络 / 焊盘 / 过孔 | 229 / 181 / 431 / 422 |
| 走线段 / 铺铜 | 3038 / 16 |
| 过孔规格（直径/孔径 mil） | 20/12 ×397，24/12 ×25 |

叠层（FR4，介质 εr=3.3 / tanδ=0.02；EDA 叠层表合计厚度 3.545 mm，逐层明细见 JSON `$.board.stackup`）：

| 层序 | 层名 | 用途 |
|---|---|---|
| L1 | Top Layer | 信号 + 功率走线；铺铜 GND 与 6 个相节点（M0/M1_SH_A/B/C） |
| L2 | Inner1 | 平面层：VCC、DCBUS |
| L3 | Inner2 | 平面层：GND、DCBUS |
| L4 | Bottom Layer | 信号 + 功率走线；铺铜 PGND、GND、RES1 |

铺铜网络：DCBUS、GND、M0_SH_A、M0_SH_B、M0_SH_C、M1_SH_A、M1_SH_B、M1_SH_C、PGND、RES1、VCC

## 4. 电源树

```
USB-C (USBC1) ──F1 0.12A PTC──D1 SS34──┐
                                        ├──► 5V ──U5 RT9193──► VCC 3.3V(数字)
DCBUS 24V ──H2 XT30──┬──U10 TPS54160+L2 22µH+D4──► 5V
   │  (D2 SMBJ36CA)  └──U8  TPS54160+L1 120µH+D3──► 12V ──U11 LM5109B(制动斩波栅驱)
   │                                                        └──U6 LP5907──► AVCC 3.3V(模拟)
   ├──U7/U9 DRV8303 PVDD
   ├──Q2/Q3/Q4 与 Q8/Q9/Q10 高侧漏极
   └──Q14 制动斩波高侧
RES1（制动半桥中点）──► 外部铝基板功率耗散电阻 ──► GND
```

| 轨 | 标称 | 来源 | 负载 |
|---|---|---|---|
| DCBUS | 24 | XT30U-M (H2) 外部母线 | U7 PVDD、U9 PVDD、U10 VIN (→5V buck)、U8 VIN (→12V buck)、Q2-Q4/Q8-Q10 高侧漏极、Q14 制动斩波 |
| 12V | 12 | U8 TPS54160 + L1 120uH + D3 SS34 | U11 LM5109B VDD、C60/C87 |
| 5V | 5 | U10 TPS54160 + L2 22uH + D4 SS34；或 USB-C VUSB 经 F1+D1 反灌 | U5 RT9193 IN、U6 LP5907 IN、CN3/CN5/P2 外部 5V、TP5 |
| VCC | 3.3 | U5 RT9193-33GB (5V→3.3V) | U3 数字电源、U1/U2/U4、U7/U9 VDD_SPI、CN2/CN4/CN6/P1/TFT1、KEY 上拉、X1 有源晶振 |
| AVCC | 3.3 | U6 LP5907-3.3 (5V→3.3V 模拟) | U3 VDDA/VREF+、U7/U9 REF、RT1/RT2/RT3 NTC 分压 |
| GVDD / GVDD2 | — | DRV8303 内部电荷泵 | U7/U9 栅极驱动 |
| PGND | 0 | 功率地 | 低侧 MOSFET 源极(A相直接/B/C经采样电阻)、输入端子 H2 |
| RES1 | — | Q14/Q15 制动半桥中点 | 外部铝基板功率耗散电阻(接 GND) |

## 5. 双通道功率级

| 项 | M0（电机 0） | M1（电机 1） |
|---|---|---|
| gate_driver | U7 DRV8303 | U9 DRV8303 |
| spi_cs | M0_NCS | M1_NCS |
| high_side | A=Q2；B=Q3；C=Q4 | A=Q8；B=Q9；C=Q10 |
| low_side | A=Q5；B=Q6；C=Q7 | A=Q11；B=Q12；C=Q13 |
| phase_nodes | A=M0_SH_A；B=M0_SH_B；C=M0_SH_C | A=M1_SH_A；B=M1_SH_B；C=M1_SH_C |
| pwm_nets | AH=M0_AH；BH=M0_BH；CH=M0_CH；AL=M0_AL；BL=M0_BL；CL=M0_CL | AH=M1_AH；BH=M1_BH；CH=M1_CH；AL=M1_AL；BL=M1_BL；CL=M1_CL |
| gate_nets | AH=M0_GH_A；BH=M0_GH_B；CH=M0_GH_C；AL=M0_GL_A；BL=M0_GL_B；CL=M0_GL_C | AH=M1_GH_A；BH=M1_GH_B；CH=M1_GH_C；AL=M1_GL_A；BL=M1_GL_B；CL=M1_GL_C |
| shunts | B=R40 0.5mΩ (M0_SN1)；C=R41 0.5mΩ (M0_SN2) | B=R61 0.5mΩ (M1_SN1)；C=R62 0.5mΩ (M1_SN2) |
| current_sense | SO1=M0_SO1 → PC0；SO2=M0_SO2 → PC1 | SO1=M1_SO1 → PC3；SO2=M1_SO2 → PC2 |
| temp | RT1 10k NTC → M0_TEMP (PC5) | RT2 10k NTC → M1_TEMP (PA4) |
| encoder | CN7 (A/B/Z) | CN8 (A/B/Z) |
| motor_terminal | H8 MR30-M | H9 MR30-M |

- 电流采样拓扑：**A 相低侧源极直连 PGND（无采样电阻），B/C 相低侧源极各经 0.5 mΩ/2512 采样电阻（M0: R40/R41，M1: R61/R62）回到 PGND**；DRV8303 内部放大器输出 SO1/SO2，经 22 Ω（R28/R29、R49/R50）+ RC 滤波进 MCU ADC。放大器增益由 SPI 寄存器配置（DRV8303 支持 10/20/40/80 V/V）。
- 死区：DRV8303 `DTC` 脚经 18 kΩ（M0: R26，M1: R47）接地设定硬件死区。
- 栅极：DRV8303 的 GH_x/GL_x 经 **2.2 Ω** 串联电阻到 MOSFET 栅极（高侧 R30-R32 / R51-R53，低侧 R36-R38 / R57-R59）；`EN_GATE`(PB12) 同时使能两片驱动。
- 制动：PB10/PB11 → LM5109B(U11) → Q14/Q15 半桥斩波 RES1 上的外挂耗散电阻。

## 6. MCU 引脚映射（U3 = STM32F405VGT6，LQFP100）

| Pin | 引脚名 | 网络 |
|---|---|---|
| 1 | PE2 | `SW_D` |
| 2 | PE3 | `SW_R` |
| 3 | PE4 | `SW_U` |
| 4 | PE5 | `SW_L` |
| 5 | PE6 | `SW_KEY` |
| 6 | VBAT | `VCC` |
| 7 | PC13 | `M0_NCS` |
| 8 | PC14-OSC32_IN(PC14) | `M1_NCS` |
| 9 | PC15-OSC32_OUT(PC15) | `M1_ENC_Z` |
| 10 | VSS | `GND` |
| 11 | VDD | `VCC` |
| 12 | PH0-OSC_IN(PH0) | `U3_12` |
| 13 | PH1-OSC_OUT(PH1) | · |
| 14 | NRST | `NRST` |
| 15 | PC0 | `M0_SO1` |
| 16 | PC1 | `M0_SO2` |
| 17 | PC2 | `M1_SO2` |
| 18 | PC3 | `M1_SO1` |
| 19 | VDD | `VCC` |
| 20 | VSSA | `GND` |
| 21 | VREF+ | `AVCC` |
| 22 | VDDA | `AVCC` |
| 23 | PA0-WKUP(PA0) | `GPIO_1` |
| 24 | PA1 | `GPIO_2` |
| 25 | PA2 | `GPIO_3` |
| 26 | PA3 | `GPIO_4` |
| 27 | VSS | `GND` |
| 28 | VDD | `VCC` |
| 29 | PA4 | `M1_TEMP` |
| 30 | PA5 | `AUX_TEMP` |
| 31 | PA6 | `VBUS_S` |
| 32 | PA7 | `M1_AL` |
| 33 | PC4 | `GPIO_5` |
| 34 | PC5 | `M0_TEMP` |
| 35 | PB0 | `M1_BL` |
| 36 | PB1 | `M1_CL` |
| 37 | PB2-BOOT1(PB2) | `GPIO_6` |
| 38 | PE7 | `FLASH_NCS` |
| 39 | PE8 | · |
| 40 | PE9 | `SRC_DC` |
| 41 | PE10 | `SRC_RES` |
| 42 | PE11 | `SRC_CS` |
| 43 | PE12 | `SRC_SCL` |
| 44 | PE13 | · |
| 45 | PE14 | `SRC_SDA` |
| 46 | PE15 | `SRC_BL` |
| 47 | PB10 | `AUX_L` |
| 48 | PB11 | `AUX_H` |
| 49 | VCAP_1 | `U3_49` |
| 50 | VDD | `VCC` |
| 51 | PB12 | `EN_GATE` |
| 52 | PB13 | `M0_AL` |
| 53 | PB14 | `M0_BL` |
| 54 | PB15 | `M0_CL` |
| 55 | PD8 | · |
| 56 | PD9 | · |
| 57 | PD10 | · |
| 58 | PD11 | · |
| 59 | PD12 | · |
| 60 | PD13 | · |
| 61 | PD14 | · |
| 62 | PD15 | · |
| 63 | PC6 | `M1_AH` |
| 64 | PC7 | `M1_BH` |
| 65 | PC8 | `M1_CH` |
| 66 | PC9 | `M0_ENC_Z` |
| 67 | PA8 | `M0_AH` |
| 68 | PA9 | `M0_BH` |
| 69 | PA10 | `M0_CH` |
| 70 | PA11 | `USB_DM` |
| 71 | PA12 | `USB_DP` |
| 72 | PA13(JTMS-SWDIO) | `SWDIO` |
| 73 | VCAP_2 | `U3_73` |
| 74 | VSS | `GND` |
| 75 | VDD | `VCC` |
| 76 | PA14(JTCK-SWCLK) | `SWCLK` |
| 77 | PA15(JTDI) | `GPIO_7` |
| 78 | PC10 | `SPI_SCK` |
| 79 | PC11 | `SPI_MISO` |
| 80 | PC12 | `SPI_MOSI` |
| 81 | PD0 | · |
| 82 | PD1 | · |
| 83 | PD2 | `NFAULT` |
| 84 | PD3 | · |
| 85 | PD4 | · |
| 86 | PD5 | · |
| 87 | PD6 | · |
| 88 | PD7 | · |
| 89 | PB3(JTDOTRACESWO) | `GPIO_8` |
| 90 | PB4(NJTRST) | `M0_ENC_A` |
| 91 | PB5 | `M0_ENC_B` |
| 92 | PB6 | `M1_ENC_A` |
| 93 | PB7 | `M1_ENC_B` |
| 94 | BOOT0 | `BOOT0` |
| 95 | PB8 | `CAN_R` |
| 96 | PB9 | `CAN_D` |
| 97 | PE0 | · |
| 98 | PE1 | · |
| 99 | VSS | `GND` |
| 100 | VDD | `VCC` |

## 7. 接口与连接器

| 位号 | 型号/值 | 封装 | 引脚→网络 |
|---|---|---|---|
| H1 | GP26-2520WV-4P | HDR-TH_4P-P2.54-V-F-R1-C4 | 1=VCC; 2=SWDIO; 3=SWCLK; 4=GND |
| H2 | XT30U-M | XT30U-M | 1=PGND; 2=DCBUS |
| H8 | MR30-M | MR30-M | 1=M0_SH_A; 2=M0_SH_B; 3=M0_SH_C |
| H9 | MR30-M | MR30-M | 1=M1_SH_A; 2=M1_SH_B; 3=M1_SH_C |
| CN1 | XH2.54-2P | CONN-SMD_2.54-2P-WT | 0=GND; 1=CAN_H; 2=CAN_L |
| CN2 | M1010RS-04P | CONN-SMD_M1010RS-04P | 1=VCC; 2=_GPIO_2; 3=_GPIO_1; 4=GND; 5=GND; 6=GND |
| CN3 | XH2.54-4P | CONN-SMD_2.54-4P-WT | 0=GND; 1=5V; 2=_GPIO_3; 3=_GPIO_7; 4=GND |
| CN4 | M1010RS-06P | CONN-SMD_M1010RS-06P | 1=VCC; 2=_GPIO_5; 3=SPI_SCK; 4=SPI_MISO; 5=SPI_MOSI; 6=GND; 7=GND; 8=GND |
| CN5 | XH2.54-4P | CONN-SMD_2.54-4P-WT | 0=GND; 1=5V; 2=_GPIO_4; 3=_GPIO_8; 4=GND |
| CN6 | M1010RS-06P | CONN-SMD_M1010RS-06P | 1=VCC; 2=_GPIO_6; 3=SPI_SCK; 4=SPI_MISO; 5=SPI_MOSI; 6=GND; 7=GND; 8=GND |
| CN7 | M1010RS-05P | CONN-SMD_M1010RS-05P | 1=CN7_1; 2=M0_ENC_A; 3=M0_ENC_B; 4=M0_ENC_Z; 5=GND |
| CN8 | M1010RS-05P | CONN-SMD_M1010RS-05P | 1=CN8_1; 2=M1_ENC_A; 3=M1_ENC_B; 4=M1_ENC_Z; 5=GND |
| P1 | FPC 0.5MM 8P 上接 | FPC-SMD_8P-P0.50_LSXJ-H2.0-8P | 1=SRC_LEDA; 2=GND; 3=SRC_RES; 4=SRC_DC; 5=SRC_SDA; 6=SRC_SCL; 7=VCC; 8=SRC_CS; 9=GND; 10=GND |
| P2 | ART-Pi -P1扩展引脚 | MY_HDR-TH_40P-P2.54-V-M-R2-C20-S2.54 | 2=5V; 4=5V; 6=GND; 7=_GPIO_6; 8=_GPIO_2; 9=GND; 10=_GPIO_1; 11=NRST; 12=_GPIO_3; 14=GND; 16=_GPIO_4; 18=_GPIO_5; 20=GND; 22=_GPIO_7; 24=_GPIO_8; 25=GND; 30=GND; 34=GND; 39=GND |
| TFT1 | 焊接式_TFT_1.14_135x240_13pin | 焊接式_TFT_1.14_135X240_13PIN | 3=SRC_SDA; 4=SRC_SCL; 5=SRC_DC; 6=SRC_RES; 7=SRC_CS; 8=GND; 10=VCC; 11=SRC_LEDA; 12=VCC; 13=GND |
| USBC1 | TYPE-C-31-M-12 | USB-C_SMD-TYPE-C-31-M-12 | 0=GND; A1=GND; A12=GND; A4=VUSB; A6=USBC1_A6; A7=USBC1_A7; A9=VUSB; B1=GND; B12=GND; B4=VUSB; B6=_USB_DP; B7=_USB_DM; B9=VUSB |
| KEY | 75H6五向开关 | SW-SMD_TM-4175-B-B | 1=SW_L; 2=SW_KEY; 3=SW_D; 4=SW_U; 5=VCC; 6=SW_R; 7=GND; 8=GND |
| SW1 | TS-1088R-02026 | SW-SMD_L3.9-W3.0-P4.45 | 1=GND; 2=NRST |
| X1 | 8MHz | OSC-SMD_4P-L2.5-W2.0-BL | 2=GND; 3=X1_3; 4=VCC |

其他：`TP1=EN_GATE`、`TP2=NFAULT`、`TP3=VCC`、`TP4=AVCC`、`TP5=5V`、`TP7~TP10=GND`；`LED1`(蓝)/`LED2`(红，接 NFAULT)、`F1` USB 输入自恢复保险、`RT1/RT2/RT3` 为 10 kΩ NTC（M0/M1/AUX 温度）、`X1` 8 MHz 有源晶振（HSE BYPASS）、`H3~H7` 为丝印 LOGO（ODrive/OSHW/ART-Pi/量产型/LCEDA，无焊盘）。

## 8. 网表索引（共 181 个网络，全量见 JSON）

| 类别 | 网络 | 焊盘数 |
|---|---|---|
| 电源与控制 | `DCBUS` | 51 |
| 电源与控制 | `PGND` | 40 |
| 电源与控制 | `GND` | 142 |
| 电源与控制 | `VCC` | 48 |
| 电源与控制 | `AVCC` | 11 |
| 电源与控制 | `5V` | 18 |
| 电源与控制 | `12V` | 6 |
| 电源与控制 | `RES1` | 9 |
| 电源与控制 | `VUSB` | 5 |
| 电源与控制 | `GVDD` | 2 |
| 电源与控制 | `GVDD2` | 2 |
| 电源与控制 | `EN_GATE` | 4 |
| 电源与控制 | `NFAULT` | 5 |
| 电源与控制 | `BOOT0` | 2 |
| 电源与控制 | `NRST` | 5 |
| 电机与信号 | `M0_SH_A` | 10 |
| 电机与信号 | `M0_SH_B` | 10 |
| 电机与信号 | `M0_SH_C` | 10 |
| 电机与信号 | `M1_SH_A` | 10 |
| 电机与信号 | `M1_SH_B` | 10 |
| 电机与信号 | `M1_SH_C` | 10 |
| 电机与信号 | `M0_SN1` | 6 |
| 电机与信号 | `M0_SN2` | 6 |
| 电机与信号 | `M1_SN1` | 6 |
| 电机与信号 | `M1_SN2` | 6 |
| 电机与信号 | `SPI_MISO` | 6 |
| 电机与信号 | `SPI_MOSI` | 6 |
| 电机与信号 | `SPI_SCK` | 6 |
| 电机与信号 | `M0_ENC_A` | 4 |
| 电机与信号 | `M0_ENC_B` | 4 |
| 电机与信号 | `M0_ENC_Z` | 4 |
| 电机与信号 | `M0_TEMP` | 4 |
| 电机与信号 | `M1_ENC_A` | 4 |
| 电机与信号 | `M1_ENC_B` | 4 |
| 电机与信号 | `M1_ENC_Z` | 4 |
| 电机与信号 | `M1_TEMP` | 4 |
| 电机与信号 | `CAN_H` | 3 |
| 电机与信号 | `CAN_L` | 3 |
| 电机与信号 | `M0_SO1` | 3 |
| 电机与信号 | `M0_SO2` | 3 |
| 电机与信号 | `M1_SO1` | 3 |
| 电机与信号 | `M1_SO2` | 3 |
| 电机与信号 | `CAN_D` | 2 |
| 电机与信号 | `CAN_R` | 2 |
| 电机与信号 | `FLASH_NCS` | 2 |
| 电机与信号 | `M0_AH` | 2 |
| 电机与信号 | `M0_AL` | 2 |
| 电机与信号 | `M0_BH` | 2 |
| 电机与信号 | `M0_BL` | 2 |
| 电机与信号 | `M0_CH` | 2 |
| 电机与信号 | `M0_CL` | 2 |
| 电机与信号 | `M0_GH_A` | 2 |
| 电机与信号 | `M0_GH_B` | 2 |
| 电机与信号 | `M0_GH_C` | 2 |
| 电机与信号 | `M0_GL_A` | 2 |
| 电机与信号 | `M0_GL_B` | 2 |
| 电机与信号 | `M0_GL_C` | 2 |
| 电机与信号 | `M0_NCS` | 2 |
| 电机与信号 | `M1_AH` | 2 |
| 电机与信号 | `M1_AL` | 2 |
| 电机与信号 | `M1_BH` | 2 |
| 电机与信号 | `M1_BL` | 2 |
| 电机与信号 | `M1_CH` | 2 |
| 电机与信号 | `M1_CL` | 2 |
| 电机与信号 | `M1_GH_A` | 2 |
| 电机与信号 | `M1_GH_B` | 2 |
| 电机与信号 | `M1_GH_C` | 2 |
| 电机与信号 | `M1_GL_A` | 2 |
| 电机与信号 | `M1_GL_B` | 2 |
| 电机与信号 | `M1_GL_C` | 2 |
| 电机与信号 | `M1_NCS` | 2 |
| 电机与信号 | `SWCLK` | 2 |
| 电机与信号 | `SWDIO` | 2 |
| 电机与信号 | `USB_DM` | 2 |
| 电机与信号 | `USB_DP` | 2 |

其余网络（`C50_1`、`R30_1` 之类的局部节点）为器件间短连接，命名规则 `元件_焊盘号`，可在 `$.nets` 中按名查。

## 9. BOM（73 组 / 230 件）

> 按原理图位号统计（含未贴装的 TP6）；PCB 实际贴装 **229** 件。封装名取自 EDA 封装库，未填 LCSC 编号的为自制/可选件。

| 数量 | 值/型号 | 厂商型号 | LCSC | 封装 | 位号 |
|---|---|---|---|---|---|
| 23 | 100n/50V | CC0603KRX7R9BB104 | C14663 | C0603 | C5, C7, C9, C14, C15, C16 … (+17) |
| 12 | 47uF/50V | — | — | C1812 | C24, C25, C26, C27, C28, C29 … (+6) |
| 10 | 2.2u/16V | CC0603KRX5R7BB225 | C106853 | C0603 | C2, C11, C12, C40, C48, C54 … (+4) |
| 8 | 2.2n/50V | CC0603JRNPO9BN222 | C107043 | C0603 | C50, C51, C52, C53, C73, C74 … (+2) |
| 8 | 82p/50V | CC0603GRNPO0BN820 | C576792 | C0603 | C1, C3, C6, C8, C10, C13 … (+2) |
| 7 | 2.2u/50V | CL10A225KB8NNNC | C913904 | C0603 | C45, C56, C57, C68, C79, C80 … (+1) |
| 6 | 47n/50V | 0603B473K500 | C123512 | C0603 | C41, C42, C43, C64, C65, C66 |
| 3 | 1u/16V | CL10A105KO8NNNC | C1592 | C0603 | C4, C34, C35 |
| 3 | 22n/50V | CL10B223KB8NNNC | C21122 | C0603 | C38, C46, C69 |
| 2 | 10uF/10V | CL10A106MP8NNNC | C85713 | C0603 | C36, C39 |
| 2 | 6.8p/50V | 0603CG6R8C500NT | C1679 | C0603 | C61, C84 |
| 1 | 3.3n/50V | 0603B332K500NT | C92203 | C0603 | C59 |
| 1 | 4.3n/50V | CC0603KRX7R9BB472 | C106218 | C0603 | C85 |
| 1 | 5.1n/50V | 0603B512K500NT | C1587 | C0603 | C62 |
| 1 | 6.8n/100V | 0603B682K101NT | C81355 | C0603 | C82 |
| 2 | M1010RS-05P | M1010RS-05P | C541847 | CONN-SMD_M1010RS-05P | CN7, CN8 |
| 2 | M1010RS-06P | M1010RS-06P | C541848 | CONN-SMD_M1010RS-06P | CN4, CN6 |
| 2 | XH2.54-4P | XH-5AW | C24023 | CONN-SMD_2.54-4P-WT | CN3, CN5 |
| 1 | M1010RS-04P | M1010RS-04P | C541846 | CONN-SMD_M1010RS-04P | CN2 |
| 1 | XH2.54-2P | XH-5AW | C24023 | CONN-SMD_2.54-2P-WT | CN1 |
| 4 | SS34 | SS34 | C142458 | SMA_L4.4-W2.8-LS5.4-RD | D1, D3, D4, D5 |
| 1 | SMBJ36CA_C726875 | SMBJ36CA | C726875 | DO214AA (SMB) | D2 |
| 1 | FSMD012-1206-R | FSMD012-1206-R | C220144 | F1206 | F1 |
| 2 | MR30-M | MR30-M | C99873 | MR30-M | H8, H9 |
| 1 | ART Pi | Hole-3mm | — | ART-PI_LOGO_H8 | H5 |
| 1 | GP26-2520WV-4P | GP26-2520WV-4P | C2681739 | HDR-TH_4P-P2.54-V-F-R1-C4 | H1 |
| 1 | LCEDA | Hole-3mm | — | LCEDA-LOGO-H10 | H7 |
| 1 | ODRIVE | Hole-3mm | — | ODRIVE_LOGO_H3.5 | H3 |
| 1 | OSHW | Hole-3mm | — | OSHW_LOGO_H10——NOTEXT | H4 |
| 1 | XT30U-M | XT30U-M | C99101 | XT30U-M | H2 |
| 1 | 量产型 | Hole-3mm | — | 量产型LOGO | H6 |
| 1 | 75H6五向开关 | K1-5202UA-01 | C465996 | SW-SMD_TM-4175-B-B | KEY |
| 1 | 120uH | FNR6045S121MT | C168096 | IND-SMD_L6.0-W6.0 | L1 |
| 1 | 22uH | SWPA6028S220MT | C51349 | IND-SMD_L6.0-W6.0 | L2 |
| 1 | LED-0603_B | 19-217/BHC-ZL1M2RY/3T | C72041 | LED0603_BLUE | LED1 |
| 1 | LED-0603_R | KT-0603R | C2286 | LED0603_RED | LED2 |
| 1 | ART-Pi -P1扩展引脚 | 2.54mm 2*20PFemale header | C50982 | MY_HDR-TH_40P-P2.54-V-M-R2-C20-S2.54 | P2 |
| 1 | FPC 0.5MM 8P 上接 | LW05201-08 | C375895 | FPC-SMD_8P-P0.50_LSXJ-H2.0-8P | P1 |
| 14 | KNY3406C | KNY3404C | C455983 | PDFNWB-8L_L6.0-W5.0-P1.27-BL-EP_CON | Q2, Q3, Q4, Q5, Q6, Q7 … (+8) |
| 1 | KRC116S-RTK/P | KRC116S-RTK/P | C125283 | SOT-23-3_L2.9-W1.6-P1.90-LS2.8-BR | Q1 |
| 19 | 3.3k | 0603WAF3301T5E | C22978 | R0603 | R1, R5, R7, R9, R13, R15 … (+13) |
| 14 | 2.2R | 0603WAJ022JT5E | C25226 | R0603 | R30, R31, R32, R36, R37, R38 … (+8) |
| 7 | 22R | ARG03FTC0220 | C217888 | R0603 | R3, R6, R11, R28, R29, R49 … (+1) |
| 5 | 0R | CR0603J0R00P05Z | C429617 | R0603 | R20, R24, R25, R45, R46 |
| 5 | 10k | RC0603FR-0710KL | C98220 | R0603 | R2, R14, R19, R39, R60 |
| 4 | 0.0005 | LR2512-23R0005J4 | C2681067 | R2512 | R40, R41, R61, R62 |
| 3 | 1k | RT0603FRE071KL | C375503 | R0603 | R4, R10, R12 |
| 2 | 18k | RC0603JR-0718KL | C137655 | R0603 | R26, R47 |
| 1 | 10R | QR0603J10RP05 | C176153 | R0603 | R17 |
| 1 | 120R | HPCR0603F120RK9 | C365072 | R0603 | R8 |
| 1 | 133k | AC0603FR-07133KL | C227577 | R0603 | R34 |
| 1 | 140k | RC0603FR-07140KL | C185372 | R0603 | R35 |
| 1 | 365k | RC0603FR-07365KL | C185336 | R0603 | R54 |
| 1 | 52.3k | RMC060352.3K1%N | C325624 | R0603 | R56 |
| 1 | 562k | TC0325D5623T5E | C51262 | R0603 | R33 |
| 1 | 86.6k | RM06FTN8662 | C188033 | R0603 | R55 |
| 2 | 100R | RTA03-4D101JTP | C102644 | RES-ARRAY-SMD_0603-8P-L3.2-W1.6-BL | RN1, RN2 |
| 3 | 10k | CMFA103J35000HANT | C107464 | R0603 | RT1, RT2, RT3 |
| 1 | TS-1088R-02026 | TS-1088R-02026 | C455280 | SW-SMD_L3.9-W3.0-P4.45 | SW1 |
| 1 | 焊接式_TFT_1.14_135x240_13pin | — | — | 焊接式_TFT_1.14_135X240_13PIN | TFT1 |
| 6 | Testpoint 1.6mm | — | — | TESTPOINT 1.6MM | TP1, TP2, TP3, TP4, TP5, TP6 |
| 4 | Testpoint 1.6mm | — | — | TESTPOINT | TP7, TP8, TP9, TP10 |
| 2 | DRV8303 | — | C91880 | HTSSOP-48_L12.5-W6.1-P0.50-LS8.1-BL-EP | U7, U9 |
| 2 | TPS54160DGQR | TPS54160DGQR | C13530 | MSOP-10_L3.0-W3.0-P0.50-LS5.0-BL-EP | U8, U10 |
| 1 | CH340K | CH340K | C968586 | ESOP-10_L4.9-W3.9-P1.00-LS6.2-BL-EP | U2 |
| 1 | LM5109BMAX/NOPB | LM5109BMAX/NOPB | C116862 | SOIC-8_L4.9-W3.9-P1.27-LS6.0-BL | U11 |
| 1 | LP5907MFX-3.3/NOPB | LP5907MFX-3.3/NOPB | C80670 | SOT-23-5_L3.0-W1.7-P0.95-LS2.8-BR | U6 |
| 1 | RT9193-33GB | RT9193-33GB | C15651 | SOT-23-5_L3.0-W1.7-P0.95-LS2.8-BR | U5 |
| 1 | SN65HVD232DR | SN65HVD232DR | C30530 | SOIC-8_L5.0-W4.0-P1.27-LS6.0-BL | U4 |
| 1 | STM32F405VGT6 | STM32F405VGT6 | C56621 | LQFP-100_L14.0-W14.0-P0.50-LS16.0-BL | U3 |
| 1 | W25Q32FVSSIGTR | W25Q32JVSSIQ | C82344 | SOIC-8_L5.3-W5.3-P1.27-LS8.0-BL | U1 |
| 1 | TYPE-C-31-M-12 | TYPE-C-31-M-12 | C165948 | USB-C_SMD-TYPE-C-31-M-12 | USBC1 |
| 1 | 8MHz | 2N08000G33YC | C252325 | OSC-SMD_4P-L2.5-W2.0-BL | X1 |

## 10. 已知问题与坑

- **I1**（warn）Main 图纸上 U3(STM32F405VGT6) 被放置两次（两个不同 Unique ID，同一位号），PCB 上只有一个 U3；原理图注释冗余，勿按图统计数量。
- **I2**（info）DRV8303 符号第 41 脚名为 GL_C，实际功能为 GL_A（A 相下管栅极）；网表 M0_GL_A/M1_GL_A 正确，仅符号标注有误。
- **I3**（warn）U1 的 Name 写 W25Q32FVSSIGTR，Manufacturer Part 为 W25Q32JVSSIQ（同一 LCSC 编号 C82344），下单以 MPN 为准。
- **I4**（info）12 个 47uF/50V（C1812，C24-C33 等）未填 LCSC 编号，需手工指定料号。
- **I5**（info）铝基板制动电阻板(PCB3/4)的网络名为 RES，主板为 RES1，跨板对应需人工确认。
- **I6**（info）.eprj2 内设计快照加密，且其快照时间(2026-12-04 09:42)早于本次取用的 .epro2 备份(2026-12-05 18:47)；若需最新版请重新导出。
- **I7**（info）4 个原理图页标题均带 “copy” 后缀，来源于对原 ODrive 参考设计的复制改名。
- **I8**（warn）TP6 只存在于 Main 原理图，PCB 未放置（PCB 上仅 TP1-TP5、TP7-TP10 共 9 个测试点）。
- **I9**（info）CN1/CN3/CN5/CN7/CN8 的焊盘号从 0 开始（0 为外壳/固定脚，接 GND），与原理图 1-based 编号相差 1，对照时注意。

## 11. 如何重新提取（复现方法）

1. `.eprj2` 是 SQLite 库：`projects` / `project_structures` 存工程与板-图-PCB 树，`history_data.dataStr` 存加密设计快照。
2. 明文设计流（`.epro2` 备份内的 `.epru`）是**文本记录流**：
   - `||` 分隔「描述符」与「负载」，`|\n` 分隔相邻记录 → 每段形如 `{"type":"COMPONENT","ticket":n,"id":"e12"}||{...payload...}`；
   - `{"type":"DOCHEAD"}||{"docType":"PCB",...}` 开启一个新文档，后续记录都属于该文档；
   - PCB 焊盘→网络：`PAD_NET` 的 id 是 `["PAD_NET", 元件id, 焊盘号, 焊盘id]`，payload 里是 `padNet`；
   - 符号引脚号/名：`SYMBOL` 文档内 `PIN` 元素的 `ATTR` 子项 `Pin Number` / `Pin Name`（`parentId` 指向引脚 id）。
3. 把「原理图元件 → Device → Symbol 引脚号」与「PCB 元件位号 → 焊盘 → 网络」按位号+脚号做 join，即得到本文件第 6 节的引脚映射。

---

*由 WorkBuddy 依据 EDA 工程数据自动生成；如需增删字段请改 JSON，本文档可随之重生成。*
