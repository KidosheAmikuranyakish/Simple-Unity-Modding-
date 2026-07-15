#pragma once
#include <d3d11.h>
#include "include/MinHook.h"
#include "il2cpp/Global.hpp"
#include "il2cpp/game.hpp"
#include "il2cpp/il2cpp.h"
#include "il2cppdumped/il2cpp.h"
#include "Window.h"
#include <iostream>
#include <thread>
#include <mutex>
#include <format>
#include "imgui/imgui.h"
#include "imgui/imgui_impl_dx11.h"
#include "imgui/imgui_impl_win32.h"
#include <optional>
#include "utils.hpp"
#include <functional>

//#pragma warning( disable : 6011,4244)


enum ERenderMode {
	Directx11,
	Directx9, //  to Add
	OpenGl // to Add
};

struct CheatOptions_t {
	std::optional<std::string> WindowName;
	std::optional<std::string> ClassName;
	std::optional<HWND> Wnd;
	ERenderMode render;
	int iKeyToggleMenu;
	CheatOptions_t() = default;
	CheatOptions_t(const std::optional<std::string>& WindowName, const std::optional<std::string>& ClassName, const std::optional<HWND>& Wnd, const ERenderMode& render, int iKeyToggleMenu)
		: WindowName(WindowName), ClassName(ClassName), Wnd(Wnd), render(render), iKeyToggleMenu(iKeyToggleMenu){}
};





class Cheat
{
public:
	/*Directx Stuff*/
	ID3D11Device* pD3DDevice = nullptr;
	ID3D11DeviceContext* pD3DContextImmediate = nullptr;
	IDXGISwapChain* pD3DSwapChain = nullptr;

public:
	std::function<void(void* __this, const void* method)> _Update_ = nullptr;
	std::function<void(void* __this, const void* method)> _Destroy_ = nullptr;
	std::function<void(IDXGISwapChain* __this, UINT SyncInterval, UINT Flags)> _Render_ = nullptr;
	std::function<UnityEngine_RaycastHit_o(void* damager, Vector3& origin, Vector3& direction, int32_t& weaponType, Vector3& visualOrigin, const void* method)> _OnFire_ = nullptr;

	playerList<Player_o> PlayerPool;
	Player_o* LocalPlayer = nullptr;
	uint32_t LocalPlayerTeam = 0;
	Cheat();
	~Cheat();
	void PeformLoop();
	void CreateRedenring();
	void InitD3DHook();
	void Aiming();

	template <typename T>
	struct Aiming_t {
		Aiming_t() = default;
		bool binside : 1;
		T* pTarget;
		ImVec2 imvcScreen;
		Vector3 vcWorld;
	};

	Aiming_t<Player_o> PlayerTarget = {};

	void OnUpdate(std::function<void(void* __this, const void* method)> callback) { _Update_ = std::move(callback); }
	void OnDestroy(std::function<void(void* __this, const void* method)>callback) { _Destroy_ = std::move(callback); }
	void OnRender(std::function<void(IDXGISwapChain* __this, UINT SyncInterval, UINT Flags)>callback) { _Render_ = std::move(callback); }
	void OnFire(std::function<UnityEngine_RaycastHit_o(void* damager, Vector3& origin,
		Vector3& direction, int32_t& weaponType, Vector3 visualOrigin, const void* method)> callback)
	{
		_OnFire_ = std::move(callback);
	}
private:
	HWND WindowTarget = NULL;
public:
	// Just a drawing to Test...
	void RenderOverlayText(ImVec2& posCur, ImU32 col, bool bOutline, const char* text_begin, const char* text_end, float outline)
	{
		float ioutline = outline;
		if (bOutline)
		{
			posCur.x -= ioutline;
			ImGui::GetForegroundDrawList()->AddText(posCur, ImColor(IM_COL32_BLACK), text_begin, text_end);
			posCur.x += ioutline;
			// right
			posCur.x += ioutline;
			ImGui::GetForegroundDrawList()->AddText(posCur, ImColor(IM_COL32_BLACK), text_begin, text_end);
			posCur.x -= ioutline;
			// above
			posCur.y -= ioutline;
			ImGui::GetForegroundDrawList()->AddText(posCur, ImColor(IM_COL32_BLACK), text_begin, text_end);
			posCur.y += ioutline;
			// below
			posCur.y += ioutline;
			ImGui::GetForegroundDrawList()->AddText(posCur, ImColor(IM_COL32_BLACK), text_begin, text_end);
			posCur.y -= ioutline;
		}
		ImGui::GetForegroundDrawList()->AddText(posCur, col, text_begin, text_end);
	}


private:
	// DirectX 11
	HRESULT(STDMETHODCALLTYPE* oPresent)(IDXGISwapChain* __this, UINT SyncInterval, UINT Flags) = nullptr;
	static HRESULT STDMETHODCALLTYPE hkPresent  (IDXGISwapChain* __this, UINT SyncInterval, UINT Flags);

	//HWND PROC
	typedef LRESULT(CALLBACK* WNDPROC_t)(HWND, UINT, WPARAM, LPARAM);
	WNDPROC_t oWNDPROC = nullptr;



	static LRESULT CALLBACK hkWNDPROC(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);


	// ----------- Hook Stuff ----------- //
	// Update Player Class
	void (*oPlayer__Update)(Player_o* __this, const MethodInfo* method) = nullptr;
	static void hkPlayer__Update(Player_o* __this, const MethodInfo* method);
	// OnDestroy Player Class
	void (*oPlayer__OnDestroy)(Player_o* __this, const MethodInfo* method) = nullptr;
	static void hkPlayer__OnDestroy(Player_o* __this, const MethodInfo* method);

	UnityEngine_RaycastHit_o(*oBulletManagerFireBullet) (
		void*, Vector3,
		Vector3, int32_t, Vector3,
		const void*) = nullptr;

	static UnityEngine_RaycastHit_o hkBulletManagerFireBullet(
		void* damager, Vector3 origin,
		Vector3 direction, int32_t weaponType,
		Vector3 visualOrigin, const void* method);

};

extern std::shared_ptr<Cheat> _Cheat;