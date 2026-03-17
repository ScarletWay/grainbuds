#include "algoadapter.h"
#include "stdio.h"
using namespace Speedpro::Venus::GrainBuds;

#define pat_dir QApplication::applicationDirPath() + "/"
//#define pat_dir "/mnt/pat_dir/grainbuds/%1/%2/"

algoAdapter::algoAdapter(ALGO_TYPE type_, CameraSource camSource)
{
    qRegisterMetaType<GrainBudsResult>("GrainBudsResult");
    _algoType = type_;
    _cameraSource = camSource;
}

void algoAdapter::init()
{
    _ac = new FLDA::flda;
    _acPram = new KFS::FLDParam;
    _am = new BLDA::blda;
    _amPram = new KFS::BLDParam;
    _initTime = QDateTime::currentDateTime().toString("_yyyyMMddhhmmss");
}

void algoAdapter::algoInit()
{
    QStringList featNameList;
    QString patDir = pat_dir + SP_GRAINBUDS_ALGOTYPE + "/AM";
    bool res = false;
    //am
    if(_algoType == ALGO_TYPE::AM)
    {
        if(_am)
            delete _am;
        if(_amPram)
            delete _amPram;
        _am = new BLDA::blda;
        _amPram = new KFS::BLDParam;

        _am_u.w = 1280;
        _am_u.h = 376;
        _am_u.d = 24;
        _am_u.spp = 3;
        _am_u.wpl = (_am_u.w * 24 + 31) / 32;
        if(!_am_u.data)
            _am_u.data = new l_uint32[_am_u.wpl * _am_u.h * 4];
        _am->outInit(patDir.toLatin1().data(),QDate::currentDate().toString("yyyyMMdd").toLatin1().data());
        _am->preset(*_amPram);
        _am->loadPram(*_amPram);
        if (0 == _am->setPram(*_amPram))
            res = true;
        else
            res = false;
        for(int i = 0; i < KFS::BLD_TOTAL; i++)
            featNameList.append(KFS::bldfeat[i]);
//        SP_LOG_INFO("algo version is:" + _am->getVersion());
    }

    //ac
    if(_algoType == ALGO_TYPE::AC)
    {
        if(_ac)
           delete _ac;
        if(_acPram)
            delete _acPram;
        _ac = new FLDA::flda;
        _acPram = new KFS::FLDParam;

        _ac_u.w = 1280;
        _ac_u.h = 376;
        _ac_u.d = 24;
        _ac_u.spp = 3;
        _ac_u.wpl = (_ac_u.w * 24 + 31) / 32;
        if(!_ac_u.data)
            _ac_u.data = new l_uint32[_ac_u.wpl * _ac_u.h * 4];//(l_uint32*)fastMalloc(_ac_u.wpl * _ac_u.h * 4);// new l_uint32[u.wpl * u.h * 4];
        //_ac_u.refcount = 1;
        patDir = pat_dir + SP_GRAINBUDS_ALGOTYPE + "/AC";
        _ac->preset(*_acPram);
        _ac->outInit(patDir.toLatin1().data(),QDate::currentDate().toString("yyyyMMdd").toLatin1().data());
        _ac->loadPram(*_acPram);
        if (0 == _ac->setPram(*_acPram))
            res = true;
        else
            res = false;
        for(int i = 0; i < KFS::FLD_TOTAL; i++)
            featNameList.append(KFS::fldfeat[i]);
    }

    if (_callStaticImg)
    {
        QString fn;
        if(SP_GRAINBUDS_ISSTATICIMGBMP)
        {
            //am
            if(_algoType == ALGO_TYPE::AM)
            {
                fn = pat_dir + SP_GRAINBUDS_ALGOTYPE + "/am.tif";
                QFileInfo fam(fn);
                if(fam.exists() == true)
                {
                    SP_LOG_INFO("am rehandle start");
                    IMG rgb;
                    rgb = pixRead(fn.toLatin1().data());


                    l_uint32* lnd, * lns;
                    l_uint32** lnp;
                    lnp = (l_uint32**)pixGetLinePtrs(rgb.u, NULL);

                    _am_u.w = rgb.w;
                    _am_u.h = rgb.h;
                    _am_u.d = 24;
                    _am_u.spp = 3;
                    _am_u.wpl = (_am_u.w * 24 + 31) / 32;
                    _am_u.data = new l_uint32[_am_u.wpl * _am_u.h * 4];// new l_uint32[u.wpl * u.h * 4];
                    //  _am_u.refcount = 1;

                    _am_u.h = rgb.h;

                    if (rgb.d > 8) {
                        for (int m = 0; m < _am_u.h; m++)
                        {
                            lns = (l_uint32*)lnp[m];
                            lnd = m * _am_u.wpl + _am_u.data;
                            for (int n = 0; n < _am_u.w; n++)
                            {
                                ((l_uint8*)lnd)[n * 3] = GET_DATA_BYTE(lns + n, COLOR_BLUE);
                                ((l_uint8*)lnd)[n * 3 + 1] = GET_DATA_BYTE(lns + n, COLOR_GREEN);
                                ((l_uint8*)lnd)[n * 3 + 2] = GET_DATA_BYTE(lns + n, COLOR_RED);
                            }
                        }
                    }
                    else {
                        for (int m = 0; m < rgb.h; m++)
                        {
                            lns = (l_uint32*)lnp[m];
                            lnd = m * _am_u.wpl + _am_u.data;
                            for (int n = 0; n < rgb.w; n++)
                            {
                                ((l_uint8*)lnd)[n * 3] = GET_DATA_BYTE(lns, n);
                                ((l_uint8*)lnd)[n * 3 + 1] = GET_DATA_BYTE(lns, n);
                                ((l_uint8*)lnd)[n * 3 + 2] = GET_DATA_BYTE(lns, n);
                            }
                        }
                    }
                    SP_LOG_INFO("am rehandle end");
                    //                    LEPT_FREE(lnp);

                    //                    IMG src = &_am_u;
                    //                    SP_PRINT("am start");
                    //                    int ret = _am->doNext(src, fn.toLatin1().data());
                    //                    RES res;
                    //                    if (ret == 0)
                    //                    {
                    //                        res = _am->getLvl();
                    //                        SP_PRINT("am lvl is:" + QString::number(res.lvl));
                    //                    }
                    //                    else
                    //                        res.lvl = ret;
                }
                else
                {
                    SP_LOG_ERROR("am.tif is not exsist");
                }

            }
            //ac
            if(_algoType == ALGO_TYPE::AC)
            {
                fn = pat_dir + SP_GRAINBUDS_ALGOTYPE + "/ac.tif";
                QFileInfo fac(fn);
                if(fac.exists() == true)
                {
                    SP_LOG_INFO("ac rehandle start");
                    IMG rgb;
                    rgb = pixRead(fn.toLatin1().data());

                    l_uint32* lnd, * lns;
                    l_uint32** lnp;
                    lnp = (l_uint32**)pixGetLinePtrs(rgb.u, NULL);

                    _ac_u.w = rgb.w;
                    _ac_u.h = rgb.h;
                    _ac_u.d = 24;
                    _ac_u.spp = 3;
                    _ac_u.wpl = (_ac_u.w * 24 + 31) / 32;
                    //                    _ac_u.data = (l_uint32*)_fastMalloc(_ac_u.wpl * _ac_u.h * 4);// new l_uint32[u.wpl * u.h * 4];
                    //  _ac_u.refcount = 1;

                    _ac_u.h = rgb.h;
                    for (int i = 0; i < _ac_u.h; i++)
                    {
                        lns = lnp[i];
                        lnd = i * _ac_u.wpl + _ac_u.data;
                        for (int j = 0; j < _ac_u.w; j++)
                        {
#if 1
                            ((l_uint8*)lnd)[j * 3] = GET_DATA_BYTE(lns + j, COLOR_BLUE);
                            ((l_uint8*)lnd)[j * 3 + 1] = GET_DATA_BYTE(lns + j, COLOR_GREEN);
                            ((l_uint8*)lnd)[j * 3 + 2] = GET_DATA_BYTE(lns + j, COLOR_RED);
#else
                            ((l_uint8*)lnd)[j * 3] = GET_DATA_BYTE(lns + j, COLOR_RED);
                            ((l_uint8*)lnd)[j * 3 + 1] = GET_DATA_BYTE(lns + j, COLOR_GREEN);
                            ((l_uint8*)lnd)[j * 3 + 2] = GET_DATA_BYTE(lns + j, COLOR_BLUE);
#endif
                        }
                    }

                    SP_LOG_INFO("am rehandle end");
                    //printf("info  w = %d  h = %d d = %d\n", u->w, u->h, u->d);
                    //                    IMG src_ac  = &_ac_u;
                    //                    LEPT_FREE(lnp);

                    //                    SP_PRINT("ac start");
                    //                    int ret = _ac->doNext(src_ac, fn.toLatin1().data());
                    //                    RES res;
                    //                    if (ret == 0)
                    //                    {
                    //                        res = _ac->getLvl();
                    //                        SP_PRINT("ac lvl is:" + QString::number(res.lvl));
                    //                    }
                    //                    else
                    //                        res.lvl = ret;
                }
                else
                {
                    SP_LOG_ERROR("ac.tif is not exsist");
                }
            }
            //bc
            if(_algoType == ALGO_TYPE::BC)
            {
                fn = pat_dir + SP_GRAINBUDS_ALGOTYPE + "/bc.tif";
                QFileInfo fbc(fn);
                if(fbc.exists() == true)
                {
                    IMG rgb;
                    rgb = pixRead(fn.toLatin1().data());

                    l_uint32* lnd, * lns;
                    l_uint32** lnp;
                    lnp = (l_uint32**)pixGetLinePtrs(rgb.u, NULL);

                    _bc_u.w = rgb.w;
                    _bc_u.h = rgb.h;
                    _bc_u.d = 24;
                    _bc_u.spp = 3;
                    _bc_u.wpl = (_bc_u.w * 24 + 31) / 32;
                    // _bc_u.data = (l_uint32*)_fastMalloc(_bc_u.wpl * _bc_u.h * 4);// new l_uint32[u.wpl * u.h * 4];
                    //                    _bc_u.refcount = 1;

                    _bc_u.h = rgb.h;
                    for (int i = 0; i < _bc_u.h; i++)
                    {
                        lns = lnp[i];
                        lnd = i * _bc_u.wpl + _bc_u.data;
                        for (int j = 0; j < _bc_u.w; j++)
                        {
#if 1
                            ((l_uint8*)lnd)[j * 3] = GET_DATA_BYTE(lns + j, COLOR_BLUE);
                            ((l_uint8*)lnd)[j * 3 + 1] = GET_DATA_BYTE(lns + j, COLOR_GREEN);
                            ((l_uint8*)lnd)[j * 3 + 2] = GET_DATA_BYTE(lns + j, COLOR_RED);
#else
                            ((l_uint8*)lnd)[j * 3] = GET_DATA_BYTE(lns + j, COLOR_RED);
                            ((l_uint8*)lnd)[j * 3 + 1] = GET_DATA_BYTE(lns + j, COLOR_GREEN);
                            ((l_uint8*)lnd)[j * 3 + 2] = GET_DATA_BYTE(lns + j, COLOR_BLUE);
#endif
                        }
                    }
                    //printf("info  w = %d  h = %d d = %d\n", u->w, u->h, u->d);
                    //                    IMG src_bc  = &_bc_u;
                    //                    LEPT_FREE(lnp);

                    //                    SP_PRINT("bc start");
                    //                    int ret = _bc->doNext(src_bc, fn.toLatin1().data());
                    //                    RES res;
                    //                    if (ret == 0)
                    //                    {
                    //                        res = _bc->getLvl();
                    //                        SP_PRINT("bc lvl is:" + QString::number(res.lvl));
                    //                    }
                    //                    else
                    //                        res.lvl = ret;
                }
                else
                {
                    SP_LOG_INFO("bc.tif is not exsist");
                }
            }
        }
        else
        {
            char * charRaw = new char[_imgSize];
            _pFrame_ac = new unsigned int[_imgSize / 4];
            _pFrame_am = new unsigned int[_imgSize / 4 ];
            QFile ffld("ac.raw");
            if(ffld.exists() == true)
            {
                ffld.open(QIODevice::OpenModeFlag::ReadOnly);
                ffld.read(charRaw, _imgSize);
                memcpy(_pFrame_ac,charRaw,_imgSize);
                ffld.close();
            }
            else
            {
                SP_LOG_ERROR("ac.raw is not exsist");
            }

            QFile fbld("am.raw");
            if(fbld.exists() == true)
            {
                fbld.open(QIODevice::OpenModeFlag::ReadOnly);
                fbld.read(charRaw, _imgSize);
                memcpy(_pFrame_am,charRaw,_imgSize);
                fbld.close();
            }
            else
            {
                SP_LOG_ERROR("am.raw is not exsist");
            }
            delete [] charRaw;
        }
        QList<unsigned int*> l;
        l.append(_pFrame_am);
        l.append(_pFrame_ac);
        emit staticAddrReady(l);
    }

    if(res)
        emit InitReady(_algoType,featNameList);
    else
        emit InitReady(ALGO_TYPE::DEFAULT,featNameList);
}

void algoAdapter::resetStatCnt()
{
}

bool ensureDirExists(const QString& path)
{
    QDir dir;
    if (dir.exists(path))
        return true;

    return dir.mkpath(path);
}

void algoAdapter::callAlgo(FRAME_MSG & pframe)
{
    cv::Mat mat;// = new Mat;
    if(!SP_GRAINBUDS_ISFAKEPIC  || !SP_GRAINBUDS_ISAUTOTRIG)
    {
        cv::Mat tmp(pframe.nHeight, pframe.nWidth, CV_8UC1, (void*)pframe.pImgBuf, pframe.nWidth);
        if (pframe.nPixelFormat == GX_PIXEL_FORMAT_BAYER_GB8)
        {
            cv::cvtColor(tmp, mat, cv::COLOR_BayerGB2RGB);
        }
        else if (pframe.nPixelFormat == GX_PIXEL_FORMAT_BAYER_RG8)
        {
            cv::cvtColor(tmp, mat, cv::COLOR_BayerRG2RGB);
        }
        else
        {
            tmp.copyTo(mat);
        }

#if 1
        QString fileName = "/run/user/1000/" + cameraSourceLabel(_cameraSource);
        if (!ensureDirExists(fileName)) {
            qDebug() << "创建目录失败";
        }
        switch (pframe.type) {
        case AM:
            fileName = fileName + "/am" + _initTime + ".tif";
            cv::imwrite(fileName.toStdString(),mat);
            break;
        case AC:
            fileName = fileName + "/ac" + _initTime + ".tif";
            cv::imwrite(fileName.toStdString(),mat);
            break;
        default:
            break;
        }
#endif
    }
    _isAlgoRunning = true;
    int ret = -1;
    RES res;
    char * f = "icss";
    switch (pframe.type) {
    case ALGO_TYPE::AM:
    {
        SP_LOG_INFO("AM started.");
        if(SP_GRAINBUDS_ISFAKEPIC  || SP_GRAINBUDS_ISAUTOTRIG)
        {
            IMG src = &_am_u;
            ret = _am->doNext(src, f);
        }
        else
        {
            cv::Mat result;
            mat.convertTo(result,-1,SP_GRAINBUDS_BACK_COEF);
            ret = _am->doNext(result, f);
        }
        if (ret == 0)
        {
            res = _am->getLvl();

        }
        else
        {

            res.lvl = ret;
        }
        SP_LOG_INFO("am lvl is:" + QString::number(res.lvl));
    }
        break;
    case ALGO_TYPE::AC:
    {
        SP_LOG_INFO("AC started.");
        if(SP_GRAINBUDS_ISFAKEPIC  || SP_GRAINBUDS_ISAUTOTRIG)
        {
            IMG src = &_ac_u;
            ret = _ac->doNext(src, f);
        }
        else
        {
            cv::Mat result;
            mat.convertTo(result,-1,SP_GRAINBUDS_FRONT_COEF);
            ret = _ac->doNext(result, f);
        }
        if (ret == 0)
        {
            res = _ac->getLvl();
        }
        else
            res.lvl = ret;
        SP_LOG_INFO("ac lvl is:" + QString::number(res.lvl));
    }
        break;
    default:
        break;
    }

    GrainBudsResult defect;
    defect.type = pframe.type;
    defect.level = res.lvl;
    defect.res = res;
    defect.time = pframe.time;
    //SP_PRINT("lvl is :" + QString::number(res.lvl));
    emit resultReady(defect);
    _isAlgoRunning = false;
}

void algoAdapter::setSingleDebug(bool open)
{
    _isSingleDebug = open;
    _serialId = 0;
}

QList <unsigned int*> algoAdapter::getStaticAddr()
{
    QList <unsigned int*> l;
    l.append(_pFrame_am);
    l.append(_pFrame_ac);
    return l;
}
