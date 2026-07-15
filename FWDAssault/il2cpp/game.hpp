#pragma once
#include "../il2cppdumped/il2cpp.h"
#include <mutex>
#include <vector>
#include "Vector2.h"
#include "Vector3.h"

template <class T>
class playerList{
private:
    mutable std::mutex m;
    std::vector <T*> m_Players;
public:
    playerList() = default;
    ~playerList() = default;

    //Clear List
    void clearList(){
        std::lock_guard<std::mutex> lock(m);
        this->m_Players.clear();
    }

    //Add new Player
    void addPlayer(T* p){
        std::lock_guard<std::mutex> lock(m);
        if(std::find(m_Players.begin(),m_Players.end(),p) == m_Players.end())
        {
            m_Players.push_back(p);
        }
    }

    // Get player list size
    size_t getSize() const {
        return m_Players.size();
    }

    // Get Player List
    const std::vector <T*> &getList() const {
        std::lock_guard<std::mutex> lock(m);
        return m_Players;
    }
};




// Requires il2cpp-resolver

/*
inline Unity::il2cppClass* findClass(const std::string& Module,const std::string& Class, const std::string& namespaze)
{
    std::vector<Unity::il2cppClass*> m_vClasses;
    IL2CPP::Class::FetchClasses(&m_vClasses, Module.c_str(), namespaze.c_str());
    for (auto *clazz : m_vClasses)
    {
        if (Class == clazz->m_pName)
        {
            return clazz;
        }
    }
    return nullptr;
}
*/
// Unity Utils


// for animator.
namespace HumanBodyBones {
    enum Part : std::uint8_t
    {
        Hip = 0,
        LeftUpperLeg = 1,
        RightUpperLeg = 2,
        LeftLowerLeg = 3,
        RightLowerLeg = 4,
        LeftFoot = 5,
        RightFoot = 6,
        Spine = 7,
        Chest = 8,
        UpperChest = 54,
        Neck = 9,
        Head = 10,
        LeftShoulder = 11,
        RightShoulder = 12,
        LeftUpperArm = 13,
        RightUpperArm = 14,
        LeftLowerArm = 15,
        RightLowerArm = 16,
        LeftHand = 17,
        RightHand = 18,
        LeftToes = 19,
        RightToes = 20,
        LeftEye = 21,
        RightEye = 22,
        Jaw = 23,
        LeftThumbProximal = 24,
        LeftThumbIntermediate = 25,
        LeftThumbDistal = 26,
        LeftIndexProximal = 27,
        LeftIndexIntermediate = 28,
        LeftIndexDistal = 29,
        LeftMiddleProximal = 30,
        LeftMiddleIntermediate = 31,
        LeftMiddleDistal = 32,
        LeftRingProximal = 33,
        LeftRingIntermediate = 34,
        LeftRingDistal = 35,
        LeftLittleProximal = 36,
        LeftLittleIntermediate = 37,
        LeftLittleDistal = 38,
        RightThumbProximal = 39,
        RightThumbIntermediate = 40,
        RightThumbDistal = 41,
        RightIndexProximal = 42,
        RightIndexIntermediate = 43,
        RightIndexDistal = 44,
        RightMiddleProximal = 45,
        RightMiddleIntermediate = 46,
        RightMiddleDistal = 47,
        RightRingProximal = 48,
        RightRingIntermediate = 49,
        RightRingDistal = 50,
        RightLittleProximal = 51,
        RightLittleIntermediate = 52,
        RightLittleDistal = 53,
        LastBone = 55,
    };
};

namespace Weapon {
    enum WeaponType : int32_t
    {
        None = 0,
        AK47 = 1,
        Vector = 2,
        DesertEagle = 3,
        FAMAS = 4,
        M4A1 = 5,
        M40 = 6,
        FragGrenade = 7,
        FiveSeven = 8,
        Spas12 = 9,
        MP7 = 10,
        C4 = 11,
        P250 = 12,
        M98 = 13,
        Knife = 14,
        CX70 = 15,
        A91 = 16,
        SmokeGrenade = 17,
        Flashbang = 18,
        PP2000 = 19,
        MP5K = 20,
        Karambit = 21,
        ButterflyKnife = 22,
        Tec9 = 23,
        M1014 = 24,
        RFB = 25,
        Glock = 26,
        Uzi = 27,
        FAL = 28,
        Hatchet = 29,
        MP9 = 30,
        P90 = 31,
        AWP = 32,
        Huntsman = 33,
        Beretta = 34,
        BrassKnuckles = 35,
        USP45 = 36,
        TecmixKnife = 37,
        KukriKnife = 38,
        IncendiaryGrenade = 39
    };
};



namespace Addresses {
    inline std::uintptr_t w2s_addr = 0;
    inline std::uintptr_t get_transform_addr = 0;
    inline std::uintptr_t get_transform_position_addr = 0;
    inline std::uintptr_t camera_addr = 0;
    inline std::uintptr_t get_bone_transform = 0;
    inline std::uintptr_t w2s_addr_injected = 0;
};


inline void PlayerHurt_FromPlayer(Player_o* __this, Player_o* damager, int32_t weaponType, Vector3 receiverLocalDamagePoint, float damage, bool headshot)
{
    reinterpret_cast<void (*) (Player_o *, Player_o *, int32_t, Vector3, float , bool )>
        (Global::Methods::PlayerHurtFromPlayer)
        (__this, damager, weaponType, receiverLocalDamagePoint, damage, headshot);
}


inline void* getCamera()
{
    if (Addresses::camera_addr)
    {
        return (((void* (*)())(Addresses::camera_addr))());
    }
    return nullptr;
}

inline Vector3 WorldToScreenUnity(void* camera, Vector3 Position, int32_t eye = 2)
{
    if (Addresses::w2s_addr)
    {
        return (((Vector3(*)(void*, Vector3,int32_t))(Addresses::w2s_addr))(camera, Position, eye));
    }
    return { 0.f,0.f,0.f };
}



inline void* GetTransform(void* object)
{
    if (Addresses::get_transform_addr)
    {
        return (((void* (*)(void*))(Addresses::get_transform_addr))(object));
    }
    return nullptr;
}

inline Vector3 GetTransformPosition(void* transform)
{
    if (Addresses::get_transform_position_addr)
    {
        return (((Vector3(*)(void*))(Addresses::get_transform_position_addr))(transform));
    }
    return { 0.f,0.f,0.f };
}

inline UnityEngine_Transform_o* GetBoneTransform(UnityEngine_Animator_o* _this, uint32_t part)
{
    if (Addresses::get_bone_transform)
    {
        return ((UnityEngine_Transform_o * (*)(UnityEngine_Animator_o*, uint32_t))(Addresses::get_bone_transform))(_this, part);
    }
    return nullptr;
}

inline bool m_CachedPtr(void* unity_obj) {
    return (unity_obj != nullptr && (*(uintptr_t*)((uintptr_t)unity_obj + 0x10)));
}
