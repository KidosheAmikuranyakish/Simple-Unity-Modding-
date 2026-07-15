#pragma once

#pragma warning(disable : 4005)

#include <Windows.h>
#include <string>
#include <memory>
#include <d3d11.h>
#include <vector>
#include <functional>
#include <thread>
#include <unordered_map>


class IPresentable {
public:
	virtual void Present() = 0;
};

class IVisibleState {
public:
	virtual void Show() = 0;
	virtual void Hide() = 0;
};

class IWindow : public IVisibleState {
public:
	virtual bool PollMessages() = 0;
	virtual void MoveToCoords(int x, int y, int width, int height) = 0;
	virtual void MoveToWindowWithHandle(void* handle) = 0;
	virtual float getWidth() = 0;
	virtual float getHeight() = 0;
	virtual void* getHandle() = 0;
	virtual void* setEventNotificationProc(void* proc) = 0;
	virtual ~IWindow() {}
};

class WindowCreationFailedException : public std::exception {

};

class Window : public IWindow
{
public:
	class MessageHandler {
	public:
		using Procedure = std::function<LRESULT(Window*, UINT, WPARAM, LPARAM, MessageHandler*)>;

		MessageHandler(Procedure handler);

		LRESULT operator ()(Window* hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

		MessageHandler* mNext;

	private:
		Procedure mHandler;
	};

	using MessageHandlerProcedure = MessageHandler::Procedure;

	Window(const std::string& wndTitle, const std::string& _className, DWORD cwStyle, bool bShowWindow = true, DWORD cwExStyle = NULL);
	virtual ~Window();

	bool PollMessages() override;
	void MoveToHwnd(HWND DestinationWndHandle);
	void MoveToRect(const RECT& DstRect);
	void MoveToCoords(int x, int y, int width, int height) override;
	HWND getHwnd();
	void* getHandle() override { return (void*)getHwnd(); }
	void MoveToWindowWithHandle(void* handle) override { MoveToHwnd((HWND)handle); }
	float getWidth() override;
	float getHeight() override;
	void* setEventNotificationProc(void* proc) override;

	void Hide() override;
	void Show() override;

	void AddMessageHandler(MessageHandlerProcedure handler);
	MessageHandler& getTopMessageHandler();

private:
	static LRESULT CALLBACK OnMessage(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

	HWND hwnd;
	std::string className;
	HINSTANCE hInstance;
	bool visible;
	int cachedWidth;
	int cachedHeight;

	std::vector<std::unique_ptr<MessageHandler>> mMessageHandlers;

	static std::unordered_map<HWND, Window*> mWindows;
};

using WindowMessageHandler = Window::MessageHandler;

class WGLWindow : public IWindow, public IPresentable {
private:
	HDC mMainHDC;
	HGLRC mMainOGLContext;
	Window* mpWindow;
	std::unique_ptr<Window> mWindow;
public:
	WGLWindow(Window* pWnd, uintptr_t pixelType = PFD_TYPE_RGBA, uintptr_t pixelDescFlags = 0);
	WGLWindow(std::unique_ptr<Window>& wnd, uintptr_t pixelType = PFD_TYPE_RGBA, uintptr_t pixelDescFlags = 0);
	WGLWindow(std::unique_ptr<Window>&& wnd, uintptr_t pixelType = PFD_TYPE_RGBA, uintptr_t pixelDescFlags = 0);
	~WGLWindow();

	bool PollMessages() override;
	void MoveToCoords(int x, int y, int width, int height) override { mpWindow->MoveToCoords(x, y, width, height); };
	float getWidth() override { return mpWindow->getWidth(); };
	float getHeight() override { return mpWindow->getHeight(); };
	void Show() override { mpWindow->Show(); };
	void Hide() override { mpWindow->Hide(); };
	void* getHandle() override { return (void*)mpWindow->getHwnd(); }
	void MoveToWindowWithHandle(void* handle) override { mpWindow->MoveToHwnd((HWND)handle); }
	void* setEventNotificationProc(void* proc) override { return mpWindow->setEventNotificationProc(proc); };

	void BindContext();
	HDC getMainHDC();
	Window* getWindow();

	void BuildContext(uintptr_t pixelType, uintptr_t pixelDescFlags);

	void Present() override;
};

class TransparentWindow : public Window {
public:
	TransparentWindow(const std::string& wndTitle, const std::string& _className, bool bShowWindow = true);

	void EnableMessagesCapture();

	void DisableMessagesCapture();

private:
	bool mbCapturingMessages;
};

class Overlay {
public:
	Overlay(Window* overlayer, HWND target);
	~Overlay();

private:
	Window* mOverlayer;
	HWND mTarget;
	std::thread mThread;
	bool mbRunning;
	uint64_t mCachedDimentionsPack;
};

class D3D11Window : public IWindow, public IPresentable {
public:
	D3D11Window(Window* wnd);
	D3D11Window(std::unique_ptr<Window>&& wnd);
	D3D11Window(std::unique_ptr<Window>& wnd);

	IDXGISwapChain* getSwapChain();

	void Present() override;

	bool PollMessages() override { return mpWindow->PollMessages(); };
	void MoveToCoords(int x, int y, int width, int height) override { mpWindow->MoveToCoords(x, y, width, height); };
	float getWidth() override { return mpWindow->getWidth(); };
	float getHeight() override { return mpWindow->getHeight(); };
	void Show() override { mpWindow->Show(); };
	void Hide() override { mpWindow->Hide(); };
	void* getHandle() override { return (void*)mpWindow->getHwnd(); }
	void MoveToWindowWithHandle(void* handle) override { mpWindow->MoveToHwnd((HWND)handle); }
	void* setEventNotificationProc(void* proc) override { return mpWindow->setEventNotificationProc(proc); };
	void Resize();

	Window* getWindow();

	IDXGISwapChain* mpSwapChain;
	ID3D11Device* mpDevice;
	ID3D11DeviceContext* mpContext;
	ID3D11RenderTargetView* mpRenderTargetView;
	DXGI_SWAP_CHAIN_DESC mSwapChainDesc;

private:
	Window* mpWindow;
	std::unique_ptr<Window> mWindow;

	void InitD3D11();
};

HWND FindWindowByClassName(HWND parent, const char* targetClassName);
HWND FindWindowByClassName(const char* targetClassName);

