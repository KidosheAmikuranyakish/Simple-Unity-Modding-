#include "Cheat.h"

std::shared_ptr<Cheat> _Cheat;


Cheat::Cheat()
{
    this->PlayerTarget.binside = 0;
    this->PlayerTarget.pTarget = nullptr;

    do
    {
        WindowTarget = FindWindowA("UnityWndClass", "Fwd Assault");
        Sleep(1);
    } while (!WindowTarget);

	IL2Cpp::Il2CppAttach();
	MH_Initialize();

    std::uintptr_t wndprocAddr = GetWindowLongPtrW(WindowTarget, GWLP_WNDPROC);
    std::println("wndprocAddr {}", wndprocAddr);
    oWNDPROC = (WNDPROC_t)wndprocAddr;

  
    //Initialize Vars
    Global::Methods::PlayerUpdate = (std::uintptr_t)IL2Cpp::Il2CppGetMethodOffset("Assembly-CSharp.dll", "", "Player", "Update", 0);
    Global::Methods::PlayerDestroy = (std::uintptr_t)IL2Cpp::Il2CppGetMethodOffset("Assembly-CSharp.dll", "", "Player", "OnDestroy", 0);

    Addresses::camera_addr = (std::uintptr_t)IL2Cpp::Il2CppGetMethodOffset("UnityEngine.CoreModule.dll", "UnityEngine", "Camera", "get_current", 0);
    Addresses::w2s_addr = (std::uintptr_t)IL2Cpp::Il2CppGetMethodOffset("UnityEngine.CoreModule.dll", "UnityEngine", "Camera", "WorldToScreenPoint", 2);
    Addresses::w2s_addr_injected = (std::uintptr_t)IL2Cpp::Il2CppGetMethodOffset("UnityEngine.CoreModule.dll", "UnityEngine", "Camera", "WorldToScreenPoint_Injected", 3);
    Addresses::get_bone_transform = (std::uintptr_t)IL2Cpp::Il2CppGetMethodOffset("UnityEngine.dll", "UnityEngine", "Animator", "GetBoneTransform", 1);
    Addresses::get_transform_position_addr = (std::uintptr_t)IL2Cpp::Il2CppGetMethodOffset("UnityEngine.CoreModule.dll", "UnityEngine", "Transform", "get_position", 0);

    Global::Methods::PlayersOnSameTeam = (std::uintptr_t)IL2Cpp::Il2CppGetMethodOffset("Assembly-CSharp.dll", "", "PlayerUtils", "PlayersOnSameTeam", 2);
    Global::Methods::PlayerHurtFromPlayer = (std::uintptr_t)IL2Cpp::Il2CppGetMethodOffset("Assembly-CSharp.dll", "", "Player", "PlayerHurtFromPlayer", 5);
    Global::Methods::LocalPlayerSetWeapon = (std::uintptr_t)IL2Cpp::Il2CppGetMethodOffset("Assembly-CSharp.dll", "", "LocalPlayer", "SetWeapon", 1);
    Global::Methods::FireBullet = (std::uintptr_t)IL2Cpp::Il2CppGetMethodOffset("Assembly-CSharp.dll", "", "BulletManager", "FireBullet", 5);



    std::println(
        " Global::Methods::PlayerUpdate  {} \n"
        " Global::Methods::PlayerDestroy {} \n"
        " Addresses::camera_addr  {} \n"
        " Addresses::w2s_addr {} \n"
        " Addresses::get_bone_transform {} \n"
        " Addresses::get_transform_position_addr {} \n"
        " Global::Methods::PlayersOnSameTeam {} \n"
        " Global::Methods::PlayerHurtFromPlayer {} \n"
        " Global::Methods::LocalPlayerSetWeapon {} \n"
        " Global::Methods::FireBullet {} \n",
        Global::Methods::PlayerUpdate,
        Global::Methods::PlayerDestroy,
        Addresses::camera_addr,
        Addresses::w2s_addr,
        Addresses::get_bone_transform,
        Addresses::get_transform_position_addr,
        Global::Methods::PlayersOnSameTeam,
        Global::Methods::PlayerHurtFromPlayer,
        Global::Methods::LocalPlayerSetWeapon,
        Global::Methods::FireBullet);

    //bool PlayerUtils__PlayersOnSameTeam(Player_o * a, Player_o * b, const MethodInfo * method);


    if (MH_CreateHook(reinterpret_cast<void**>(Global::Methods::PlayerUpdate),&hkPlayer__Update,reinterpret_cast<void**>(&oPlayer__Update)) != MH_OK) {
        std::println("[!] Falha ao instalar o hook");
    }
    if (MH_CreateHook(reinterpret_cast<void**>(Global::Methods::PlayerDestroy),&hkPlayer__OnDestroy,reinterpret_cast<void**>(&oPlayer__OnDestroy)) != MH_OK) {
        std::println("[!] Falha ao instalar o hook");
    }
    if (MH_CreateHook(oWNDPROC, &hkWNDPROC, reinterpret_cast<void**>(&oWNDPROC)) != MH_OK) {
        std::println("[!] Falha ao instalar o hook (oWNDPROC)");
    }
    if (MH_CreateHook(reinterpret_cast<void**>(Global::Methods::FireBullet), &hkBulletManagerFireBullet, reinterpret_cast<void**>(&oBulletManagerFireBullet)) != MH_OK) {
        std::println("[!] Falha ao instalar o hook");
    }




    this->InitD3DHook(); //remover o  directx11 hook se quiser o overlay de janela
    MH_EnableHook(MH_ALL_HOOKS);
    //std::thread(&Cheat::CreateRedenring, this).detach(); // ativar essa thread se quiser overlay de janela
    //std::thread(&Cheat::PeformLoop, this).detach(); // Teste...
}

Cheat::~Cheat()
{
	MH_Uninitialize();
}

void Cheat::PeformLoop()
{
}


// Creates Rendering Overlay
void Cheat::CreateRedenring()
{
    std::println("Created Rendering?");
    TransparentWindow transparentWnd("Alibaba", "UnityWndClass", true);
    D3D11Window d3d11Window(&transparentWnd);
    Overlay overlayy(d3d11Window.getWindow(), WindowTarget);

    /*int screenWidth = GetSystemMetrics(SM_CXSCREEN);
    int screenHeight = GetSystemMetrics(SM_CYSCREEN);
    SetWindowLongPtr(WindowTarget, GWL_STYLE, WS_POPUP | WS_VISIBLE);
    SetWindowLongPtr(WindowTarget, GWL_EXSTYLE, WS_EX_APPWINDOW);
    SetWindowPos(WindowTarget, HWND_TOP, 0, 0, screenWidth, screenHeight, SWP_FRAMECHANGED | SWP_SHOWWINDOW);
    */

    // setup imgui
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;

    ImGui_ImplDX11_Init(d3d11Window.mpDevice, d3d11Window.mpContext);
    ImGui_ImplWin32_Init(transparentWnd.getHwnd());

    static bool show = false;
    static bool MainFrame = false;

    while (d3d11Window.PollMessages())
    {
        if (GetForegroundWindow() != WindowTarget)
            if (GetForegroundWindow() == transparentWnd.getHwnd())
                MainFrame = true;
            else
                MainFrame = false;
        else
            MainFrame = true;

        if (!MainFrame) continue;

        if (show)
        {
            transparentWnd.EnableMessagesCapture();
        }
        else
            transparentWnd.DisableMessagesCapture();

        if (GetAsyncKeyState(VK_END) & 0x1)
            show = !show;


        if (GetAsyncKeyState(MK_LBUTTON))
            ImGui::GetIO().MouseDown[0] = true;
        else
            ImGui::GetIO().MouseDown[0] = false;


        ImGui_ImplWin32_NewFrame();
        ImGui_ImplDX11_NewFrame();
        ImGui::NewFrame();

        


        auto camera = getCamera();
        auto PlayerListSnapShot = PlayerPool.getList();
        {
            for (auto Player : PlayerListSnapShot)
            {
                if (_Cheat->LocalPlayer->fields.localPlayer->fields.mainCamera == nullptr || Player == nullptr || !Player->fields.m_CachedPtr || !*(uintptr_t*)(Player->fields.m_CachedPtr)) continue;
                if (Player->fields.isMine) continue;
                auto str = reinterpret_cast<Il2CppString*>(Player->fields._accountUsername->fields._value);
                if (!Player->fields.thirdPersonPlayer_Animator || !*(uintptr_t*)(Player->fields.thirdPersonPlayer_Animator->fields.m_CachedPtr)) continue;
                if (!Player->fields.thirdPersonPlayer_ThirdPersonBodyPartReferences->fields.m_CachedPtr) continue;

                //auto boneHead = GetBoneTransform(Player->fields.thirdPersonPlayer_Animator, HumanBodyBones::Head);
                //auto boneLeftFoot = GetBoneTransform(Player->fields.thirdPersonPlayer_Animator, HumanBodyBones::Left);
                ///auto boneRightFoot = GetBoneTransform(Player->fields.thirdPersonPlayer_Animator, HumanBodyBones::RightToes);
                //if (boneHead == nullptr || boneRightFoot == nullptr || boneLeftFoot == nullptr || boneHead->fields.m_CachedPtr == 0 || !*(uintptr_t*)(boneHead->fields.m_CachedPtr)) continue;

                auto vcHeadPosition = GetTransformPosition(Player->fields.thirdPersonPlayer_ThirdPersonBodyPartReferences->fields.head);
                auto vcboneLeftFoot = GetTransformPosition(Player->fields.thirdPersonPlayer_ThirdPersonBodyPartReferences->fields.leftLowerLeg);
                auto vcboneRightFoot = GetTransformPosition(Player->fields.thirdPersonPlayer_ThirdPersonBodyPartReferences->fields.rightLowerLeg);


                Vector3 vecOut =
                {
                    ((vcboneLeftFoot.x + vcboneRightFoot.x) / 2.f),
                    ((vcboneLeftFoot.y + vcboneRightFoot.y) / 2.f),
                    ((vcboneLeftFoot.z  + vcboneRightFoot.z) / 2.f),
                };


                auto vecScr = WorldToScreenUnity(_Cheat->LocalPlayer->fields.localPlayer->fields.mainCamera, vcHeadPosition);
                auto vecScr2 = WorldToScreenUnity(_Cheat->LocalPlayer->fields.localPlayer->fields.mainCamera, vecOut);

//                (vecScr.y - 100.f);
//                (vecScr2.y + 100.f);

                float fixedY = (transparentWnd.getHeight() - vecScr.y);
                float fixedY2 = (transparentWnd.getHeight() - vecScr2.y);

                if (vecScr.z < 0.0f) continue;
                
                float boxHeight = fabsf(fixedY - fixedY2); // altura da caixa

                Vector3 TL_v = { vecScr.x - (boxHeight / 4),fixedY ,0.f };
                Vector3 TR_v = { vecScr.x + (boxHeight / 4),fixedY  ,0.f };
                Vector3 BL_v = { vecScr2.x - (boxHeight / 4),fixedY2 ,0.f };
                Vector3 BR_v = { vecScr2.x + (boxHeight / 4),fixedY2 ,0.f };
                
                ImGui::GetBackgroundDrawList()->AddLine({ TL_v.x,TL_v.y }, { TR_v.x,TR_v.y },IM_COL32(0, 244, 2, 255), 2.f);
                ImGui::GetBackgroundDrawList()->AddLine({ BL_v.x,BL_v.y }, { BR_v.x,BR_v.y },IM_COL32(0, 244, 2, 255), 2.f);
                ImGui::GetBackgroundDrawList()->AddLine({ BL_v.x,BL_v.y }, { TL_v.x,TL_v.y },IM_COL32(0, 244, 2, 255), 2.f);
                ImGui::GetBackgroundDrawList()->AddLine({ BR_v.x,BR_v.y }, { TR_v.x,TR_v.y },IM_COL32(0, 244, 2, 255), 2.f);

 
                
                int centerX = GetSystemMetrics(SM_CXSCREEN) / 2;
                int centerY = GetSystemMetrics(SM_CYSCREEN) / 2;

                if (GetAsyncKeyState('X') & 0x8000)
                {
                    int deltaX = (int)vecScr.x - centerX;
                    int deltaY = (int)fixedY - centerY;

                    mouse_event(MOUSEEVENTF_MOVE, deltaX, deltaY, 0, 0);
                }


                auto xName = (ImGui::CalcTextSize(str->CString().c_str()).x * 0.5f);
                ImVec2 txtPos(vecScr.x - xName, (fixedY - 1.5f));
                RenderOverlayText(txtPos, IM_COL32(255, 255, 0, 255), true, str->CString().c_str(), (const char*)0, 2.f);
            }
        }


        std::string  fps = std::format("FPS -> {}", ImGui::GetIO().Framerate);
        ImVec2 fpsPos(50.f, 50.f);
        RenderOverlayText(fpsPos, IM_COL32(255, 255, 0, 255), true, fps.c_str(), (const char*)0, 2.f);

        auto flags = ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse;

        static int bTab = (0);

        if (show)
        {
            ImGui::SetNextWindowSize(ImVec2(500, 500));
            ImGui::Begin("Marcus Antoninus Mod Menu (VIP)", nullptr, flags);
            if (ImGui::Button(" EXIT / QUIT / UNLOAD ")) {
                exit(-1);
            }

            ImGui::End();
        }

        ImGui::Render();

        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

        d3d11Window.Present();
        PlayerPool.clearList();
        std::this_thread::sleep_for(std::chrono::milliseconds(16));
    }


    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
    
}

void Cheat::InitD3DHook()
{
    DXGI_SWAP_CHAIN_DESC sd;
    ZeroMemory(&sd, sizeof(sd));
    sd.BufferCount = 1;
    sd.BufferDesc.Width = 640;
    sd.BufferDesc.Height = 480;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferDesc.RefreshRate.Numerator = 60;
    sd.BufferDesc.RefreshRate.Denominator = 1;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = GetDesktopWindow();
    sd.SampleDesc.Count = 1;
    sd.SampleDesc.Quality = 0;
    sd.Windowed = TRUE;

    HRESULT d = D3D11CreateDeviceAndSwapChain(nullptr,
        D3D_DRIVER_TYPE_HARDWARE,
        nullptr,
        0,
        nullptr,
        0,
        D3D11_SDK_VERSION,
        &sd,
        &this->pD3DSwapChain,
        &this->pD3DDevice,
        nullptr,
        &this->pD3DContextImmediate);
    
    if (!FAILED(d)) {
        std::println("[INFO] -> Device Criado vTable {}", (std::uintptr_t)pD3DSwapChain);
        void** tablevTable = *reinterpret_cast<void***>(pD3DSwapChain);
        std::println("meu pPresent {}", tablevTable[8]);
        if (MH_CreateHook(reinterpret_cast<void**>(tablevTable[8]), &hkPresent, reinterpret_cast<void**>(&oPresent)) != MH_OK) {
            std::println("[!] Falha ao instalar o hook");
        }
    }
    else
    {
        std::println("[INFO] -> Falha ao criar Device & SwapChain");
        if (pD3DSwapChain) pD3DSwapChain->Release(); pD3DSwapChain = nullptr;
        if (pD3DDevice) pD3DDevice->Release(); pD3DDevice = nullptr;
        if (pD3DContextImmediate)pD3DContextImmediate->Release(); pD3DContextImmediate = nullptr;
    }
}

void Cheat::Aiming()
{
    float minDist = FLT_MAX;
    this->PlayerTarget.pTarget = nullptr;
    this->PlayerTarget.binside = 0;
    auto display = ImGui::GetIO().DisplaySize;
    Vector3 scr = {
        display.x * 0.5f,
        display.y * 0.5f,
        0.f
    };

    auto PlayerListSnapShot = PlayerPool.getList();
    {
        for (auto Player : PlayerListSnapShot)
        {
            if (_Cheat->LocalPlayer->fields.localPlayer->fields.mainCamera == nullptr || Player == nullptr || !Player->fields.m_CachedPtr || !*(uintptr_t*)(Player->fields.m_CachedPtr)) continue;
            if (Player->fields.isMine) continue;
            auto sameTeam = reinterpret_cast<bool (*)(Player_o * a, Player_o * b)>(Global::Methods::PlayersOnSameTeam)(_Cheat->LocalPlayer, Player);
            if (Player->fields._health <= 0.f || sameTeam) continue;
            auto str = reinterpret_cast<Il2CppString*>(Player->fields._accountUsername->fields._value);
            if (!Player->fields.thirdPersonPlayer_Animator || !*(uintptr_t*)(Player->fields.thirdPersonPlayer_Animator->fields.m_CachedPtr)) continue;
            if (!Player->fields.thirdPersonPlayer_ThirdPersonBodyPartReferences->fields.m_CachedPtr) continue;
            auto vcHeadPosition = GetTransformPosition(Player->fields.thirdPersonPlayer_ThirdPersonBodyPartReferences->fields.head);
            auto vecScr = WorldToScreenUnity(_Cheat->LocalPlayer->fields.localPlayer->fields.mainCamera, vcHeadPosition);
            float fixedY2 = (ImGui::GetIO().DisplaySize.y - vecScr.y);

            if (vecScr.z < 0.f) continue;

            float distance = basic_math::GetDistanceCoordsBetween(scr.x, scr.y, vecScr.x, fixedY2);
            if (distance <= 180.f) // inside circle
            {
                if (minDist == FLT_MAX || distance <= minDist)
                {
                    minDist = distance;
                    this->PlayerTarget.pTarget = Player;
                    this->PlayerTarget.binside = 1;
                    this->PlayerTarget.vcWorld = vcHeadPosition;
                    this->PlayerTarget.imvcScreen = ImVec2(vecScr.x, fixedY2);

                    if ((GetAsyncKeyState('X') & 0x8000))
                    {
                        int deltaX = (int)vecScr.x - scr.x;
                        int deltaY = (int)fixedY2 - scr.y;
                        mouse_event(MOUSEEVENTF_MOVE, deltaX, deltaY, 0, 0);
                    }
                    ImGui::GetForegroundDrawList()->AddCircleFilled({ scr.x,scr.y }, 180.f, IM_COL32(0, 255, 0, 40),20.f);
                    ImGui::GetForegroundDrawList()->AddCircle({ scr.x,scr.y }, 180.f, IM_COL32(0, 255, 0, 40),20,3.f);
                    ImGui::GetForegroundDrawList()->AddLine({ scr.x,scr.y }, { vecScr.x, fixedY2 }, IM_COL32(255, 2, 2, 255), 2.0f);
                    break;
                }
            }
        }
    }
}


//; HOOKS

HRESULT STDMETHODCALLTYPE Cheat::hkPresent(IDXGISwapChain* __this, UINT SyncInterval, UINT Flags)
{
    static bool oneTime = false;
    static ID3D11Device* pDevice = nullptr;
    static ID3D11DeviceContext* pContext = nullptr;
    static ID3D11RenderTargetView* pTargetView;
    static DXGI_SWAP_CHAIN_DESC sd;

    HRESULT res = __this->GetDevice(__uuidof(ID3D11Device), (void**)&pDevice);
    if (pDevice != nullptr && SUCCEEDED(res))
    {
        if (oneTime == false)
        {
            ZeroMemory(&sd, sizeof(sd));
            ID3D11Texture2D* pTexture = nullptr;
            __this->GetDesc(&sd);
            __this->GetBuffer(0, __uuidof(ID3D11Texture2D), (void**)&pTexture);
            if (pTexture != nullptr)
            {
                pDevice->CreateRenderTargetView(pTexture, NULL, &pTargetView);
                pTexture->Release();
            }

            pDevice->GetImmediateContext(&pContext);
            IMGUI_CHECKVERSION();
            ImGui::CreateContext();
            ImGuiIO& io = ImGui::GetIO();
            io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
            io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;
            ImGui_ImplDX11_Init(pDevice, pContext);
            ImGui_ImplWin32_Init(_Cheat->WindowTarget);
            oneTime = true;

        }
        ImGui_ImplWin32_NewFrame();
        ImGui_ImplDX11_NewFrame();
        ImGui::NewFrame();
        if (_Cheat->_Render_ != nullptr) _Cheat->_Render_(__this, SyncInterval, Flags);
        _Cheat->Aiming();
        ImGui::Render();
        pContext->OMSetRenderTargets(1, &pTargetView, NULL);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
       // std::println("hkPresent Hookado");
    }
    return _Cheat->oPresent(__this,SyncInterval, Flags);
}

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
LRESULT Cheat::hkWNDPROC(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam);
    return _Cheat->oWNDPROC(hWnd, msg, wParam, lParam);
}

void Cheat::hkPlayer__Update(Player_o* __this, const MethodInfo* method)
{
    _Cheat->oPlayer__Update(__this, method);
    if (_Cheat->_Update_ != nullptr) _Cheat->_Update_(__this, method);
}

void Cheat::hkPlayer__OnDestroy(Player_o* __this, const MethodInfo* method)
{
    _Cheat->oPlayer__OnDestroy(__this, method);
    if (_Cheat->_Destroy_ != nullptr) _Cheat->_Destroy_(__this, method);
}

UnityEngine_RaycastHit_o Cheat::hkBulletManagerFireBullet(void* damager, Vector3 origin, Vector3 direction, int32_t weaponType, Vector3 visualOrigin, const void* method)
{
    auto player = std::bit_cast<Player_o*>(damager);
    if (player->fields.isMine)
    {
        if (_Cheat->PlayerTarget.pTarget)
        {
            auto dir = _Cheat->PlayerTarget.vcWorld - origin;
            return _Cheat->oBulletManagerFireBullet(damager, origin, dir, weaponType, visualOrigin, method);
        }
    }

    return _Cheat->oBulletManagerFireBullet(damager, origin, direction, weaponType, visualOrigin, method);
}
