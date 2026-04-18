#ifndef __REGISTER_H__
#define __REGISTER_H__

#ifdef __cplusplus
extern "C" {
#endif

enum{
   DEV_BG          = 1,
   DEV_LTRAN       = 2,
   DEV_RTRAN       = 3,
   DEV_PLA         = 4,
   DEV_PLB         = 5,
   DEV_PRA         = 6,
   DEV_PRB         = 7,
   DEV_SPL         = 8,
   DEV_SPR         = 9,
};

#define TRAN_BREG_SIZE    20
#define TRAN_DREG_SIZE    0x30
#define TRAN_MREG_SIZE    0x30

#define PACK_BREG_SIZE    20
#define PACK_DREG_SIZE    0x20
enum{
    // 位寄存器定义
    BREG_BG_OFFSET                  = 0,
    BREG_LTRAN_OFFSET               = 20,
    BREG_RTRAN_OFFSET               = 40,
    BREG_PACK_OFFSET                = 60,
    BREG_PLA_OFFSET                 = 60,
    BREG_PLB_OFFSET                 = 80,
    BREG_PRA_OFFSET                 = 100,
    BREG_PRB_OFFSET                 = 120, 
    BREG_SPL_OFFSET                 = 140,
    BREG_SPR_OFFSET                 = 160,
    //字寄存器定义
    DREG_BG_OFFSET                  = 0x4000, 
    DREG_LTRAN_OFFSET               = 0x4010,
    DREG_RTRAN_OFFSET               = 0x4060,
    DREG_PLA_OFFSET                 = 0x40B0,
    DREG_PRA_OFFSET                 = 0x40D0,    
    DREG_SPL_OFFSET                 = 0X40F0,
    DREG_SPR_OFFSET                 = 0x40F8,

    DREG_VER_BG                     = 0x4100 + 0,
    DREG_NEW_VER_BG                 = 0x4100 + 2,
    DREG_VER_LTRAN                  = 0x4100 + 4, 
    DREG_NEW_VER_LTRAN              = 0x4100 + 6,
    DREG_VER_PLA                    = 0x4100 + 8,
    DREG_NEW_VER_PLA                = 0x4100 + 10,  
    DREG_VER_PLB                    = 0x4100 + 12,
    DREG_NEW_VER_PLB                = 0x4100 + 14,
    DREG_VER_RTRAN                  = 0x4100 + 16, 
    DREG_NEW_VER_RTRAN              = 0x4100 + 18,    
    DREG_VER_PRA                    = 0x4100 + 20, 
    DREG_NEW_VER_PRA                = 0x4100 + 22,
    DREG_VER_PRB                    = 0x4100 + 24,
    DREG_NEW_VER_PRB                = 0x4100 + 26,      
};    
//enum {
//  ST_STOP       = 0,       /* 上电、未复位 */
//  ST_HOME       = 1,       /* 系统复位     */
//  ST_READY      = 2,       /* 待机中       */
//  ST_RUN        = 3,       /* 运行中       */
//  ST_STOPING    = 4,       /* 停机中       */
//  ST_DEBUG      = 5,       /* 调试         */
//  ST_EMG        = 6,       /* 急停         */  
//};

 enum{
   STATE_STDBY       = 0,
   STATE_HOMING      = 1,
   STATE_RUN         = 2,
   STATE_STOPPING    = 3,
   STATE_ERR         = 4,
 };

enum{
#if 1  /* BG */  
            BREG_BG_X0                  = BREG_BG_OFFSET + 0,
                PX_BG_KEY_EMG                    = BREG_BG_X0*16 + 0,         // 急停开关 
                PX_BG_BELT_BEAT                  = BREG_BG_X0*16 + 1,         // 窄皮带节拍信号  
                PX_BGA_SVR_ZRO                   = BREG_BG_X0*16 + 2,         // A伺服电机ZRO开关
                PX_BGB_SVR_ZRO                   = BREG_BG_X0*16 + 3,         // B伺服电机ZRO开关
                PX_BGA_SVR_WARN                  = BREG_BG_X0*16 + 4,         // A伺服电机报警 
                PX_BGB_SVR_WARN                  = BREG_BG_X0*16 + 5,         // B伺服电机报警                 
                PX_BGA_CY_L                      = BREG_BG_X0*16 + 6,         // A气缸磁性开关-L 
                PX_BGA_CY_H                      = BREG_BG_X0*16 + 7,         // A气缸磁性开关-H         
                PX_BGB_CY_L                      = BREG_BG_X0*16 + 8,         // A气缸磁性开关-L 
                PX_BGB_CY_H                      = BREG_BG_X0*16 + 9,         // A气缸磁性开关-H 
                PX_BG_CLRWARN                    = BREG_BG_X0*16 + 10,        // 报警清除
                //PX_HOPPER_EMPTY                  = BREG_BG_X0*16 + 10,        // 料斗空料检测
            BREG_BG_Y0               = BREG_BG_OFFSET + 2,
                PY_BGA_PUL                       = BREG_BG_Y0*16 + 0,
                PY_BGB_PUL                       = BREG_BG_Y0*16 + 1,
                PY_BGA_DIR                       = BREG_BG_Y0*16 + 2,
                PY_BGB_DIR                       = BREG_BG_Y0*16 + 3, 
                PY_BGA_EN                        = BREG_BG_Y0*16 + 4,        // A面伺服使能
                PY_BGB_EN                        = BREG_BG_Y0*16 + 5,
                PY_BGA_LR_VA                     = BREG_BG_Y0*16 + 6,        // A左右换向阀,    
                PY_BGB_LR_VA                     = BREG_BG_Y0*16 + 7,        // B左右换向阀  
                PY_BG_SL_RED                     = BREG_BG_Y0*16 + 8,         // Red Light
                PY_BG_SL_YELLOW                  = BREG_BG_Y0*16 + 9,         // Yellow 
                PY_BG_SL_GREEN                   = BREG_BG_Y0*16 + 10,        // Green 
                PY_BG_SL_WARM                    = BREG_BG_Y0*16 + 11,        // Warning
                PY_BGA_VA                        = BREG_BG_Y0*16 + 12,        // A真空阀   
                PY_BGB_VA                        = BREG_BG_Y0*16 + 13,        // B真空阀
                PY_BGA_CY                        = BREG_BG_Y0*16 + 14,        // A气缸
                PY_BGB_CY                        = BREG_BG_Y0*16 + 15,        // B气缸                
            BREG_BG_SR               = BREG_BG_OFFSET + 3,
                B_BGA_SR_HOMEOK                  = BREG_BG_SR*16 + 0,
                B_BGB_SR_HOMEOK                  = BREG_BG_SR*16 + 1,
                B_LTRAN_OFFLINE                  = BREG_BG_SR*16 + 2,
                B_RTRAN_OFFLINE                  = BREG_BG_SR*16 + 3,
                B_BGA_LOC                        = BREG_BG_SR*16 + 4,         // [5:4] 0: 未知, 1: LEFT, 2: RIGHT
                B_BGB_LOC                        = BREG_BG_SR*16 + 6,         // [7:6] 0: 未知, 1: LEFT, 2: RIGHT                
                B_BG_SR_WARN                     = BREG_BG_SR*16 + 8,         // [15:8]
            BREG_BG_CR               = BREG_BG_OFFSET + 4,
                B_BGA_CMD                        = BREG_BG_CR*16 + 0,         // [2:0]
                B_BGB_CMD                        = BREG_BG_CR*16 + 3,         // [5:3]
                B_BG_CR_CLRWARN                  = BREG_BG_CR*16 + 6,         // 清除报警 
                B_BG_CR_RUN                      = BREG_BG_CR*16 + 7,
                B_BG_CR_PAUSE                    = BREG_BG_CR*16 + 8,
                B_BG_CR_HOME                     = BREG_BG_CR*16 + 9,
                B_LTRAN_ENABLE                   = BREG_BG_CR*16 + 10,        // 左中间工位使能
                B_RTRAN_ENABLE                   = BREG_BG_CR*16 + 11,        // 右中间工位使能                
                B_BG_CR_MUFFLE                   = BREG_BG_CR*16 + 12,       // 消音
                B_BG_HOPPER_EMPTY                = BREG_BG_CR*16 + 13,        // 料斗空料检测
            BREG_MAIN_SR             = BREG_BG_OFFSET + 5,
                B_MAIN_STATE                     = BREG_MAIN_SR*16 + 0,       // [3:0]
                B_BGA_STATE                      = BREG_MAIN_SR*16 + 8,       // [11:8]
                B_BGB_STATE                      = BREG_MAIN_SR*16 + 12,       // [15:12] 
            D_BGA_CYL_TIME           = BREG_BG_OFFSET + 7,
            D_BGA_CYH_TIME           = BREG_BG_OFFSET + 8,
            D_BGB_CYL_TIME           = BREG_BG_OFFSET + 9,
            D_BGB_CYH_TIME           = BREG_BG_OFFSET + 10,

            M_BG_SET                 = 0x8000 + 0,        // b0-Left tran enable 
                                                          // b1: Right tran enable
                                                          // b2: CAM enable
                                                          // b15:b8 Device No
            M_BGA_LEFT_POS           = 0x8000 + 1,        // A左侧位置, 单位: 0.1mm 
            M_BGA_RIGHT_POS          = 0x8000 + 2,        // A右侧位置, 单位: 0.1mm 
            M_BGB_LEFT_POS           = 0x8000 + 3,        // B左侧位置, 单位: 0.1mm
            M_BGB_RIGHT_POS          = 0x8000 + 4,        // B右侧位置, 单位: 0.1mm
            M_BG_PICK_TIMES          = 0x8000 + 5,        // 单次动作抓取次数
            M_BG_WIND_TIME           = 0x8000 + 6,        // 风刀吹气时间 
            M_BG_OFFSET_POS          = 0x8000 + 7,        // 每次抓取后偏移的距离 0.1mm


//            M_BG_SET                 = 0x8000 + 0,        // b0-Left tran enable 
//                                                          // b1: Right tran enable
//                                                          // b15:b8 Device No
//            M_BGA_LEFT_POS           = 0x8000 + 1,        // A左侧位置, 单位: 0.1mm 
//            M_BGA_RIGHT_POS          = 0x8000 + 2,        // A右侧位置, 单位: 0.1mm 
//            M_BGB_LEFT_POS           = 0x8000 + 3,        // B左侧位置, 单位: 0.1mm
//            M_BGB_RIGHT_POS          = 0x8000 + 4,        // B右侧位置, 单位: 0.1mm
//            M_BG_PICK_TIMES          = 0x8000 + 5,        // 单次动作抓取次数
//            M_BG_WIND_TIME           = 0x8000 + 6,        // 风刀吹气时间 
//            M_BG_OFFSET_POS          = 0x8000 + 7,        // 每次抓取后偏移的距离 0.1mm
#endif

#if 1 /* Tran */
        BREG_TRAN_X0                            = BREG_LTRAN_OFFSET + 0, 
            PX_TRAN_SVO_WARN                            = BREG_TRAN_X0 * 16 + 2,           // 伺服电机报警
            PX_TRAN_CY_UPDWN_L                          = BREG_TRAN_X0 * 16 + 3,           // 上下气缸磁性开关-L
            PX_TRAN_CY_UPDWN_H                          = BREG_TRAN_X0 * 16 + 4,           // 上下气缸磁性开关-H            
            PX_TRAN_KEY_EMG                             = BREG_TRAN_X0 * 16 + 5,           // 急停按钮
            PX_TRAN_A_CY_DUMP_L                         = BREG_TRAN_X0 * 16 + 7,           // A_漏料气缸磁性开关-L
            PX_TRAN_A_CY_DUMP_H                         = BREG_TRAN_X0 * 16 + 8,           // A_漏料气缸磁性开关-H
            PX_TRAN_A_CY_PULL_L                         = BREG_TRAN_X0 * 16 + 9,           // A_定位气缸磁性开关-L
            PX_TRAN_A_CY_PULL_H                         = BREG_TRAN_X0 * 16 + 10,          // A_定位气缸磁性开关-H
            PX_TRAN_SVR_ZRO                             = BREG_TRAN_X0 * 16 + 11,          // 伺服电机ZRO开关
            PX_TRAN_B_CY_PULL_L                         = BREG_TRAN_X0 * 16 + 12,          // B_定位气缸磁性开关-L
            PX_TRAN_B_CY_PULL_H                         = BREG_TRAN_X0 * 16 + 13,          // B_定位气缸磁性开关-H
            PX_TRAN_B_CY_DUMP_L                         = BREG_TRAN_X0 * 16 + 14,          // B_漏料气缸磁性开关-L
            PX_TRAN_B_CY_DUMP_H                         = BREG_TRAN_X0 * 16 + 15,          // B_漏料气缸磁性开关-H
            PX_TRAN_SAFE                                = BREG_TRAN_X0 * 16 + 16,          // 安全光电(常闭)
            PX_TRAN_ADDR                                = BREG_TRAN_X0 * 16 + 23,          // 左右过渡工位地址编码, 0: 左侧, 1: 右侧
        BREG_TRAN_X1                            = BREG_LTRAN_OFFSET + 1,                               
        BREG_TRAN_Y0                            = BREG_LTRAN_OFFSET + 2,                               
            PY_TRAN_SVR_PUL                             = BREG_TRAN_Y0 * 16 + 0,           // 伺服脉冲
            PY_TRAN_SVR_DIR                             = BREG_TRAN_Y0 * 16 + 1,           // 伺服方向
            PY_TRAN_SVR_EN                              = BREG_TRAN_Y0 * 16 + 2,           // 伺服使能

            PY_TRAN_CY_UPDWN                            = BREG_TRAN_Y0 * 16 + 4,           // 翻面真空阀
            PY_TRAN_A_CY_PULL                           = BREG_TRAN_Y0 * 16 + 6,           // A_定位气缸
            PY_TRAN_B_CY_PULL                           = BREG_TRAN_Y0 * 16 + 7,           // B_定位气缸            
            PY_TRAN_A_CY_DUMP                           = BREG_TRAN_Y0 * 16 + 8,           // A_漏料气缸
            PY_TRAN_B_CY_DUMP                           = BREG_TRAN_Y0 * 16 + 9,           // B_漏料气缸
            PY_TRAN_VA                                  = BREG_TRAN_Y0 * 16 + 10,          // 抓手真空发生器 
        BREG_TRAN_RMTX0                          = BREG_LTRAN_OFFSET + 3,
        BREG_TRAN_RMTY0                          = BREG_LTRAN_OFFSET + 4,
        BREG_TRAN_RMTX1                          = BREG_LTRAN_OFFSET + 5,
        BREG_TRAN_RMTY1                          = BREG_LTRAN_OFFSET + 6,
        BREG_TRAN_A_INFRA_CR                     = BREG_LTRAN_OFFSET + 7, 
            B_TRAN_A_INFRA_NUM                          = BREG_TRAN_A_INFRA_CR * 16 + 8,
        BREG_TRAN_A_INFRA_L                      = BREG_LTRAN_OFFSET + 8,
        BREG_TRAN_A_INFRA_H                      = BREG_LTRAN_OFFSET + 9,        
        BREG_TRAN_B_INFRA_CR                     = BREG_LTRAN_OFFSET + 10, 
            B_TRAN_B_INFRA_NUM                          = BREG_TRAN_B_INFRA_CR * 16 + 8,
        BREG_TRAN_B_INFRA_L                      = BREG_LTRAN_OFFSET + 11,
        BREG_TRAN_B_INFRA_H                      = BREG_LTRAN_OFFSET + 12,       
        BREG_TRAN_SR                             = BREG_LTRAN_OFFSET + 13,
            B_TRAN_STATE                                = BREG_TRAN_SR*16 + 0,    // [3:0]
            B_TRAN_A_PK_RDY                             = BREG_TRAN_SR*16 + 4,    // 
            B_TRAN_B_PK_RDY                             = BREG_TRAN_SR*16 + 5,
            B_TRAN_STOP_OK                              = BREG_TRAN_SR*16 + 6, 
            B_TRAN_HOME_OK                              = BREG_TRAN_SR*16 + 7,    
            B_TRAN_WARN                                 = BREG_TRAN_SR*16 + 8,    // [15:8]
        BREG_TRAN_CR                             = BREG_LTRAN_OFFSET + 14,
            B_TRAN_CMD                                  = BREG_TRAN_CR*16 + 0,    // [3:0]            
            B_TRAN_CLRWARN                              = BREG_TRAN_CR*16 + 4,
            B_TRAN_RUN                                  = BREG_TRAN_CR*16 + 5,
            B_TRAN_PAUSE                                = BREG_TRAN_CR*16 + 6,
            B_TRAN_RESET                                = BREG_TRAN_CR*16 + 7,
            B_TRAN_FIFO                                 = BREG_TRAN_CR*16 + 8,    // [11:8]
            B_TRAN_STAT_CLR                             = BREG_TRAN_CR*16 + 12,
            B_TRAN_ENABLE                               = BREG_TRAN_CR*16 + 13,
        BREG_TRAN_SR2                            = BREG_LTRAN_OFFSET + 15,
            B_TRAN_BGA_LOC                              = BREG_TRAN_SR2*16 + 0,         // [1:0] 0: 未知, 1: LEFT, 2: RIGHT
            B_TRAN_BGB_LOC                              = BREG_TRAN_SR2*16 + 2,         // [3:2] 0: 未知, 1: LEFT, 2: RIGHT        
            B_TRAN_LOC                                  = BREG_TRAN_SR2*16 + 4,    // [7:4]
            B_PA_OUTLINE                                = BREG_TRAN_SR2*16 + 8,
            B_PB_OUTLINE                                = BREG_TRAN_SR2*16 + 9,
            B_TRAN_SAFE                                 = BREG_TRAN_SR2*16 + 10, 
            B_TRAN_PK_WARN                              = BREG_TRAN_SR2*16 + 11,   // 抓取率异常

        D_TRAN_TIMES                                   = DREG_LTRAN_OFFSET + 0,
        D_TRAN_A_COUNT                                 = DREG_LTRAN_OFFSET + 1,                 // A面计数上料支数                  
        D_TRAN_B_COUNT                                 = DREG_LTRAN_OFFSET + 3,                 // B面计数上料支数               
                                                              
        D_TRAN_CHK0                                    = DREG_LTRAN_OFFSET + 5,                // 每个槽位占2个bit, 0无料,1大头,2小头,3,残料/短料
        D_TRAN_CHK1                                    = DREG_LTRAN_OFFSET + 6,                 
        D_TRAN_CHK2                                    = DREG_LTRAN_OFFSET + 7, 
        
        D_TRAN_A_STAT0                                 = DREG_LTRAN_OFFSET + 8,                // 每个槽位占2个bit, 0正常,1抓取异常,2短支异常,3残料异常
        D_TRAN_A_STAT1                                 = DREG_LTRAN_OFFSET + 9,                 
        D_TRAN_A_STAT2                                 = DREG_LTRAN_OFFSET + 10,         
        D_TRAN_B_STAT0                                 = DREG_LTRAN_OFFSET + 11,                // 每个槽位占2个bit, 0正常,1抓取异常,2短支异常,3残料异常
        D_TRAN_B_STAT1                                 = DREG_LTRAN_OFFSET + 12,                 
        D_TRAN_B_STAT2                                 = DREG_LTRAN_OFFSET + 13,   
        D_TRAN_SHORT_TIME_MEAS                         = DREG_LTRAN_OFFSET + 14,

       //D_PA_IN_CNT                                    = DREG_LTRAN_OFFSET + 8,              // 输入数量
       //D_PA_OUT_CNT                                   = DREG_LTRAN_OFFSET + 9,              // 输出数量
       //D_PA_GN_CNT                                    = DREG_LTRAN_OFFSET + 10,             // 弓弯数
       //D_PA_CN_CNT                                    = DREG_LTRAN_OFFSET + 11,             // 相机不良数

       //D_PB_IN_CNT                                    = DREG_LTRAN_OFFSET + 14,              // 输入数量
       //D_PB_OUT_CNT                                   = DREG_LTRAN_OFFSET + 15,             // 输出数量
       //D_PB_GN_CNT                                    = DREG_LTRAN_OFFSET + 16,             // 弓弯数
       //D_PB_CN_CNT                                    = DREG_LTRAN_OFFSET + 17,             // 相机不良数  
        
 
        MREG_LTRAN_OFFSET               = DREG_LTRAN_OFFSET + 0x20,
        D_TRAN_A_PK_POS                                = MREG_LTRAN_OFFSET + 0,                            
        D_TRAN_B_PK_POS                                = MREG_LTRAN_OFFSET + 1, 
        D_TRAN_A_PKWAIT_POS                            = MREG_LTRAN_OFFSET + 2,                           // 链条位置
        D_TRAN_B_PKWAIT_POS                            = MREG_LTRAN_OFFSET + 3,
        D_TRAN_PACK                                    = MREG_LTRAN_OFFSET + 4,                           // 抓取率: [7:0]阈值, [15:8]报警阈值 
        // D_TRAN_B_CHK_POS                               = MREG_LTRAN_OFFSET + 5,                           // 短肢检查位置
        // D_TRAN_DROP_POS                                = MREG_LTRAN_OFFSET + 6,
        D_TRAN_SHORT_TIME                              = MREG_LTRAN_OFFSET + 7,

        M_TRAN_A_PK_POS                                = 0x8000 + 0,                            
        M_TRAN_B_PK_POS                                = 0x8000 + 1, 
        M_TRAN_A_PKWAIT_POS                            = 0x8000 + 2,                           // 链条位置
        M_TRAN_B_PKWAIT_POS                            = 0x8000 + 3,
        M_TRAN_PACK                                    = 0x8000 + 4,                           // 抓取率: [7:0]阈值, [15:8]报警阈值 
       // M_TRAN_B_CHK_POS                               = 0x8000 + 5,                           // 短肢检查位置
       // M_TRAN_DROP_POS                                = 0x8000 + 6,                           // 短肢丢弃位
        M_TRAN_SHORT_TIME                              = 0x8000 + 7,
        
        D_TRAN_A_INFRA_TIM             = DREG_LTRAN_OFFSET + 0x30 +  0,   // [0- 9]
        D_TRAN_B_INFRA_TIM             = DREG_LTRAN_OFFSET + 0x30 + 10,   // [10- 29]

#endif

#if 1 /* Pack */
        BREG_PACK_X0                            = BREG_PACK_OFFSET + 0, 
            PX_PACK_EMG_KEY                            = BREG_PACK_X0*16 + 0,                 // 急停按钮
            PX_PACK_LOAD_KEY                           = BREG_PACK_X0*16 + 1,                 // 手动上料按钮
            //PX_PACK_CLRWARN_KEY                        = BREG_PACK_X0*16 + 4,                 // 报警清除按钮
            PX_PACK_PACK_KEY                           = BREG_PACK_X0*16 + 4,                 // 打板按钮
            PX_PACK_LC_ENC                             = BREG_PACK_X0*16 + 5,                 // 打捆链条码盘
            PX_PACK_CAM_ENC                            = BREG_PACK_X0*16 + 6,                 // CAM触发码盘
            PX_PACK_FC_ENC                             = BREG_PACK_X0*16 + 7,                 // 上料链条码盘
            PX_PACK_COUNT                              = BREG_PACK_X0*16 + 8,                 // 计数光电
            PX_PACK_GW_DET                             = BREG_PACK_X0*16 + 13,                // 弓弯踢料对射光电
            PX_PACK_NGCY1_L                            = BREG_PACK_X0*16 + 14,                // 踢料气阀磁性开关
            PX_PACK_NGCY2_L                            = BREG_PACK_X0*16 + 15,                // 踢料气阀磁性开关
            PX_PACK_ADDR                               = BREG_PACK_X0*16 + 23,                // 0-左链条, 1-右
        BREG_PACK_Y0                             = BREG_PACK_OFFSET + 2,
            PY_PACK_FC_PUL                             = BREG_PACK_Y0*16 + 0 ,                // 上料链条电机PUL
            PY_PACK_LC_PUL                             = BREG_PACK_Y0*16 + 1 ,                // 过渡链条电机PUL
            PY_PACK_STP_EN                             = BREG_PACK_Y0*16 + 2 ,                // 链条电机EN
            PY_PACK_CAM_PL                             = BREG_PACK_Y0*16 + 3,                 // 正光源是能
            PY_PACK_CAM_BL                             = BREG_PACK_Y0*16 + 4,                 // 背光源使能
            PY_PACK_CAM_TRG                            = BREG_PACK_Y0*16 + 5 ,                // 相机触发信号
            PY_PACK_NGCY1                              = BREG_PACK_Y0*16 + 6 ,                // 踢废料气缸
            PY_PACK_NGCY2                              = BREG_PACK_Y0*16 + 7 ,                // 踢废料气缸
         BREG_PACK_SR                              = BREG_PACK_OFFSET + 5,
            B_PACK_HOME_OK                               = BREG_PACK_SR*16 + 0,
            B_PACK_PKOK                                  = BREG_PACK_SR*16 + 1,
            B_PACK_PDRDY                                 = BREG_PACK_SR*16 + 2,
            B_PACK_SR_RUN                                = BREG_PACK_SR*16 + 3,
            B_PACK_PKRDY                                 = BREG_PACK_SR*16 + 4,            // 链条就绪，中间工位可以放料
            B_PACK_FC_RUN                                = BREG_PACK_SR*16 + 5,            
            B_PACK_LC_RUN                                = BREG_PACK_SR*16 + 6,
            B_PACK_WARN                                  = BREG_PACK_SR*16 + 8,
        BREG_PACK_CR                              = BREG_PACK_OFFSET + 6,
            B_PACK_CLRWARN                              = BREG_PACK_CR*16 + 3,
            // B_PACK_BINCY                                = BREG_PACK_CR*16 + 4,
            B_PACK_RUN                                  = BREG_PACK_CR*16 + 4,
            B_PACK_RESET                                = BREG_PACK_CR*16 + 5,                   // 整个链条机复位,包括下料
            B_PACK_LOAD                                 = BREG_PACK_CR*16 + 8,                   
            B_PACK_ONCE                                 = BREG_PACK_CR*16 + 9,
            B_PACK_TRIG                                 = BREG_PACK_CR*16 + 11,
            B_PACK_NG1                                  = BREG_PACK_CR*16 + 12,
            B_PACK_NG2                                  = BREG_PACK_CR*16 + 13,
            B_PACK_LC_PKRDY                             = BREG_PACK_CR*16 + 14,     // 后道链条就绪，前道链条动作可
            B_PACK_LC_START                             = BREG_PACK_CR*16 + 15,     // 后道链条启动
        BREG_PACK_CAM                             = BREG_PACK_OFFSET + 7,
            B_CAM_EN                                    = BREG_PACK_CAM*16 + 0,
            B_CAM_HEARTBEAT                             = BREG_PACK_CAM*16 + 1,
            B_CAM_OUTLINE                               = BREG_PACK_CAM*16 + 2, 
            B_CAM_READY                                 = BREG_PACK_CAM*16 + 3,
            B_CAM_RESET                                 = BREG_PACK_CAM*16 + 4,
			B_CAM_VERIFY                                = BREG_PACK_CAM*16 + 5,
            B_CAM_VERIFY_STAT                           = BREG_PACK_CAM*16 + 6,	        // [7-6]            
            B_CAM_WARN                                  = BREG_PACK_CAM*16 + 8,
        BREG_PACK_CAM_RSLT                        = BREG_PACK_OFFSET + 8,
            B_CAM_RSLT_NUM                              = BREG_PACK_CAM_RSLT*16 + 12,    //[14-12]
            B_CAM_NEW_RSLT                              = BREG_PACK_CAM_RSLT*16 + 15,
        BREG_PACK_SR2                             = BREG_PACK_OFFSET + 9,
            B_PACK_FC_SR                                = BREG_PACK_SR2*16 + 4,       // [7:4]
            B_PACK_LC_SR                                = BREG_PACK_SR2*16 + 8,       // [11:8]
            B_PACK_SPACK_ONLINE                         = BREG_PACK_SR2*16 + 12,      // 顺头链条在线         
        BREG_PACK_GW_RSLT                          = BREG_PACK_OFFSET + 10,           // [19:0] GW结果
            B_PACK_GW_RSLT                              = BREG_PACK_GW_RSLT*16 + 0,
            B_PACK_GW_RSLT_CNT                          = BREG_PACK_GW_RSLT*16 + 24,  // [16:30] 结果的数量
            B_PACK_GW_NEW                               = BREG_PACK_GW_RSLT*16 + 31,  // 1: 新的GW数据, 固定20组, 上位机清零

       MREG_PACK_OFFSET               = DREG_PLA_OFFSET,
        D_PACK_THICK                              = MREG_PACK_OFFSET + 0,                            
        D_PACK_NUM                                = MREG_PACK_OFFSET + 1,  

        M_PACK_THICK                              = 0x8000 + 0,
        M_PACK_NUM                                = 0x8000 + 1,                            
#endif
 
#if 1 /* SPack */
        BREG_SPACK_X0                            = BREG_SPL_OFFSET + 0, 
            PX_SPACK_EMG_KEY                            = BREG_SPACK_X0*16 + 0,                // 急停按钮
            PX_SPACK_LOAD_KEY                           = BREG_SPACK_X0*16 + 1,                // 手动上料按钮
            PX_SPACK_ARM_STEP_ZRO                       = BREG_SPACK_X0*16 + 2,                // 移栽电机原点
            PX_SPACK_PACK_KEY                           = BREG_SPACK_X0*16 + 4,                 // 打板按钮
            PX_SPACK_LC_ENC                             = BREG_SPACK_X0*16 + 5,                 // 打捆链条码盘           
            PX_SPACK_FC_ENC                             = BREG_SPACK_X0*16 + 7,                 // 上料链条码盘
            PX_SPACK_COUNT                              = BREG_SPACK_X0*16 + 8,                 // 计数光电
            PX_SPACK_CYL                                = BREG_SPACK_X0*16 + 9,                 // 手臂气缸磁性开关-L
            PX_SPACK_CYH                                = BREG_SPACK_X0*16 + 10,                // 手臂气缸磁性开关-H
            PX_SPACK_ADDR                               = BREG_SPACK_X0*16 + 23, 
        BREG_SPACK_Y0                             = BREG_SPL_OFFSET + 2,
            PY_SPACK_FC_PUL                             = BREG_SPACK_Y0*16 + 0 ,                // 上料链条电机PUL
            PY_SPACK_LC_PUL                             = BREG_SPACK_Y0*16 + 1 ,                // 过渡链条电机PUL
            PY_SPACK_ARM_PUL                            = BREG_SPACK_Y0*16 + 2 ,                // 手臂电机PUL
            PY_SPACK_STP_EN                             = BREG_SPACK_Y0*16 + 4,                 // 链条电机使能
            PY_SPACK_ARM_EN                             = BREG_SPACK_Y0*16 + 5 ,                // 手臂电机使能
            PY_SPACK_ARM_DIR                            = BREG_SPACK_Y0*16 + 6 ,                // 手臂电机方向
            PY_SPACK_ARM_CY                             = BREG_SPACK_Y0*16 + 7 ,                // 手臂气缸
            PY_SPACK_ARM_VA                             = BREG_SPACK_Y0*16 + 8 ,                // 手臂总气阀
        BREG_SPACK_RMTY0                          = BREG_SPL_OFFSET + 3,   
        BREG_SPACK_RMTY1                          = BREG_SPL_OFFSET + 4,     
         BREG_SPACK_SR                            = BREG_SPL_OFFSET + 5,
            B_SPACK_HOME_OK                             = BREG_SPACK_SR*16 + 0,
            B_SPACK_PKOK                                = BREG_SPACK_SR*16 + 1,
            B_SPACK_PKBUSY                              = BREG_SPACK_SR*16 + 2,
            B_SPACK_SR_RUN                              = BREG_SPACK_SR*16 + 3,
            B_SPACK_PKRDY                               = BREG_SPACK_SR*16 + 4,            // 链条就绪，中间工位可以放料
            B_SPACK_FC_RUN                              = BREG_SPACK_SR*16 + 5,            
            B_SPACK_LC_RUN                              = BREG_SPACK_SR*16 + 6,
            B_SPACK_WARN                                = BREG_SPACK_SR*16 + 8,
        BREG_SPACK_CR                             = BREG_SPL_OFFSET + 6,
            B_SPACK_CLRWARN                             = BREG_SPACK_CR*16 + 0,
            B_SPACK_ARM_CMD                             = BREG_SPACK_CR*16 + 1,          // [3:1] 
            B_SPACK_RUN                                 = BREG_SPACK_CR*16 + 4,
            B_SPACK_RESET                               = BREG_SPACK_CR*16 + 5,                   // 整个链条机复位,包括下料
            B_SPACK_ARM_PICK                            = BREG_SPACK_CR*16 + 6,
            B_SPACK_LOAD                                = BREG_SPACK_CR*16 + 8,                   
            B_SPACK_LC_PKRDY                            = BREG_SPACK_CR*16 + 14,     // 后道链条就绪，前道链条动作可
            B_SPACK_LC_START                            = BREG_SPACK_CR*16 + 15,     // 后道链条启动
        BREG_SPACK_PK_VA0                         = BREG_SPL_OFFSET + 7,
        BREG_SPACK_PK_VA1                         = BREG_SPL_OFFSET + 8,

        MREG_SPACK_OFFSET               = DREG_SPL_OFFSET,
        D_SPACK_PK_POS                              = MREG_SPACK_OFFSET + 0,                            
        D_SPACK_PD_POS                              = MREG_SPACK_OFFSET + 1,  
        D_SPACK_THICK                               = MREG_SPACK_OFFSET + 2, 
        D_SPACK_NUM                                 = MREG_SPACK_OFFSET + 3, 

        M_SPACK_PK_POS                              = 0x8000 + 0,
        M_SPACK_PD_POS                              = 0x8000 + 1,  
        M_SPACK_THICK                               = 0x8000 + 2,
        M_SPACK_NUM                                 = 0x8000 + 3,        
#endif
 
};

#if 1  /* Warning List */
enum{
   ERR_LTRAN_OUTLINE                             = 1, // 左中间工位离线
   ERR_RTRAN_OUTLINE                             = 2, // 右中间工位离线
   ERR_PACK_AL_OUTLINE                           = 3, // AL链条机离线
   ERR_PACK_BL_OUTLINE                           = 4, // BL链条机报警
   ERR_PACK_AR_OUTLINE                           = 5, // AR链条机报警
   ERR_PACK_BR_OUTLINE                           = 6, // BR链条机报警
   ERR_SPACK_L_OUTLINE                           = 10, // 左顺链条机报警
   ERR_SPACK_R_OUTLINE                           = 11, // 右顺链条机报警   
  
    #if 1 /* BG */
        ERR_BG_EMG                                = 20, // 急停按钮按下 
        ERR_BGA_SVO                               = 21, // A面伺服报警 
        ERR_BGB_SVO                               = 22, // B面伺服报警 
        ERR_BGA_CY_TIMEOUT                        = 23, // A面气缸超时
        ERR_BGB_CY_TIMEOUT                        = 24, // B面气缸超时 
        ERR_BGA_INTERFER                          = 25, // A面与中间工位干涉
        ERR_HOPPER_EMPTY                          = 26, // 料斗料不足
    #endif
    #if 1 /* Tran */
        ERR_TRAN_EMG                              = 40, // 急停按钮按下
        ERR_TRAN_SVO                              = 41, // 手臂伺服报警
        ERR_TRAN_CY_UD_TIMEOUT                    = 42, // 上下气缸超时
        ERR_TRAN_CY_CHK_TIMEOUT                   = 43, // 检测气缸超时        
        ERR_TRAN_LPKIO_OFFLINE                    = 44, // 左IO模块离线                            
        ERR_TRAN_RPKIO_OFFLINE                    = 45, // 右IO模块离线
        ERR_PACK_A_OFFLINE                        = 46, // A面链条机离线
        ERR_PACK_B_OFFLINE                        = 47, // B面链条机离线        
        ERR_TRAN_A_INFRA_OFFLINE                  = 48, // A面短料光电板离线
        ERR_TRAN_A_INFRA_LACK                     = 49, // A面短料光电缺失
        ERR_TRAN_B_INFRA_OFFLINE                  = 50, // B面短料光电板离线
        ERR_TRAN_B_INFRA_LACK                     = 51, // B面残料光电缺失
        ERR_TRAN_A_PULL_CY_TIMEOUT                = 52, // A面定位气缸超时
        ERR_TRAN_B_PULL_CY_TIMEOUT                = 53, // B面定位气缸超时
        ERR_TRAN_A_DRUMP_CY_TIMEOUT               = 54, // A面漏料气缸超时
        ERR_TRAN_B_DRUMP_CY_TIMEOUT               = 55, // B面漏料气缸超时 
        ERR_TRAN_A_SHORT_LEAVE                    = 56, // A面短料光电剩料
        ERR_TRAN_B_SHORT_LEAVE                    = 57, // B面短料光电剩料
        ERR_TRAN_SAFE                             = 58, // 安全光电异常
        ERR_TRAN_BG_INTERFER                      = 59, // 与盲抓干涉
        ERR_TRAN_PK_RATE                          = 60, // 上料率异常
        ERR_TRAN_SHORT_RATE                       = 61, // 短支率异常
        ERR_TRAN_UNFORM_RATE                      = 62, // 残支率异常
        
    #endif

    #if 1 /* Pack */
        ERR_PACK_EMG                              = 80,  // 急停按钮按下
        ERR_PACK_NGCY1_TIMEOUT                    = 98,
        ERR_PACK_NGCY2_TIMEOUT                    = 99,
        ERR_CAM_FIFO                              = 100,   // 相机FIFO异常
        ERR_GW_FIFO                               = 101,   // 弓弯FIFO异常
        ERR_THIN_FIFO                             = 102,   // 薄料FIFO异常 
        ERR_CAM_ENC                               = 103,   // 相机码盘异常    
        ERR_NG_ENC                                = 104,   // 踢料码盘异常               
        ERR_PACK_TRANCY_TIMEOUT                   = 105,   // 链条理料气缸超时
        ERR_FC_ENC                                = 106,   // 前道链条卡料或码盘异常
        ERR_LC_ENC                                = 107,   // 后道链条卡料或码盘异常
        ERR_CAM_GW_ACK                            = 108,   // 上位机读取弓弯失败
        ERR_FPACK_SKIP                            = 109,   // 链条跳齿
        ERR_FC_STEP                               = 110,   // 前道链条电机异常 
        ERR_LC_STEP                               = 111,   // 后道链条电机异常
        ERR_CAM_RESET                             = 114,   // 相机复位失败
        ERR_CAM_TIMEOUT                           = 115,   // 相机通讯超时
        ERR_LC_STUCK                              = 116,  // 后道链条电机卡转

        ERR_CAM_OUTLINE                           = 210,   // 上位机离线
        
    #endif
    #if 1 /* 顺头链条 */
       ERR_SPACK_EMG                              = 220,  // 急停按钮按下
       ERR_SPACK_CY_TIMEOUT                       = 221,  // 手臂气缸超时
       ERR_SPACK_FC_ENC                           = 222,  // 前道链条卡料或码盘异常
       ERR_SPACK_LC_ENC                           = 223,  // 后道链条卡料或码盘异常  
       ERR_SPACK_LC_STUCK                         = 224,  // 后道链条电机卡转 
       ERR_SPACK_OUTLINE                          = 225,  // 顺头链条机离线    
       ERR_SPACK_FC_STEP                          = 226,   // 前道链条电机异常 
       ERR_SPACK_LC_STEP                          = 227,   // 后道链条电机异常 
    #endif

    #if 1 /**/
        ERR_CAM_BL_LEFT                            = 243,   // 光源落料
        ERR_CAM_QUALITY                            = 244,   // 质量异常
    #endif
};
#endif
#ifdef EXT_ERR_DEFINE
const char *ErrMessage[] = {
/*   0 */    "OK",
/*   1 */   "设备离线",
/*   2 */   "离线",   // 左中间工位
/*   3 */   "离线",  // 右中间工位
/*   4 */   "AL链条机离线",
/*   5 */   "BL链条机报警",
/*   6 */   "AR链条机报警",
/*   7 */   "BR链条机报警",
/*   8 */   "上位机离线",
/*   9 */   "PLC网络断开",
/**/
/*  10 */   "左顺头链条机离线",
/*  11 */   "右顺头链条机离线",
/*  12 */   "",
/*  13 */   "",
/*  14 */   "",
/*  15 */   "",
/*  16 */   "",
/*  17 */   "",
/*  18 */   "",
/*  19 */   "",
/* == 盲抓 ==*/
/*  20 */   "急停按钮按下",
/*  21 */   "A面伺服报警",
/*  22 */   "B面伺服报警",
/*  23 */   "A面气缸超时",
/*  24 */   "B面气缸超时",
/*  25 */   "A面与中间工位干涉",
/*  26 */   "料斗料不足",

/*  27 */   "",
/*  28 */   "",
/*  29 */   "",
/*  30 */   "",
/*  31 */   "",
/*  32 */   "",
/*  33 */   "",
/*  34 */   "",
/*  35 */   "",
/*  36 */   "",
/*  37 */   "",
/*  38 */   "",
/*  39 */   "",

/* ==== 中间工位 ====  */
/*  40 */   "急停按钮按下",
/*  41 */   "手臂伺服报警",
/*  42 */   "上下气缸超时",
/*  43 */   "检测气缸超时",       
/*  44 */   "左IO模块离线",       
/*  45 */   "右IO模块离线",
/*  46 */   "A面链条机离线",
/*  47 */   "B面链条机离线",      
/*  48 */   "A面短料光电板离线",
/*  49 */   "A面短料光电缺失",
/*  50 */   "B面短料光电板离线",
/*  51 */   "B面残料光电缺失",
/*  52 */   "A面定位气缸超时",
/*  53 */   "B面定位气缸超时",
/*  54 */   "A面漏料气缸超时",
/*  55 */   "B面漏料气缸超时",
/*  56 */   "A面短料光电剩料",
/*  57 */   "B面短料光电剩料",
/*  58 */   "安全光电异常",
/*  59 */   "与盲抓干涉",
/*  60 */   "上料率异常",
/*  61 */   "短支率异常",
/*  62 */   "残支率异常",
/*  63 */   "",
/*  64 */   "",
/*  65 */   "",
/*  66 */   "",
/*  67 */   "",
/*  68 */   "",
/*  69 */   "",
/*  70 */   "",
/*  71 */   "",
/*  72 */   "",
/*  73 */   "",
/*  74 */   "",
/*  75 */   "",
/*  76 */   "",
/*  77 */   "",
/*  78 */   "",
/*  79 */   "",
/*  80 */   "急停按钮按下",
/*  81 */   "抓取气缸超时",
/*  82 */   "放置气缸超时",
/*  83 */   "料仓定位气缸超时",
/*  84 */   "压紧气缸超时",
/*  85 */   "平台气缸超时",
/*  86 */   "料仓平台位置不确定",
/*  87 */   "料仓电机离线",
/*  88 */   "料仓电机过热",
/*  89 */   "料仓电机开路",
/*  90 */   "料仓电机过载",
/*  91 */   "料仓手臂电机离线",
/*  92 */   "料仓手臂电机过热",
/*  93 */   "料仓手臂电机开路",
/*  94 */   "料仓手臂电机过载",
/*  95 */   "料仓顶部光电异常",
/*  96 */   "料仓电机上升超时",
/*  97 */   "无空用料仓",
/*  98 */   "手臂不在安全位置",
/*  99 */   "踢料气缸超时",
/* 100 */   "相机队列异常",
/* 101 */   "弓弯队列异常",
/* 102 */   "薄料队列异常",
/* 103 */   "相机码盘异常",
/* 104 */   "踢料码盘异常",
/* 105 */   "链条理料气缸超时", 
/* 106 */   "前道链条卡料或码盘异常",
/* 107 */   "后道链条卡料或码盘异常",   

/* 108 */   "上位机读取弓弯失败",
/* 109 */   "链条跳齿",
/* 110 */   "前道链条电机异常",
/* 111 */   "后道链条电机异常",
/* 112 */   "料仓与手臂干涉",
/* 113 */   "料仓电机动作超时",
/* 114 */   "相机复位失败",
/* 115 */   "相机通讯超时",
/* 116 */   "",
/* 117 */   "",
/* 118 */   "",
/* 119 */   "",
/* 120 */   "",
/* 121 */   "",
/* 122 */   "",
/* 123 */   "",
/* 124 */   "",
/* 125 */   "",
/* 126 */   "",
/* 127 */   "",
/* 128 */   "",
/* 129 */   "",
/* 130 */   "",
/* 131 */   "",
/* 132 */   "",
/* 133 */   "",
/* 134 */   "",
/* 135 */   "",
/* 136 */   "",
/* 137 */   "",
/* 138 */   "",
/* 139 */   "",
/* 140 */   "",
/* 141 */   "",
/* 142 */   "",
/* 143 */   "",
/* 144 */   "",
/* 145 */   "",
/* 146 */   "",
/* 147 */   "",
/* 148 */   "",
/* 149 */   "",
/* 150 */   "",
/* 151 */   "",
/* 152 */   "",
/* 153 */   "",
/* 154 */   "",
/* 155 */   "",
/* 156 */   "",
/* 157 */   "",
/* 158 */   "",
/* 159 */   "",
/* 160 */   "",
/* 161 */   "",
/* 162 */   "",
/* 163 */   "",
/* 164 */   "",
/* 165 */   "",
/* 166 */   "",
/* 167 */   "",
/* 168 */   "",
/* 169 */   "",
/* 170 */   "",
/* 171 */   "",
/* 172 */   "",
/* 173 */   "",
/* 174 */   "",
/* 175 */   "",
/* 176 */   "",
/* 177 */   "",
/* 178 */   "",
/* 179 */   "",
/* 180 */   "",
/* 181 */   "",
/* 182 */   "",
/* 183 */   "",
/* 184 */   "",
/* 185 */   "",
/* 186 */   "",
/* 187 */   "",
/* 188 */   "",
/* 189 */   "",
/* 190 */   "",
/* 191 */   "",
/* 192 */   "",
/* 193 */   "",
/* 194 */   "",
/* 195 */   "",
/* 196 */   "",
/* 197 */   "",
/* 198 */   "",
/* 199 */   "",
/* 200 */   "",
/* 201 */   "",
/* 202 */   "",
/* 203 */   "",
/* 204 */   "",
/* 205 */   "",
/* 206 */   "",
/* 207 */   "",
/* 208 */   "",
/* 209 */   "",
/* 210 */   "上位机离线",
/* 211 */   "",
/* 212 */   "",
/* 213 */   "",
/* 214 */   "",
/* 215 */   "",
/* 216 */   "",
/* 217 */   "",
/* 218 */   "",
/* 219 */   "",
/* 220 */   "急停按钮按下",
/* 221 */   "手臂气缸超时",
/* 222 */   "前道链条卡料或码盘异常",
/* 223 */   "后道链条卡料或码盘异常",
/* 224 */   "后道链条电机卡转",
/* 225 */   "顺头链条机离线",
/* 226 */   "前道链条电机异常",
/* 227 */   "后道链条电机异常",
/* 228 */   "",
/* 229 */   "",
/* 230 */   "",
/* 231 */   "",
/* 232 */   "",
/* 233 */   "",
/* 234 */   "",
/* 235 */   "",
/* 236 */   "",
/* 237 */   "",
/* 238 */   "",
/* 239 */   "",
/* 240 */   "相机离线",
/* 241 */   "正光源未开启",
/* 242 */   "背光源未开启",
/* 243 */   "光源落料",
/* 244 */   "质量异常",
/* 245 */   "残帧",
/* 246 */   "触发异常",
/* 247 */   "光源亮度异常",
/* 248 */   "",
/* 249 */   "",
/* 250 */   "",
/* 251 */   "",
/* 252 */   "",
/* 253 */   "",
/* 254 */   "",
/* 255 */   "",
};
#else 
   extern const char *ErrMessage[];
#endif

#ifdef __cplusplus
}
#endif 
#endif
