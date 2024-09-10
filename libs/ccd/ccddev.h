#ifndef CCDDEV_H
#define CCDDEV_H

#include <stdio.h>
#include <string>
#include <strings.h>
#include <iostream>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include "ccddev_c.h"

using namespace std;

struct CCD_INFO{
    string name;     //ccd name
    string cmosName;
    string deviceName, productDate, sncode;
    int width;
    int height;
    unsigned int *fb;
    unsigned char bpp; // bytes per pixel
    unsigned int exposeTime;
    TRIG_MOD trigMode;
    COLOR_TYPE colorType;
    DATA_ORDER dataOrder;
    unsigned int darkCorner;
    unsigned int levelTran;
    int isColor;
    int ccdSel;
};


class ccddev
{
private:
    int fp_ccddev;
    int bAuth;
    int (* intrFuncList[8])(int);
    pthread_t irq_thread = NULL;
    int pthd_val;
    int INTR_Enable_1(CCD_IO ch);
    int INTR_Disable_1(CCD_IO ch);
    static void * irq_Func(void * __this);

public:
    struct CCD_INFO info;

public:
    ccddev();
    int Initial(string devName);
    int CCD_Shutdown();
    int CCD_WriteRegist(int r, int val);
    int CCD_CTL_WriteReg(int r, int val);
    int CCD_CTL_ReadReg(int r, int *val);
    int CCD_PHY_WriteReg(unsigned int r, unsigned int val);
    int CCD_PHY_ReadReg(unsigned int r, unsigned int *val);
    int CCD_GetFrameBuf(unsigned int *fb);

    //========= TRIG ===========================
    int TRIG_Trig();
    int TRIG_SetMode(TRIG_MOD mod, unsigned short trigDelay);
    int TRIG_GetMode(TRIG_MOD *m);
    //=========   CCD IDENTIFY  ===============
    int CCD_GetIdentify(unsigned char *id);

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
    //======== GPIO  =================
    int GPIO_GetInput();
    int GPIO_GetInput_b(CCD_IO ch);
    int GPIO_SetOutput(unsigned int val);
    int GPIO_SetOutput_b(CCD_IO ch, unsigned int val);
    int GPIO_SetType(CCD_IO ch, CCD_IOTYPE type,LEVEL_TYPE level);
    int CCD_SetResolution(int xStart, int xEnd, int yStart, int yEnd);
    int INTR_SetSensitive(CCD_IO ch, INTR_SENS trigTyp, void *func);

    int INTR_Enable(CCD_IO ch, int (*func)(int x));
    int INTR_Disable(CCD_IO ch);

    int FLASH_SetMaxCurrent(unsigned short dac);
    int FLASH_SetBright(unsigned char bri);
    int FLASH_Open(FLASH_MOD mode);
    int FLASH_Close();
    //==========  Indicate light  ============
    int LIGHT_SetMode(LIGHT_MOD rMod, LIGHT_MOD gMod, LIGHT_MOD bMod);
    int LIGHT_SetSpeed(unsigned char rSpeed, unsigned char gSpeed, unsigned char bSpeed);
    int LIGHT_SetBright(unsigned short rBri, unsigned short gBri, unsigned short bBri);

    int	Get_DefeRes();
    int	Get_ThickRes();
    int Set_CateRes(int val);
    string CCD_GetLibVer();
    string CCD_GetDriverVer();
    string CCD_GetFPGAVer();
    int CCD_GetCmosID(unsigned char *ccdSel, char *l);
    int CCD_GetCmosInfo();

    static void print_t(const char * format, ...);

};





#endif // CCDDEV_H
