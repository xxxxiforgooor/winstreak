#pragma once

class controller {
private:
	HANDLE driver_handle;
	DWORD ioctl_code;

	typedef struct
	{
		int32_t x;
		int32_t y;
		uint16_t flags;
	} request_mouse_move, * p_request_mouse_move;

public:
	bool initialize_driver(DWORD code) {
		driver_handle = CreateFileW(
			xor_w(L"\\\\.\\{7abf80b1-110c-45cb-80d8-e9645b3b473d}"),
			GENERIC_READ | GENERIC_WRITE,
			FILE_SHARE_READ | FILE_SHARE_WRITE,
			NULL,
			OPEN_EXISTING,
			0,
			NULL
		);

		if (!driver_handle || (driver_handle == INVALID_HANDLE_VALUE))
			return false;

		ioctl_code = code;//0x3A774058, 980893784

		return true;
	}

	bool move_mouse(int32_t x, int32_t y, uint16_t flags) {
		request_mouse_move req = { 0 };
		DWORD byte_out = 0;

		req.x = x;
		req.y = y;
		req.flags = flags;

		return LI_FN(DeviceIoControl).safe_cached()(driver_handle, this->ioctl_code, &req, sizeof(req), nullptr, 0, &byte_out, nullptr);
	}
	
	bool click() {
		request_mouse_move req = { 0 };
		DWORD byte_out = 0;

		req.x = 0;
		req.y = 0;
		req.flags = 1;
		bool a = LI_FN(DeviceIoControl).safe_cached()(driver_handle, this->ioctl_code, &req, sizeof(req), nullptr, 0, &byte_out, nullptr);

		req.flags = 2;
		bool b = LI_FN(DeviceIoControl).safe_cached()(driver_handle, this->ioctl_code, &req, sizeof(req), nullptr, 0, &byte_out, nullptr);

		return a && b;
	}
};

inline controller* mouse = new controller();