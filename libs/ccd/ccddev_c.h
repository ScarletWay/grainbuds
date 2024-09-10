#ifndef CCDDEV_C_H
#define CCDDEV_C_H

#ifdef __cplusplus
extern "C"
{
#endif

typedef  enum{
    CCD_OK = 0,
    CCD_ERR_FILE_OPEN,    /*file open error*/
    ERR_UNDEF_GPIO,
    CCD_ERR_IOCTL,
    ERR_INVALID_IOTYPE,
    ERR_ADDR_NONE,
    ERR_FRAMEBUFF_ADDRESS,
    CCD_ERR_AUTH,
    ERR_INVALID_DEVICE
}CCD_ERR;
typedef enum {
    AWS_ON=1,
    AWS_OFF,
    TRIG
}FLASH_MOD;

typedef enum{
    OFF = 0,
    ON,
    BREATH,
    BLINK
}LIGHT_MOD;

typedef enum{
   IN0 = 0,
   IN1,
   OUT0 = 10,
   OUT1 = 11,
   OUT2,
   OUT3,
   SOFT_TRIG = 20,
   IMAGE
}CCD_IO;

typedef enum{
   GPIO = 0,
   EXPOSING,
   TRIG_READY,
   TRIG_INPUT,
   READOUT,
   IMAGING,
   STROBE,
}CCD_IOTYPE;



///////////////BY nngggg
typedef enum{
    HIGH ,
    LOW ,
}LEVEL_TYPE;

typedef enum{
    RISING,
    FALLING,
    HI_LEVEL,
    LOW_LEVEL
}INTR_SENS;  //interrupt sensitive type

typedef enum{
    HW_TRIG,
    SOFT_ONCE_TRIG,
    SOFT_AUTO_TRIG,
    STREAM
}TRIG_MOD;

////////////////wang
typedef enum{
    ARGB ,
    ARBG ,
    RGBA
}DATA_ORDER;

typedef enum{
    BW ,
    COLOR
}COLOR_TYPE;

int CCD_Initial();
int CCD_Shutdown();
int CCD_WriteRegist(int r, int val);
int CCD_CTL_WriteReg(int r, int val);
int CCD_CTL_ReadReg(int r, int *val);
//========= TRIG ===========================
int TRIG_Trig();
int TRIG_SetMode(TRIG_MOD mod, unsigned short trigDelay);
int TRIG_GetMode(TRIG_MOD *m);
//=========   CCD IDENTIFY  ===============
int CCD_GetIdentify(unsigned char *id);
int CCD_GetFrameBuf(unsigned int *fb);
int CCD_SetExposeTime(unsigned int ex_time);
int CCD_GetCcdSize(int *w, int *h);
int CCD_GetExposeTime(unsigned int *e);
int CCD_SetColorGain(int rGain, int gGain1, int gGain2, int bGain);
int CCD_TestPTN(int ptn, int red, int greenr, int blue, int greenb);
int	CCD_SetColorType(COLOR_TYPE mod0 ,DATA_ORDER mod1);
int CCD_SetRGB2GRAY(int hc);
//int	CCD_SetDataOrder(DATA_ORDER mod);
int	CCD_SetDarkCorner(int val);
int	CCD_SetLevelTran(int val);
int CCD_GetColorType(COLOR_TYPE *c ,DATA_ORDER *d);
//int CCD_GetDataOrder(DATA_ORDER *c);
int CCD_GetDarkCorner(int *c);
int CCD_GetBlackCorner(int *c);
int CCD_GetLevelTran(int *c);
int CCD_GetLibVer(char *l);
int CCD_GetDriverVer(char *ver);
int CCD_GetFPGAVer(char *l);
int CCD_GetCmosID(unsigned char *ccdSel, char *l);
int CCD_GetCmosInfo(unsigned int *ccdSel, unsigned int *wid, unsigned int *hig, char *l);

//======== GPIO  =================
int GPIO_GetInput();
int GPIO_GetInput_b(CCD_IO ch);
int GPIO_SetOutput(unsigned int val);
int GPIO_SetOutput_b(CCD_IO ch, unsigned int val);
int GPIO_SetType(CCD_IO ch, CCD_IOTYPE type,LEVEL_TYPE level);

int INTR_SetSensitive(CCD_IO ch, INTR_SENS trigTyp, void *func);
int INTR_Enable(CCD_IO ch, int (*func)(int x));
int INTR_Disable(CCD_IO ch);


int FLASH_SetMaxCurrent(unsigned short dac);
int FLASH_SetBright(unsigned char bri);
int FLASH_Open(FLASH_MOD mode);
int FLASH_Close();

//==========  Indicate light  ============
void LIGHT_SetMode(LIGHT_MOD rMod, LIGHT_MOD gMod, LIGHT_MOD bMod);
void LIGHT_SetSpeed(unsigned char rSpeed, unsigned char gSpeed, unsigned char bSpeed);
void LIGHT_SetBright(unsigned short rBri, unsigned short gBri, unsigned short bBri);

void CCD_Auto_Detect();

//walls use API
int	Get_DefeRes();
int	Set_CateRes(int val);

#ifdef __LIB_INFO__
    #ifdef __TIMESTAMP__
        #define lib_info(fmt,arg...)    PrintTimeStamp(); printf(fmt,##arg)
	#else
        //#define lib_info(fmt,arg...)    printf(fmt,##arg)
	#endif
#else
    #define lib_info(fmt,arg...)
#endif

#ifdef __LIB_ERR__
    #define lib_err(fmt, arg...)  printf(fmt,##arg)
#else
    #define lib_err(fmt, arg...)
#endif



#ifdef __cplusplus
}
#endif

#endif // CCDDEV_C_H
