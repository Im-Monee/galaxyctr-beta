#pragma once

#include "Game/NameObj/NameObj.hpp"
#include <JSystem/JGeometry/TVec.hpp>

class AreaObj;
class AreaObjMgr;

typedef AreaObjMgr* (*ManagerCreatorFuncPtr)(s32, const char*);

struct Name2CreateManagerFunc {
    /* 0x0 */ const char* mName;
    /* 0x4 */ s32 _4;
    /* 0x8 */ ManagerCreatorFuncPtr mCreateFunc;
};

class AreaObjContainer : public NameObj {
public:
    /// @brief Creates a new `AreaObjContainer`.
    /// @param pName A pointer to the null-terminated name of the object.
    AreaObjContainer(const char* pName);

    /// @brief Intializes the `AreaObjContainer` while being placed into a scene.
    /// @param rIter The reference to an iterator over a `JMapInfo`.
    virtual void init(const JMapInfoIter& rIter);

    AreaObjMgr* getManager(const char*) const;
    AreaObj* getAreaObj(const char*, const TVec3f&) const;

private:
    /* 0x00C */ AreaObjMgr* mManagerArray[0x50];
    /* 0x14C */ u32 mNumManagers;
    // 3DS: remembered answers of getManager (AreaObjContainer.cpp). The Wii scans up to 67
    // managers with strstr on every query, and Mario asks several times each frame. A slot is used
    // only when its saved copy of the name equals the asked name, so the answer is always the same.
#ifdef __3DS__
    struct ManagerCache3DS {
        const char* mName;
        AreaObjMgr* mManager;
        char mCopy[32];
    };
    mutable ManagerCache3DS mManagerCache3DS[16];
#endif
};

namespace MR {
    AreaObjContainer* getAreaObjContainer();

    template < typename T >
    T* getAreaObj(const char* pName, const TVec3f& rVec) {
        return static_cast< T* >(getAreaObjContainer()->getAreaObj(pName, rVec));
    }
};  // namespace MR
