#include "Window.h"
#include <dwmapi.h>
#include <cassert>
#include <mutex>
#include <gl/GL.h>

void WindowTransparentBackgroundEnable(HWND hWnd)
{
	MARGINS margins = { -1 };

	DwmExtendFrameIntoClientArea(hWnd, &margins);
}

template<typename T>
struct ScopedNuller {
	ScopedNuller(T& what)
		: mWhat(what)
	{}

	~ScopedNuller()
	{
		mWhat = (T)0;
	}

	T& mWhat;
};

std::unordered_map<HWND, Window*> Window::mWindows;

static Window* gWindowthis = nullptr;

Window::Window(const std::string& wndTitle, const std::string& _className, DWORD cwStyle, bool bShowWindow, DWORD cwExStyle)
	: className(_className)
	, hInstance((HINSTANCE)GetModuleHandleA(nullptr))
	, cachedWidth(700)
	, cachedHeight(500)
	, hwnd(0)
{

	AddMessageHandler([](Window* wnd, UINT msg, WPARAM wParam, LPARAM lParam, MessageHandler* _) -> LRESULT {
		if (msg == WM_DESTROY)
			PostQuitMessage(0);

		return DefWindowProc(wnd->getHwnd(), msg, wParam, lParam);
		});

	//Registering the Window Class
	WNDCLASS wc = {};

	wc.style = CS_HREDRAW | CS_VREDRAW;

	wc.lpfnWndProc = OnMessage;
	wc.hInstance = hInstance;
	wc.hCursor = LoadCursorA(NULL, IDC_ARROW);
	wc.hbrBackground = (HBRUSH)CreateSolidBrush(RGB(0, 0, 0));
	wc.lpszClassName = className.c_str();

	RegisterClassA(&wc);

	{
		static std::mutex thisMtx;

		//std::lock_guard thisLck(thisMtx);
		//ScopedNuller thisNuller(gWindowthis);

		gWindowthis = this;

		//Creating The Windows
		hwnd = CreateWindowExA(cwExStyle,
			className.c_str(),
			wndTitle.c_str(),
			cwStyle,
			0,
			100,
			cachedWidth,
			cachedHeight,
			NULL,
			NULL,
			hInstance,
			NULL
		);

		if (hwnd == NULL)
			throw WindowCreationFailedException();

		// Adding default message handler

		mWindows[hwnd] = this;
	}

	if (bShowWindow)
	{
		ShowWindow(hwnd, SW_SHOW);
		UpdateWindow(hwnd);
	}
}

Window::~Window()
{
	Hide();
	CloseWindow(hwnd);
	UnregisterClassA(className.c_str(), hInstance);

	mWindows.erase(hwnd);
}

Window::MessageHandler::MessageHandler(Window::MessageHandler::Procedure handler)
	: mHandler(handler)
	, mNext(nullptr)
{}

LRESULT Window::MessageHandler::operator ()(Window* hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	return mHandler(hWnd, msg, wParam, lParam, mNext);
}

bool Window::PollMessages()
{
	MSG msg{};

	while (PeekMessage(&msg, NULL, NULL, NULL, PM_REMOVE) > 0)
	{
		if (msg.message == WM_QUIT || msg.message == WM_DESTROY)
		{
			// At this point, we no longer 
			// want to keep polling messages
			return false;
		}

		TranslateMessage(&msg);
		DispatchMessage(&msg);
	}

	// At this point, we want to keep polling messages

	return true;
}

void Window::MoveToHwnd(HWND DestinationWndHandle)
{
	RECT DestinationWndRect{};

	GetWindowRect(DestinationWndHandle, &DestinationWndRect);
	MoveToRect(DestinationWndRect);
}

void Window::MoveToRect(const RECT& DstRect)
{
	int w, h, x, y;

	x = DstRect.left;
	y = DstRect.top;
	w = cachedWidth = DstRect.right - x;
	h = cachedHeight = DstRect.bottom - y;

	MoveToCoords(x, y, w, h);
}

void Window::MoveToCoords(int x, int y, int width, int height)
{
	MoveWindow(hwnd, x, y, width, height, false);
}

HWND Window::getHwnd()
{
	return hwnd;
}

float Window::getWidth()
{
	return float(cachedWidth);
}

float Window::getHeight()
{
	return float(cachedHeight);
}
void Window::Hide()
{
	ShowWindow(hwnd, SW_HIDE);
}
void Window::Show()
{
	ShowWindow(hwnd, SW_SHOW);
}

void Window::AddMessageHandler(MessageHandlerProcedure handler)
{
	MessageHandler* prevHandler = mMessageHandlers.empty() ? nullptr : mMessageHandlers.back().get();

	mMessageHandlers.push_back(
		std::make_unique<MessageHandler>(
			handler
		)
	);

	if (prevHandler == nullptr)
		return;

	// seems we have a next handler, 
	// lets chain them

	mMessageHandlers.back().get()->mNext = prevHandler;
}

Window::MessageHandler& Window::getTopMessageHandler()
{
	return *(mMessageHandlers.back().get());
}

LRESULT CALLBACK Window::OnMessage(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	Window* __this = gWindowthis ? gWindowthis : mWindows[hWnd];

	if (__this->hwnd == NULL)
		__this->hwnd = hWnd;

	return __this->getTopMessageHandler()(__this, msg, wParam, lParam);
}

void* Window::setEventNotificationProc(void* proc)
{
	return (void*)SetWindowLongPtr(hwnd, GWLP_WNDPROC, (LONG_PTR)proc);
}

Overlay::Overlay(Window* overlayer, HWND target)
	: mOverlayer(overlayer)
	, mTarget(target)
	, mbRunning(true)
	, mCachedDimentionsPack(0)
{
	mThread = std::thread([this] {

		while (mbRunning)
		{
			RECT rect;
			GetWindowRect(mTarget, &rect);

			uint16_t x = static_cast<uint16_t>(rect.left);
			uint16_t y = static_cast<uint16_t>(rect.top);
			uint16_t width = static_cast<uint16_t>(rect.right - rect.left);
			uint16_t height = static_cast<uint16_t>(rect.bottom - rect.top);

			uint64_t currDimentionsPack = (static_cast<uint64_t>(x) << 48) |
				(static_cast<uint64_t>(y) << 32) |
				(static_cast<uint64_t>(width) << 16) |
				(static_cast<uint64_t>(height));

			if (currDimentionsPack != mCachedDimentionsPack)
			{
				mOverlayer->MoveToHwnd(mTarget);
				mCachedDimentionsPack = currDimentionsPack;
			}

			std::this_thread::sleep_for(std::chrono::milliseconds(int(1000 / 20)));
		}

		});
}

Overlay::~Overlay()
{
	mbRunning = false;

	if (mThread.joinable())
		mThread.join();
}

Window* WGLWindow::getWindow()
{
	return mpWindow;
}

D3D11Window::D3D11Window(Window* wnd)
	: mpWindow(wnd)
{
	InitD3D11();
}

D3D11Window::D3D11Window(std::unique_ptr<Window>&& wnd)
	: D3D11Window((std::unique_ptr<Window>&)wnd)
{}

D3D11Window::D3D11Window(std::unique_ptr<Window>& wnd)
	: mWindow(std::move(wnd))
{
	mpWindow = mWindow.get();

	InitD3D11();
}

IDXGISwapChain* D3D11Window::getSwapChain()
{
	return mpSwapChain;
}

void D3D11Window::InitD3D11()
{
	mpRenderTargetView = nullptr;

	memset(&mSwapChainDesc, 0x0, sizeof(mSwapChainDesc));

	D3D_FEATURE_LEVEL featureLevels[] = { D3D_FEATURE_LEVEL_11_0 };

	mSwapChainDesc.BufferDesc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
	mSwapChainDesc.SampleDesc.Count = 1;
	mSwapChainDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
	mSwapChainDesc.BufferCount = 2;
	mSwapChainDesc.OutputWindow = (HWND)mpWindow->getHandle();
	mSwapChainDesc.Windowed = true;

	if (SUCCEEDED(D3D11CreateDeviceAndSwapChain(0, D3D_DRIVER_TYPE_HARDWARE, 0, D3D11_CREATE_DEVICE_BGRA_SUPPORT, featureLevels, 1, 7, &mSwapChainDesc, &mpSwapChain, &mpDevice, 0, &mpContext)) == false)
	{
		MessageBoxA(NULL, "Failed to initialize the rendering window.", NULL, NULL);
		throw;
	}

	Resize();

	mpWindow->AddMessageHandler([this](Window*, UINT msg, WPARAM wParam, LPARAM lParam, WindowMessageHandler* next) -> LRESULT {
		switch (msg)
		{
		case WM_SIZE:
			Resize();
			break;

		}

		return (*next)(getWindow(), msg, wParam, lParam);
		});
}

void D3D11Window::Resize()
{
	if (mpRenderTargetView)
	{
		mpRenderTargetView->Release();
		mpRenderTargetView = nullptr;
	}

	if (SUCCEEDED(mpSwapChain->ResizeBuffers(0, 0, 0, DXGI_FORMAT_UNKNOWN, 0)) == false)
		throw;

	if (SUCCEEDED(mpSwapChain->GetDesc(&mSwapChainDesc)) == false)
		throw;

	ID3D11Texture2D* backBuffer;

	if (SUCCEEDED(mpSwapChain->GetBuffer(0, IID_PPV_ARGS(&backBuffer))) == false)
		throw;

	if (SUCCEEDED(mpDevice->CreateRenderTargetView(backBuffer, nullptr, &mpRenderTargetView)) == false)
	{
		backBuffer->Release();
		throw;
	}

	backBuffer->Release();

	mpContext->OMSetRenderTargets(1, &mpRenderTargetView, NULL);

	D3D11_VIEWPORT viewport = { 0, 0, float(mSwapChainDesc.BufferDesc.Width), float(mSwapChainDesc.BufferDesc.Height), 0, 1 };

	mpContext->RSSetViewports(1, &viewport);
}

void D3D11Window::Present()
{
	mpSwapChain->Present(0, 0);

	float clearColor[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
	mpContext->ClearRenderTargetView(mpRenderTargetView, clearColor);
}

Window* D3D11Window::getWindow()
{
	return mpWindow;
}

WGLWindow::WGLWindow(Window* pWnd, uintptr_t pixelType, uintptr_t pixelDescFlags)
	: mpWindow(pWnd)
{
	BuildContext(pixelType, pixelDescFlags);
}

WGLWindow::WGLWindow(std::unique_ptr<Window>& wnd, uintptr_t pixelType, uintptr_t pixelDescFlags)
	: mWindow(std::move(wnd))
{
	mpWindow = mWindow.get();
	BuildContext(pixelType, pixelDescFlags);
}

WGLWindow::WGLWindow(std::unique_ptr<Window>&& wnd, uintptr_t pixelType, uintptr_t pixelDescFlags)
	: WGLWindow((std::unique_ptr<Window>&)std::move(wnd), pixelType, pixelDescFlags)
{}

WGLWindow::~WGLWindow()
{
	wglDeleteContext(mMainOGLContext);

	if (mMainHDC != NULL)
		ReleaseDC(mpWindow->getHwnd(), mMainHDC);
}

void WGLWindow::BindContext()
{
	wglMakeCurrent(mMainHDC, mMainOGLContext);
}

bool WGLWindow::PollMessages() {
	BindContext();
	return mpWindow->PollMessages();
};

HDC WGLWindow::getMainHDC()
{
	return mMainHDC;
}

void WGLWindow::BuildContext(uintptr_t pixelType, uintptr_t pixelDescFlags)
{
	mMainHDC = GetDC(mpWindow->getHwnd());

	if (mMainHDC == NULL)
		throw "Unable to make HDC";

	PIXELFORMATDESCRIPTOR pfd;

	/* there is no guarantee that the contents of the stack that become
	   the pfd are zeroed, therefore _make sure_ to clear these bits. */
	memset(&pfd, 0, sizeof(pfd));

	pfd.nSize = sizeof(pfd);
	pfd.nVersion = 1;
	pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | pixelDescFlags;
	pfd.iPixelType = pixelType;
	pfd.cColorBits = 32;

	int pf = ChoosePixelFormat(mMainHDC, &pfd);
	if (pf == 0)
		throw "Cannot find a suitable pixel format.";

	if (SetPixelFormat(mMainHDC, pf, &pfd) == FALSE)
		throw "Cannot set format specified.";

	DescribePixelFormat(mMainHDC, pf, sizeof(PIXELFORMATDESCRIPTOR), &pfd);

	mMainOGLContext = wglCreateContext(mMainHDC);

	BindContext();

	mpWindow->AddMessageHandler([this](Window*, UINT msg, WPARAM wParam, LPARAM lParam, WindowMessageHandler* next) -> LRESULT {
		switch (msg)
		{
		case WM_SIZE:
			glViewport(0, 0, LOWORD(lParam), HIWORD(lParam));
			return 0;
		}

		return (*next)(getWindow(), msg, wParam, lParam);
		});
}

void WGLWindow::Present()
{
	SwapBuffers(mMainHDC);
}

TransparentWindow::TransparentWindow(const std::string& wndTitle, const std::string& _className, bool bShowWindow)
	: Window(_className, wndTitle, WS_POPUP, bShowWindow, WS_EX_TOPMOST | WS_EX_TOOLWINDOW)
	, mbCapturingMessages(false)
{
	WindowTransparentBackgroundEnable(getHwnd());
	EnableMessagesCapture();
	DisableMessagesCapture();
}

void TransparentWindow::EnableMessagesCapture()
{
	if (mbCapturingMessages == true)
		return;

	mbCapturingMessages = true;

	SetWindowLongPtr(getHwnd(), GWL_EXSTYLE, GetWindowLongPtr(getHwnd(), GWL_EXSTYLE) & ~(WS_EX_LAYERED | WS_EX_TRANSPARENT));
}

void TransparentWindow::DisableMessagesCapture()
{
	if (mbCapturingMessages == false)
		return;

	mbCapturingMessages = false;
	SetLayeredWindowAttributes(getHwnd(), 0, 0xFF, LWA_ALPHA);
	SetWindowLongPtr(getHwnd(), GWL_EXSTYLE, GetWindowLongPtr(getHwnd(), GWL_EXSTYLE) | WS_EX_LAYERED | WS_EX_TRANSPARENT);
}

HWND FindWindowByClassName(HWND root, const char* targetClassName)
{
	char rootClassName[256]{};

	if (GetClassNameA(root, rootClassName, sizeof(rootClassName)) > 0 && !strcmp(rootClassName, targetClassName))
		return root;

	struct ResultInformation {
		HWND mResult = NULL;
		const char* mTargetClassName;
	} resultInfo;

	resultInfo.mTargetClassName = targetClassName;

	EnumChildWindows(root, [](HWND childWnd, LPARAM lp) {
		ResultInformation* pResultInfo = (ResultInformation*)lp;

		char className[256]{};

		if (GetClassNameA(childWnd, className, sizeof(className)) < 1)
			return TRUE;

		if (strcmp(className, pResultInfo->mTargetClassName))
			return TRUE;

		pResultInfo->mResult = childWnd;

		return FALSE;

		}, (LPARAM)&resultInfo);

	return resultInfo.mResult;
}

HWND FindWindowByClassName(const char* targetClassName)
{
	struct ResultInformation {
		HWND mResult = NULL;
		const char* mTargetClassName;
	} resultInfo;

	resultInfo.mTargetClassName = targetClassName;

	EnumWindows([](HWND parent, LPARAM lp) {
		ResultInformation* pResultInfo = (ResultInformation*)lp;

		pResultInfo->mResult = FindWindowByClassName(parent, pResultInfo->mTargetClassName);

		return (BOOL)(pResultInfo->mResult == NULL);
		}, (LPARAM)&resultInfo);

	return resultInfo.mResult;
}