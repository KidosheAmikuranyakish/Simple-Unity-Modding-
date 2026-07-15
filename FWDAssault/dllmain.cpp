#include "dllmain.h"






DWORD WINAPI HackThread(LPVOID lpThreadParameter)
{
    Console();
    _Cheat = std::make_shared<Cheat>();
    _Cheat->OnRender([&](IDXGISwapChain* __this, UINT SyncInterval, UINT Flags) {
        auto PlayerListSnapShot = _Cheat->PlayerPool.getList();
        {
            float ClosestPlayer = FLT_MAX;
            _Cheat->PlayerTarget.pTarget = nullptr;
            _Cheat->PlayerTarget.pTarget = 0;
            for (auto Player : PlayerListSnapShot)
            {
                if (_Cheat->LocalPlayer->fields.localPlayer->fields.mainCamera == nullptr || Player == nullptr || !Player->fields.m_CachedPtr || !*(uintptr_t*)(Player->fields.m_CachedPtr)) continue;
                if (Player->fields.isMine) continue;
                auto sameTeam = reinterpret_cast<bool (*)(Player_o * a, Player_o * b)>(Global::Methods::PlayersOnSameTeam)(_Cheat->LocalPlayer, Player);
                if (Player->fields._health <= 0.f || sameTeam) continue;
                auto str = reinterpret_cast<Il2CppString*>(Player->fields._accountUsername->fields._value);
                if (!Player->fields.thirdPersonPlayer_Animator || !*(uintptr_t*)(Player->fields.thirdPersonPlayer_Animator->fields.m_CachedPtr)) continue;
                if (!Player->fields.thirdPersonPlayer_ThirdPersonBodyPartReferences->fields.m_CachedPtr) continue;
                auto vcHeadPosition = GetTransformPosition(Player->fields.forwardTransform);
                auto vcboneLeftFoot = GetTransformPosition(Player->fields.thirdPersonPlayer_ThirdPersonBodyPartReferences->fields.leftLowerLeg);
                auto vcboneRightFoot = GetTransformPosition(Player->fields.thirdPersonPlayer_ThirdPersonBodyPartReferences->fields.rightLowerLeg);
                auto vcOurHeadPosition = GetTransformPosition(_Cheat->LocalPlayer->fields.forwardTransform);

                Vector3 vecOut = {
                    ((vcboneLeftFoot.x + vcboneRightFoot.x) / 2.f),
                    ((vcboneLeftFoot.y + vcboneRightFoot.y) / 2.f),
                    ((vcboneLeftFoot.z + vcboneRightFoot.z) / 2.f),

                };



                auto vecScr = WorldToScreenUnity(_Cheat->LocalPlayer->fields.localPlayer->fields.mainCamera, vcHeadPosition);
                auto vecScr2 = WorldToScreenUnity(_Cheat->LocalPlayer->fields.localPlayer->fields.mainCamera, vecOut);

                float fixedY = (ImGui::GetIO().DisplaySize.y - vecScr.y);
                float fixedY2 = (ImGui::GetIO().DisplaySize.y - vecScr2.y);

                //                (vecScr.y - 100.f);
                //                (vecScr2.y + 100.f);


                if (vecScr.z < 0.0f) continue;

                float boxHeight = fabsf(fixedY - fixedY2); // altura da caixa

                Vector3 TL_v = { vecScr.x - (boxHeight / 4),fixedY ,0.f };
                Vector3 TR_v = { vecScr.x + (boxHeight / 4),fixedY  ,0.f };
                Vector3 BL_v = { vecScr2.x - (boxHeight / 4),fixedY2 ,0.f };
                Vector3 BR_v = { vecScr2.x + (boxHeight / 4),fixedY2 ,0.f };

                ImGui::GetBackgroundDrawList()->AddLine({ TL_v.x,TL_v.y }, { TR_v.x,TR_v.y }, IM_COL32(0, 244, 2, 255), 2.f);
                ImGui::GetBackgroundDrawList()->AddLine({ BL_v.x,BL_v.y }, { BR_v.x,BR_v.y }, IM_COL32(0, 244, 2, 255), 2.f);
                ImGui::GetBackgroundDrawList()->AddLine({ BL_v.x,BL_v.y }, { TL_v.x,TL_v.y }, IM_COL32(0, 244, 2, 255), 2.f);
                ImGui::GetBackgroundDrawList()->AddLine({ BR_v.x,BR_v.y }, { TR_v.x,TR_v.y }, IM_COL32(0, 244, 2, 255), 2.f);
                ImGui::GetBackgroundDrawList()->AddLine({ ImGui::GetIO().DisplaySize.x * 0.5f,ImGui::GetIO().DisplaySize.y }, { vecScr.x,fixedY2 }, IM_COL32(0, 244, 2, 255), 2.f);



                auto xName = (ImGui::CalcTextSize(str->CString().c_str()).x * 0.5f);
                ImVec2 txtPos(vecScr.x - xName, (fixedY - 1.5f));
                _Cheat->RenderOverlayText(txtPos, IM_COL32(255, 255, 0, 255), true, str->CString().c_str(), (const char*)0, 2.f);
            }
        }


        std::string  fps = std::format("FPS -> {}", ImGui::GetIO().Framerate);
        ImVec2 fpsPos(50.f, 50.f);
        _Cheat->RenderOverlayText(fpsPos, IM_COL32(255, 255, 0, 255), true, fps.c_str(), (const char*)0, 2.f);

        auto flags = ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse;

        static int bTab = (0);
        });

    _Cheat->OnUpdate([&](void* __this, const void* method) {
        auto player = std::bit_cast<Player_o*>(__this);

        _Cheat->PlayerPool.addPlayer(player);
        if (player->fields.isMine) {
            _Cheat->LocalPlayer = player;
        }

        });

    _Cheat->OnDestroy([&](void* __this, const void* method) {
        auto player = std::bit_cast<Player_o*>(__this);
        _Cheat->PlayerPool.clearList();
        });


    return 0x0;
}



BOOL APIENTRY DllMain(HMODULE hModule, DWORD  ul_reason_for_call, LPVOID lpReserved)
{
    if (ul_reason_for_call == DLL_PROCESS_ATTACH)
    {
        DisableThreadLibraryCalls(hModule);
        CreateThread(NULL, NULL, HackThread, hModule, NULL, nullptr);
    }
    return TRUE;
}

