class computer_env {
private:
    static std::string* format_hex(uint32_t value, int width) {
        std::stringstream ss;
        ss << std::hex << std::uppercase << std::setfill('0') << std::setw(width) << value;
        return new std::string(ss.str());
    }

    static std::string* wide_to_utf8(const std::wstring& wstr) {
        if (wstr.empty()) return new std::string(xor_a("N/A"));
        int size = WideCharToMultiByte(CP_UTF8, 0, wstr.data(), (int)wstr.size(), nullptr, 0, nullptr, nullptr);
        std::string* result = new std::string(size, 0);
        WideCharToMultiByte(CP_UTF8, 0, wstr.data(), (int)wstr.size(), result->data(), size, nullptr, nullptr);
        return result;
    }

    static std::string* get_env_utf8(const wchar_t* name) {
        wchar_t buf[256];
        DWORD len = GetEnvironmentVariableW(name, buf, 256);
        if (len == 0 || len > 256) return new std::string(xor_a("N/A"));
        std::string* result = wide_to_utf8(std::wstring(buf));
        return result;
    }

    static std::string* trim_string(const std::string& str) {
        size_t start = str.find_first_not_of(xor_a(" \t\n\r"));
        if (start == std::string::npos) return new std::string(xor_a("N/A"));
        size_t end = str.find_last_not_of(xor_a(" \t\n\r"));
        return new std::string(str.substr(start, end - start + 1));
    }

    static std::vector<BYTE> get_smbios_data() {
        DWORD size = GetSystemFirmwareTable('RSMB', 0, nullptr, 0);
        if (size == 0) return {};

        std::vector<BYTE> buffer(size);
        if (GetSystemFirmwareTable('RSMB', 0, buffer.data(), size) == 0) {
            return {};
        }

        return buffer;
    }

    static std::string* get_smbios_string(BYTE* data, DWORD structOffset, BYTE length, BYTE stringIndex) {
        if (stringIndex == 0) return new std::string(xor_a("N/A"));

        DWORD stringOffset = structOffset + length;
        BYTE currentIndex = 1;

        while (currentIndex <= stringIndex) {
            if (data[stringOffset] == 0) {
                stringOffset++;
                currentIndex++;
                continue;
            }

            if (currentIndex == stringIndex) {
                return new std::string((char*)(data + stringOffset));
            }

            while (data[stringOffset] != 0) {
                stringOffset++;
            }
            stringOffset++;
            currentIndex++;
        }

        return new std::string(xor_a("N/A"));
    }

public:
    static std::string* get_username() {
        return get_env_utf8(xor_w(L"USERNAME"));
    }

    static std::string* get_domain_name() {
        return get_env_utf8(xor_w(L"USERDOMAIN"));
    }

    static std::string* cpu_info() {
        std::string brandString;

        for (int func = 0x80000002; func <= 0x80000004; ++func) {
            int cpuInfo[4];

            try {
                __cpuid(cpuInfo, func);
            }
            catch (...) {
                cpuInfo[0] = cpuInfo[1] = cpuInfo[2] = cpuInfo[3] = 0;
            }

            char str[17] = { 0 };
            *reinterpret_cast<uint32_t*>(str) = cpuInfo[0];
            *reinterpret_cast<uint32_t*>(str + 4) = cpuInfo[1];
            *reinterpret_cast<uint32_t*>(str + 8) = cpuInfo[2];
            *reinterpret_cast<uint32_t*>(str + 12) = cpuInfo[3];

            brandString += str;
        }

        std::string* result = trim_string(brandString);
        safefunctions::secure_zero_memory(&brandString[0], brandString.size());
        return result;
    }

    static std::string* gpu_info() {
        std::string* result = new std::string("N/A");
        HMODULE hDxgi = nullptr;
        IDXGIFactory* factory = nullptr;

        try {
            hDxgi = safefunctions::_LoadLibrary(xor_a("dxgi.dll"));
            if (!hDxgi) return result;

            using CreateDXGIFactoryFunc = HRESULT(WINAPI*)(REFIID, void**);
            auto pCreateDXGIFactory = (CreateDXGIFactoryFunc)
                safefunctions::_GetProcAddress(hDxgi, xor_a("CreateDXGIFactory"));

            if (!pCreateDXGIFactory) {
                safefunctions::_FreeLibrary(hDxgi);
                return result;
            }

            if (FAILED(pCreateDXGIFactory(__uuidof(IDXGIFactory), (void**)&factory))) {
                safefunctions::_FreeLibrary(hDxgi);
                return result;
            }

            SIZE_T maxMemory = 0;
            IDXGIAdapter* adapter = nullptr;

            for (UINT i = 0; SUCCEEDED(factory->EnumAdapters(i, &adapter)); ++i) {
                DXGI_ADAPTER_DESC desc{};
                if (SUCCEEDED(adapter->GetDesc(&desc))) {
                    // Skip Microsoft Basic Render Driver (VendorId 0x1414)
                    if (desc.VendorId != 0x1414) {
                        // Prefer DedicatedVideoMemory, fall back to SharedSystemMemory
                        SIZE_T effectiveMemory = desc.DedicatedVideoMemory > 0
                            ? desc.DedicatedVideoMemory
                            : desc.SharedSystemMemory;

                        if (effectiveMemory > maxMemory) {
                            maxMemory = effectiveMemory;
                            std::string* newName = wide_to_utf8(desc.Description);
                            if (newName) {
                                delete result;
                                result = newName;
                            }
                        }
                    }
                }
                adapter->Release();
            }

            factory->Release();
            factory = nullptr;

            safefunctions::_FreeLibrary(hDxgi);
            hDxgi = nullptr;
        }
        catch (...) {
            if (factory) {
                factory->Release();
                factory = nullptr;
            }
            if (hDxgi) {
                safefunctions::_FreeLibrary(hDxgi);
                hDxgi = nullptr;
            }
        }

        return result;
    }

    static std::string* smbios_name() {
        std::vector<BYTE> buffer = get_smbios_data();
        if (buffer.empty()) return new std::string(xor_a("N/A"));

        BYTE* data = buffer.data() + 8;
        DWORD size = (DWORD)buffer.size() - 8;
        DWORD offset = 0;

        while (offset < size) {
            BYTE type = data[offset];
            BYTE length = data[offset + 1];

            if (type == 2 && length >= 0x08) {
                BYTE productIndex = data[offset + 5];
                std::string* productName = get_smbios_string(data, offset, length, productIndex);

                if (!productName->empty()) {
                    return productName;
                }
                delete productName;
                break;
            }

            offset += length;
            while (offset < size - 1 && !(data[offset] == 0 && data[offset + 1] == 0)) {
                offset++;
            }
            offset += 2;
        }

        return new std::string(xor_a("N/A"));
    }

    static std::string* smbios_uuid() {
        std::vector<BYTE> buffer = get_smbios_data();
        if (buffer.empty()) return new std::string(xor_a("N/A"));

        BYTE* data = buffer.data() + 8;
        DWORD size = (DWORD)buffer.size() - 8;
        DWORD offset = 0;

        while (offset < size) {
            BYTE type = data[offset];
            BYTE length = data[offset + 1];

            if (type == 1 && length >= 0x19) {
                BYTE* uuidData = data + offset + 8;

                std::stringstream ss;
                ss << std::hex << std::setfill('0');
                ss << std::setw(2) << (int)uuidData[3]
                    << std::setw(2) << (int)uuidData[2]
                    << std::setw(2) << (int)uuidData[1]
                    << std::setw(2) << (int)uuidData[0] << xor_a("-")
                    << std::setw(2) << (int)uuidData[5]
                    << std::setw(2) << (int)uuidData[4] << xor_a("-")
                    << std::setw(2) << (int)uuidData[7]
                    << std::setw(2) << (int)uuidData[6] << xor_a("-")
                    << std::setw(2) << (int)uuidData[8]
                    << std::setw(2) << (int)uuidData[9] << xor_a("-")
                    << std::setw(2) << (int)uuidData[10]
                    << std::setw(2) << (int)uuidData[11]
                    << std::setw(2) << (int)uuidData[12]
                    << std::setw(2) << (int)uuidData[13]
                    << std::setw(2) << (int)uuidData[14]
                    << std::setw(2) << (int)uuidData[15];

                return new std::string(ss.str());
            }

            offset += length;
            while (offset < size - 1 && !(data[offset] == 0 && data[offset + 1] == 0)) {
                offset++;
            }
            offset += 2;
        }

        return new std::string(xor_a("N/A"));
    }

    static std::string* volume_id() {
        try {
            DWORD volumeSerialNumber = 0;
            DWORD maxComponentLength = 0;
            DWORD fileSystemFlags = 0;

            BOOL result = GetVolumeInformationA(xor_a("C:\\"), nullptr, NULL, &volumeSerialNumber, &maxComponentLength, &fileSystemFlags, nullptr, NULL);

            if (!result) {
                return new std::string(xor_a("N/A"));
            }

            uint16_t high = (volumeSerialNumber >> 16) & 0xFFFF;
            uint16_t low = volumeSerialNumber & 0xFFFF;

            std::string* highHex = format_hex(high, 4);
            std::string* lowHex = format_hex(low, 4);
            std::string* formatted = new std::string(*highHex + xor_a("-") + *lowHex);

            safefunctions::secure_zero_memory(&(*highHex)[0], highHex->size());
            safefunctions::secure_zero_memory(&(*lowHex)[0], lowHex->size());
            delete highHex;
            delete lowHex;

            return formatted;

        }
        catch (...) {
            return new std::string(xor_a("N/A"));
        }
    }

    static std::string* disk_serial() {
        HANDLE hDevice = CreateFile(xor_a("\\\\.\\PhysicalDrive0"), 0, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
        if (hDevice != INVALID_HANDLE_VALUE) {
            STORAGE_PROPERTY_QUERY storagePropertyQuery;
            memset(&storagePropertyQuery, 0, sizeof(STORAGE_PROPERTY_QUERY));
            storagePropertyQuery.PropertyId = StorageDeviceProperty;
            storagePropertyQuery.QueryType = PropertyStandardQuery;

            STORAGE_DESCRIPTOR_HEADER storageDescriptorHeader;
            DWORD dwBytesReturned = 0;

            if (DeviceIoControl(hDevice, IOCTL_STORAGE_QUERY_PROPERTY, &storagePropertyQuery, sizeof(STORAGE_PROPERTY_QUERY),
                &storageDescriptorHeader, sizeof(STORAGE_DESCRIPTOR_HEADER), &dwBytesReturned, NULL)) {
                STORAGE_DEVICE_DESCRIPTOR* pDeviceDescriptor = (STORAGE_DEVICE_DESCRIPTOR*)malloc(storageDescriptorHeader.Size);
                if (pDeviceDescriptor) {
                    if (DeviceIoControl(hDevice, IOCTL_STORAGE_QUERY_PROPERTY, &storagePropertyQuery, sizeof(STORAGE_PROPERTY_QUERY),
                        pDeviceDescriptor, storageDescriptorHeader.Size, &dwBytesReturned, NULL)) {
                        DWORD serialNumberOffset = pDeviceDescriptor->SerialNumberOffset;
                        if (serialNumberOffset != 0) {
                            char* serialNumber = (char*)pDeviceDescriptor + serialNumberOffset;
                            std::string tempStr(serialNumber);
                            std::string* result = trim_string(tempStr);
                            safefunctions::secure_zero_memory(&tempStr[0], tempStr.size());
                            safefunctions::secure_zero_memory(pDeviceDescriptor, storageDescriptorHeader.Size);
                            free(pDeviceDescriptor);
                            CloseHandle(hDevice);
                            return result;
                        }
                    }
                    safefunctions::secure_zero_memory(pDeviceDescriptor, storageDescriptorHeader.Size);
                    free(pDeviceDescriptor);
                }
            }
            CloseHandle(hDevice);
        }

        return new std::string(xor_a("N/A"));
    }

    static std::string* os_version() {
        typedef NTSTATUS(WINAPI* RtlGetVersionPtr)(PRTL_OSVERSIONINFOW);

        HMODULE hNtdll = safefunctions::_GetModuleHandle(xor_a("ntdll.dll"));
        if (hNtdll) {
            RtlGetVersionPtr RtlGetVersion = (RtlGetVersionPtr)safefunctions::_GetProcAddress(hNtdll, xor_a("RtlGetVersion"));
            if (RtlGetVersion) {
                RTL_OSVERSIONINFOW osInfo = { 0 };
                osInfo.dwOSVersionInfoSize = sizeof(RTL_OSVERSIONINFOW);

                if (RtlGetVersion(&osInfo) == 0) {
                    std::string osName;

                    if (osInfo.dwMajorVersion == 10 && osInfo.dwMinorVersion == 0) {
                        if (osInfo.dwBuildNumber >= 22000) {
                            osName = xor_a("Windows 11");
                        }
                        else {
                            osName = xor_a("Windows 10");
                        }
                    }
                    else if (osInfo.dwMajorVersion == 6 && osInfo.dwMinorVersion == 3) {
                        osName = xor_a("Windows 8.1");
                    }
                    else if (osInfo.dwMajorVersion == 6 && osInfo.dwMinorVersion == 2) {
                        osName = xor_a("Windows 8");
                    }
                    else if (osInfo.dwMajorVersion == 6 && osInfo.dwMinorVersion == 1) {
                        osName = xor_a("Windows 7");
                    }
                    else {
                        osName = xor_a("Unknown");
                    }

                    std::string* result = new std::string(osName + xor_a(" (Build ") + std::to_string(osInfo.dwBuildNumber) + xor_a(")"));
                    safefunctions::secure_zero_memory(&osName[0], osName.size());
                    return result;
                }
            }
        }

        return new std::string(xor_a("N/A"));
    }
};