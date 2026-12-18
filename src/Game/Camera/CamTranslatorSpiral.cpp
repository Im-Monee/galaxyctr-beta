#include "Game/Camera/CamTranslatorSpiral.hpp"
#include "Game/Camera/CameraParamChunk.hpp"

void CamTranslatorSpiral::setParam(const CameraParamChunk* pChunk) {
    CameraGeneralParam* general = pChunk->mGeneralParam;

#ifdef __3DS__
    // num1 packs two 16-bit times, the first in the high half. Reading its memory as two halves
    // takes them in the Wii's byte order, swapped on the little-endian 3DS, so the halves are read
    // by value (Cosmic Mario's race start in Honeyhive froze instead of turning, AppleBerries).
    s32 startTime = static_cast< s16 >(general->mNum1 >> 16);
    s32 endTime = static_cast< s16 >(general->mNum1);
#else
    s32 startTime = reinterpret_cast< s16* >(&general->mNum1)[0];
    s32 endTime = reinterpret_cast< s16* >(&general->mNum1)[1];
#endif

    mCamera->setParam(general->mNum2, startTime, endTime, general->mWPoint.y, general->mAxis.y, general->mWPoint.z, general->mAxis.z,
                      general->mWPoint.x, general->mAxis.x);
}

Camera* CamTranslatorSpiral::getCamera() const {
    return mCamera;
}
