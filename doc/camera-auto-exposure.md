# 相机自动曝光流程 (Camera Auto-Exposure Flow)

## 参数说明 (Parameters)

| 参数 | 说明 | 默认值 |
|------|------|--------|
| Default_Exposure | 初始曝光时间 | 300 |
| Default_Gain | 初始增益 | 2.0 |
| Min_Exposure | 最小曝光时间 | 200 |
| Max_Exposure | 最大曝光时间 | 400 |
| Exposure_Step | 曝光搜索步长 | 20 |
| Gain_Step | 增益搜索步长 | 1.0 |
| Front_Target_Light | 正光目标亮度 | 210 |
| Back_Target_Light | 背光目标亮度 | 80 |
| Light_Tolerance | 粗搜索亮度容差 | 10 |
| Light_Tune_Tolerance | 精调亮度容差 | 4 |
| Max_Soft_Gain | 最大补偿系数 | 2.0 |
| Max_Search_Count | 最大搜索次数（防死循环） | 1000 |

### 运行时变量

| 变量 | 说明 | 初始值 |
|------|------|--------|
| Result_Exposure | 最终曝光时间 | Default_Exposure |
| Result_Gain | 最终增益 | Default_Gain |
| Result_Front_Coef | 正光亮度补偿系数 | 1.0 |
| Result_Back_Coef | 背光亮度补偿系数 | 1.0 |

## 主流程图 (Main Flowchart)

```mermaid
flowchart TD
    Start([开始]) --> FindF["① 粗搜索正光最优参数<br/>Find_Best_Params_For_Target(Front)"]

    FindF --> FFound{正光找到参数?}
    FFound -- NO --> FError([报错: 正光未找到合适参数])
    FFound -- YES --> FindB["② 粗搜索背光最优参数<br/>Find_Best_Params_For_Target(Back)"]

    FindB --> BFound{背光找到参数?}
    BFound -- NO --> BError([报错: 背光未找到合适参数])
    BFound -- YES --> Compare["③ 比较正光/背光参数<br/>Compare_Params"]

    Compare --> CmpResult{"正光参数 ≤ 背光参数?<br/>(优先低增益, 同增益优先低曝光)"}
    CmpResult -- YES --> UseFront["标准侧 = 正光<br/>Result_Exp = F_Exp<br/>Result_Gain = F_Gain"]
    CmpResult -- NO --> UseBack["标准侧 = 背光<br/>Result_Exp = B_Exp<br/>Result_Gain = B_Gain"]

    UseFront --> FineTune["④ 对标准侧精调曝光<br/>Fine_Tune_Exposure"]
    UseBack --> FineTune

    FineTune --> TuneOK{精调成功?}
    TuneOK -- NO --> TuneError([报错: 曝光精调失败])
    TuneOK -- YES --> Measure["⑤ 用精调后的参数设置相机<br/>分别测量正光/背光实际亮度"]

    Measure --> FLightOK{正光亮度 > 0?}
    FLightOK -- NO --> FLightError([报错: 正光亮度获取异常])
    FLightOK -- YES --> BLightOK{背光亮度 > 0?}
    BLightOK -- NO --> BLightError([报错: 背光亮度获取异常])
    BLightOK -- YES --> CalcCoef["⑥ 计算亮度补偿系数<br/>标准侧系数 = 1.0<br/>另一侧系数 = 目标亮度 / 实际亮度"]

    CalcCoef --> ValidExp{"曝光在允许范围内?<br/>(Min_Exp-20 ≤ Exp ≤ Max_Exp+20)"}
    ValidExp -- NO --> ExpError([报错: 最终曝光超出允许范围])
    ValidExp -- YES --> ValidCoef{"补偿系数 ≤ Max_Soft_Gain?"}
    ValidCoef -- NO --> CoefError([报错: 补偿系数超出允许范围])
    ValidCoef -- YES --> Done([完成])
```

## 粗搜索子流程 Find_Best_Params_For_Target

```mermaid
flowchart TD
    Start([开始]) --> InitGain["gain = Default_Gain"]
    InitGain --> LoopGuard{"搜索次数 < Max_Search_Count?"}
    LoopGuard -- NO --> Fail([返回失败: None])
    LoopGuard -- YES --> InitExp["exposure = Min_Exposure"]

    InitExp --> ExpCheck{"exposure ≤ Max_Exposure?"}
    ExpCheck -- NO --> GainInc["gain += Gain_Step"]
    GainInc --> LoopGuard
    ExpCheck -- YES --> SetCam["Set_Camera(exposure, gain)<br/>获取当前亮度 light"]

    SetCam --> LightOK{"light > 0?"}
    LightOK -- NO --> Fail
    LightOK -- YES --> TargetCheck{"|light - target| ≤ Light_Tolerance?"}
    TargetCheck -- YES --> Found(["返回 (exposure, gain)"])
    TargetCheck -- NO --> ExpInc["exposure += Exposure_Step"]
    ExpInc --> ExpCheck
```

## 精调子流程 Fine_Tune_Exposure

```mermaid
flowchart TD
    Start([开始]) --> Init["exposure = init_exposure<br/>固定 gain 不变"]
    Init --> IterCheck{"迭代次数 < 20?"}
    IterCheck -- NO --> Fail([返回失败: None])
    IterCheck -- YES --> SetCam["Set_Camera(exposure, gain)<br/>获取当前亮度 light"]

    SetCam --> LightOK{"light > 0?"}
    LightOK -- NO --> Fail
    LightOK -- YES --> DiffCheck{"|light - target| ≤ Light_Tune_Tolerance?"}
    DiffCheck -- YES --> Done(["返回 exposure"])
    DiffCheck -- NO --> Adjust["exposure = exposure × (target / light)"]
    Adjust --> IterCheck
```

## 流程说明 (Process Description)

### 1. 粗搜索正光/背光最优参数

分别为正光和背光调用 `Find_Best_Params_For_Target`：

- 从 `gain = Default_Gain (2.0)` 开始，在每个增益下遍历曝光时间 `[Min_Exposure (200), Max_Exposure (400)]`，步长为 `Exposure_Step (20)`。
- 每次设置相机参数后读取亮度，若 **|亮度 - 目标| ≤ Light_Tolerance (10)** 或 **亮度-目标 ≥ 0**，立即返回当前 `(exposure, gain)`。
- 若当前增益下所有曝光均不满足，增益 `+= Gain_Step (1.0)`，继续搜索（增益无上限，由 `Max_Search_Count (1000)` 防止死循环）。
- 若搜索耗尽或亮度 ≤ 0，报错退出。

### 2. 比较参数选择标准侧

使用 `Compare_Params` 比较正光和背光两组参数：

- **优先选择低增益** 的一方。
- 增益相同时，**优先选择低曝光** 的一方。
- 参数更优（或相同）的一方作为"标准侧"，其硬件参数作为最终结果。

### 3. 精调曝光

对标准侧固定增益，迭代精调曝光时间：

- 公式：`exposure = exposure × (target_light / actual_light)`
- 收敛条件：**|亮度 - 目标| ≤ Light_Tune_Tolerance (4)**
- 最多迭代 20 次，若未收敛则报错退出。

### 4. 重新测量与亮度补偿系数计算

用精调后的最终硬件参数 `(Result_Exposure, Result_Gain)` 设置相机，分别测量正光和背光实际亮度：

- 标准侧补偿系数固定为 **1.0**。
- 另一侧补偿系数 = **目标亮度 / 实际亮度**。
- 结果按链路写回对应配置项：左链使用 `leftExp`、`leftGain`、`leftFrontCoef`、`leftBackCoef`，右链使用 `rightExp`、`rightGain`、`rightFrontCoef`、`rightBackCoef`。
- 后续在算法预处理阶段通过 `convertTo(..., coef)` 应用当前链路自己的补偿系数。

### 5. 结果校验

- 最终曝光须在 **[Min_Exposure - 20, Max_Exposure + 20]** 范围内（允许精调微小偏差）。
- 正光和背光亮度测量值须 **> 0**，否则无法计算有效补偿系数。
- 正光和背光补偿系数须 **≤ Max_Soft_Gain (2.0)**，防止后续图像预处理放大过度。
