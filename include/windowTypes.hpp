#pragma once
#include <Windows.h>

#include <cstdint>
#include <type_traits>
#include <bitset>
#include <windef.h>
#include <array>
#include <vector>
#include <winuser.h>

enum class MouseState : uint8_t
{
	eLeft = 0,
	eRight = 1,
	eMiddle = 2,
	eX1 = 3,
	eX2 = 4
};

class MouseButtonState
{
	uint8_t mask{ 0 };
public:
	MouseButtonState() = default;

	void add(MouseState state)
	{ mask |= (1 << static_cast<uint8_t>(state)); }
	void remove(MouseState state)
	{ mask &= ~(1 << static_cast<uint8_t>(state)); }

	bool contains(MouseState state) const
	{ return (mask & (1 << static_cast<uint8_t>(state))) != 0; }

};

class MouseInput
{
	int32_t dX{ 0 }, dY{ 0 };
	MouseButtonState mouseState;

	int32_t posX{ 0 }, posY{ 0 };
	int32_t wheelDelta{ 0 };

public:
	void resetDelta()
	{ dX = 0, dY = 0; }

	void resetWheelDelta()
	{ wheelDelta = 0; }

	void resetPos()
	{ posX = 0, posY = 0; }

	void setMouseState(const MouseButtonState& state)
	{ mouseState = state; }

	void setDelta(int32_t dX, int32_t dY)
	{
		this->dX = dX;
		this->dY = dY;
	}
	void addDelta(int32_t dX, int32_t dY)
	{
		this->dX += dX;
		this->dY += dY;
	}

	void setWheelDelta(int32_t wheelDelta)
	{ this->wheelDelta = wheelDelta; }
	void addWheelDelta(int32_t wheelDelta)
	{ this->wheelDelta += wheelDelta; }

	void setPos(int32_t posX, int32_t posY)
	{
		this->posX = posX;
		this->posY = posY;
	}

	void getDelta(int32_t& dX, int32_t& dY) const
	{
		dX = this->dX;
		dY = this->dY;
	}
	void getPos(int32_t& posX, int32_t& posY) const
	{
		posX = this->posX;
		posY = this->posY;
	}

	int32_t getWheelDelta() const { return wheelDelta; }

	MouseButtonState getMouseState() const { return mouseState; }
	
	MouseInput() = default;
};

enum KeyState : bool
{
	ePressed = true,
	eReleased = false
};

class KeyboardInput
{	
public:
	struct LastKey
	{
		uint8_t key{ 0 };
		uint8_t extra{ 0 };
	};

	void setKeyState(uint8_t key, KeyState state)
	{ keyState[key] = (state == KeyState::ePressed); }
	void setLastKey(const LastKey& key)
	{ lastKey = key; }
	void resetLastKey()
	{ lastKey = {}; }

	std::bitset<256> getKeyState() const
	{ return keyState; }
	LastKey getLastKeyPressed() const
	{ return lastKey; }

private:
	std::bitset<256> keyState{};
	LastKey lastKey{};
};

struct UserInput
{
	KeyboardInput keyboardInput;
	MouseInput mouseInput;
	void reset()
	{
		keyboardInput = KeyboardInput();
		mouseInput = MouseInput();
	}
};

struct WindowHandle
{
	HWND hWnd{ nullptr };
	HINSTANCE hInstance{ nullptr };
};

struct MonitorHandle
{
	HMONITOR hMonitor{ nullptr };
};

struct WindowPos
{

	int32_t width{ INT32_MIN }, height{ INT32_MIN };
	int32_t posX{ INT32_MIN }, posY{ INT32_MIN };

	bool isEmpty() const
	{ return width == INT32_MIN && height == INT32_MIN && posX == INT32_MIN && posY == INT32_MIN; }
	void operator=(const WindowPos& other)
	{
		width = (other.width == INT32_MIN) ? width : other.width;
		height = (other.height == INT32_MIN) ? height : other.height;
		posX = (other.posX == INT32_MIN) ? posX : other.posX;
		posY = (other.posY == INT32_MIN) ? posY : other.posY;
	}
};

class WindowCursor
{
public:
	enum class CursorType : uint8_t
	{
		eNone = 0,
		eArrow,
		eText,
		eBusy,
		eCross,
		eUpArrow,
		eUpLeftArrow,
		eUpRightArrow,
		eHorizontalArrow,
		eVerticalArrow,
		eMovingArrow,
		eForbid,
		eHand,
		eAppStarting,
		eArrowHelp,
		eArrowPin,
		eArrowPerson,
		eCount
	};

	struct CursorHandle
	{
		HCURSOR hCursor{ nullptr };
		bool owned{ false };

		CursorHandle() = default;
		CursorHandle(HCURSOR handle, bool isOwned)
			: hCursor(handle), owned(isOwned) {}

		~CursorHandle()
		{
			if (owned && hCursor)
				DestroyCursor(hCursor);
		}

		CursorHandle(const CursorHandle&) = delete;
		CursorHandle& operator=(const CursorHandle&) = delete;

		CursorHandle(CursorHandle&& other) noexcept
			: hCursor(other.hCursor), owned(other.owned)
		{
			other.hCursor = nullptr;
			other.owned = false;
		}
		CursorHandle& operator=(CursorHandle&& other) noexcept
		{
			if (this != &other)
			{
				if (owned && hCursor)
					DestroyCursor(hCursor);
				hCursor = other.hCursor;
				owned = other.owned;
				other.hCursor = nullptr;
				other.owned = false;
			}
			return *this;
		}
	};

	struct CustomCursorBytes
	{
		int32_t width{ 0 };
		int32_t height{ 0 };
		int32_t hotSpotX{ 0 };
		int32_t hotSpotY{ 0 };
		const uint8_t* pixels{ nullptr }; // RGBA8 (width * height * 4 bytes)
	};

private:
	static constexpr size_t SystemCursorCount = static_cast<size_t>(CursorType::eCount);
	std::array<CursorHandle, SystemCursorCount> systemCursors_{};
	std::vector<CursorHandle> customCursors_{};

	static HCURSOR createCursorFromBytes(const CustomCursorBytes& desc)
	{
		if (desc.width <= 0 || desc.height <= 0 || !desc.pixels)
			return nullptr;

		BITMAPV5HEADER bi{};
		bi.bV5Size = sizeof(BITMAPV5HEADER);
		bi.bV5Width = desc.width;
		bi.bV5Height = -desc.height; // top-down
		bi.bV5Planes = 1;
		bi.bV5BitCount = 32;
		bi.bV5Compression = BI_BITFIELDS;
		bi.bV5RedMask   = 0x00FF0000;
		bi.bV5GreenMask = 0x0000FF00;
		bi.bV5BlueMask  = 0x000000FF;
		bi.bV5AlphaMask = 0xFF000000;

		void* bits = nullptr;
		HDC hdc = GetDC(nullptr);
		HBITMAP hColor = CreateDIBSection(
			hdc,
			reinterpret_cast<const BITMAPINFO*>(&bi),
			DIB_RGB_COLORS,
			&bits,
			nullptr,
			0
		);
		ReleaseDC(nullptr, hdc);
		if (!hColor || !bits)
		{
			if (hColor) DeleteObject(hColor);
			return nullptr;
		}

		// RGBA -> BGRA expected by Win32 DIB
		auto* dst = static_cast<uint8_t*>(bits);
		const size_t pixelCount = static_cast<size_t>(desc.width) * static_cast<size_t>(desc.height);
		for (size_t i = 0; i < pixelCount; ++i)
		{
			dst[i * 4 + 0] = desc.pixels[i * 4 + 2]; // B
			dst[i * 4 + 1] = desc.pixels[i * 4 + 1]; // G
			dst[i * 4 + 2] = desc.pixels[i * 4 + 0]; // R
			dst[i * 4 + 3] = desc.pixels[i * 4 + 3]; // A
		}

		HBITMAP hMask = CreateBitmap(desc.width, desc.height, 1, 1, nullptr);
		if (!hMask)
		{
			DeleteObject(hColor);
			return nullptr;
		}

		ICONINFO ii{};
		ii.fIcon = FALSE;
		ii.xHotspot = static_cast<DWORD>(desc.hotSpotX);
		ii.yHotspot = static_cast<DWORD>(desc.hotSpotY);
		ii.hbmMask = hMask;
		ii.hbmColor = hColor;

		HCURSOR cursor = CreateIconIndirect(&ii);
		DeleteObject(hMask);
		DeleteObject(hColor);

		return cursor;
	}

public:
	void init()
	{
		static const std::array<LPCWSTR, SystemCursorCount> ids{
			nullptr,         // eNone
			IDC_ARROW,       // eArrow
			IDC_IBEAM,       // eText
			IDC_WAIT,        // eBusy
			IDC_CROSS,       // eCross
			IDC_UPARROW,     // eUpArrow
			IDC_SIZENWSE,    // eUpLeftArrow
			IDC_SIZENESW,    // eUpRightArrow
			IDC_SIZEWE,      // eHorizontalArrow
			IDC_SIZENS,      // eVerticalArrow
			IDC_SIZEALL,     // eMovingArrow
			IDC_NO,          // eForbid
			IDC_HAND,        // eHand
			IDC_APPSTARTING, // eAppStarting
			IDC_HELP,        // eArrowHelp
			IDC_PIN,         // eArrowPin
			IDC_PERSON       // eArrowPerson
		};

		for (size_t i = 0; i < SystemCursorCount; ++i)
			systemCursors_[i] = CursorHandle(ids[i] ? LoadCursorW(nullptr, ids[i]) : nullptr, false);
	}

	HCURSOR get(CursorType type) const
	{
		const auto idx = static_cast<size_t>(type);
		return (idx < SystemCursorCount) ? systemCursors_[idx].hCursor : nullptr;
	}

	HCURSOR addCustom(HCURSOR cursor, bool takeOwnership = true)
	{
		if (!cursor)
			return nullptr;
		customCursors_.emplace_back(cursor, takeOwnership);
		return cursor;
	}

	HCURSOR addCustomFromBytes(const CustomCursorBytes& desc)
	{
		return addCustom(createCursorFromBytes(desc), true);
	}

	HCURSOR modifyCursor(CursorType type, const CustomCursorBytes& desc)
	{
		const auto idx = static_cast<size_t>(type);
		if (idx >= SystemCursorCount)
			return nullptr;

		HCURSOR cursor = createCursorFromBytes(desc);
		if (!cursor)
			return nullptr;

		systemCursors_[idx] = CursorHandle(cursor, true);
		return cursor;
	}
};

struct MonitorInfo
{
	MonitorHandle handle;
	WindowPos pos;
	uint32_t dpiX{ 0 }, dpiY{ 0 };
	float aspectRatio{ 0.f };
	float refreshRate{ 0.f };
	std::wstring name;

	void initializeMonitorInfo(const WindowHandle& windowHandle)
	{
		handle.hMonitor = MonitorFromWindow(windowHandle.hWnd, MONITOR_DEFAULTTONEAREST);
		if (handle.hMonitor)
		{
			MONITORINFOEXW monitorInfo{};
			monitorInfo.cbSize = sizeof(MONITORINFOEXW);
			if (GetMonitorInfoW(handle.hMonitor, &monitorInfo))
			{
				pos.width = monitorInfo.rcMonitor.right - monitorInfo.rcMonitor.left;
				pos.height = monitorInfo.rcMonitor.bottom - monitorInfo.rcMonitor.top;
				pos.posX = monitorInfo.rcMonitor.left;
				pos.posY = monitorInfo.rcMonitor.top;
				name = monitorInfo.szDevice;
				aspectRatio = static_cast<float>(pos.width) / static_cast<float>(pos.height);
			}
			HDC hdc = GetDC(windowHandle.hWnd);
			if(hdc)
			{
				dpiX = GetDeviceCaps(hdc, LOGPIXELSX);
				dpiY = GetDeviceCaps(hdc, LOGPIXELSY);
				refreshRate = static_cast<float>(GetDeviceCaps(hdc, VREFRESH));
				ReleaseDC(windowHandle.hWnd, hdc);
			}
		}
	}
};

enum class WindowState : uint8_t
{
	eNone,
	eMinimized,
	eWindowed,
	eWindowedFullscreen,
	eFullscreen,
	eHidden
};

enum WindowEventType : uint8_t
{
	eNone = 0,
	eClose = 1,
	eSizing = 2,
	eResize = 3,
	eFocus = 4,
	eLostFocus = 5,
	eMinimize = 6,
	eMaximize = 7,
	eRestore = 8,
	eMove = 9,
	MAX = 10
};

using WindowCallbackClose = void(void* pUserData);
using WindowCallbackResize = void(void* pUserData, int32_t topLeftX, int32_t topLeftY, int32_t width, int32_t height);
using WindowCallbackFocus = void(void* pUserData);
using WindowCallbackLostFocus = void(void* pUserData);
using WindowCallbackMinimize = void(void* pUserData);
using WindowCallbackMaximize = void(void* pUserData, int32_t width, int32_t height);
using WindowCallbackRestore = void(void* pUserData, int32_t width, int32_t height);

struct WindowStateInfo
{
	WindowState state{ WindowState::eNone };
	WindowPos pos{ 0, 0, 0, 0 };
};

struct UWindowCallback 
{ void* userData{ nullptr }; };
struct CloseCallback : public UWindowCallback 
{ };

struct SizingCallback : public UWindowCallback
{
	int32_t topLeftX{ 0 }, topLeftY{ 0 };
	int32_t width{ 0 }, height{ 0 };
};
	
struct ResizeCallback : public UWindowCallback
{ int32_t width{ 0 }, height{ 0 }; };
struct FocusCallback : public UWindowCallback
{ };
struct LostFocusCallback : public UWindowCallback
{ };
struct MinimizeCallback : public UWindowCallback
{ };
struct MaximizeCallback : public UWindowCallback
{ uint32_t width{ 0 }, height{ 0 }; };
struct RestoreCallback : public UWindowCallback
{ uint32_t width{ 0 }, height{ 0 }; };
struct MoveCallback : public UWindowCallback
{ };

template<typename T>
concept WindowCallback = std::is_base_of_v<UWindowCallback, T>;

template<WindowCallback T>
WindowEventType getWindowEventType();

template<>
inline WindowEventType getWindowEventType<CloseCallback>()
{ return WindowEventType::eClose; }
template<>
inline WindowEventType getWindowEventType<ResizeCallback>()
{ return WindowEventType::eResize; }
template<>
inline WindowEventType getWindowEventType<FocusCallback>()
{ return WindowEventType::eFocus; }
template<>
inline WindowEventType getWindowEventType<LostFocusCallback>()
{ return WindowEventType::eLostFocus; }
template<>
inline WindowEventType getWindowEventType<MinimizeCallback>()
{ return WindowEventType::eMinimize; }
template<>
inline WindowEventType getWindowEventType<MaximizeCallback>()
{ return WindowEventType::eMaximize; }
template<>
inline WindowEventType getWindowEventType<RestoreCallback>()
{ return WindowEventType::eRestore; }
template<>
inline WindowEventType getWindowEventType<MoveCallback>()
{ return WindowEventType::eMove; }
template<>
inline WindowEventType getWindowEventType<SizingCallback>()
{ return WindowEventType::eSizing; }
template<>
inline WindowEventType getWindowEventType<UWindowCallback>()
{ return WindowEventType::eNone; }

template<WindowCallback T>
using WindowCallbackFnc = void(*)(T*);

using genericCallback = void(*)();

template<class T>
struct enableBitmaskOperator : std::false_type {};

template<class T>
requires enableBitmaskOperator<T>::value
constexpr T operator|(T lhs, T rhs)
{ return static_cast<T>(static_cast<std::underlying_type_t<T>>(lhs) | static_cast<std::underlying_type_t<T>>(rhs)); }

template<class T>
requires enableBitmaskOperator<T>::value
constexpr T operator&(T lhs, T rhs)
{ return static_cast<T>(static_cast<std::underlying_type_t<T>>(lhs) & static_cast<std::underlying_type_t<T>>(rhs)); }

template<class T>
requires enableBitmaskOperator<T>::value
constexpr T operator^(T lhs, T rhs)
{ return static_cast<T>(static_cast<std::underlying_type_t<T>>(lhs) ^ static_cast<std::underlying_type_t<T>>(rhs)); }

template<class T>
requires enableBitmaskOperator<T>::value
constexpr T operator~(T lhs)
{ return static_cast<T>(~static_cast<std::underlying_type_t<T>>(lhs)); }

template<class T>
requires enableBitmaskOperator<T>::value
constexpr T& operator|=(T& lhs, T rhs)
{ lhs = lhs | rhs; return lhs; }

template<class T>
requires enableBitmaskOperator<T>::value
constexpr T& operator&=(T& lhs, T rhs)
{ lhs = lhs & rhs; return lhs; }

template<class T>
requires enableBitmaskOperator<T>::value
constexpr T& operator^=(T& lhs, T rhs)
{ lhs = lhs ^ rhs; return lhs; }

enum class WindowStateError : uint16_t
{
	eSuccess = 0,
	eSizeIgnored = 1,
	ePositionIgnored = 2,
	eStateIgnored = 4
};

enum class WindowTitleError : uint16_t
{
	eSuccess = 0,
	eInvalid = 1
};

template<> struct enableBitmaskOperator<WindowTitleError> : std::true_type {};
template<> struct enableBitmaskOperator<WindowStateError> : std::true_type {};