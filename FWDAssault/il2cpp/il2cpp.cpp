#pragma once
#define _SILENCE_ALL_CXX17_DEPRECATION_WARNINGS
#define _SILENCE_CXX17_CODECVT_HEADER_DEPRECATION_WARNING
#include "il2cpp.h" 
#include <codecvt>


#define targetLib OBFUSCATE("libil2cpp.so")
#define g_LogTag OBFUSCATE("IL2CPP-LOGGER")

typedef unsigned short UTF16;
typedef wchar_t UTF32;
typedef char UTF8;

namespace {
    Il2CppString* (*il2cpp_string_new)(const char* str);
    Il2CppString* (*il2cpp_string_new_utf16)(const wchar_t* str, int32_t length);
    void** (*il2cpp_domain_get_assemblies)(const void* domain, size_t* size);
    void* (*il2cpp_domain_get)();
    const void* (*il2cpp_assembly_get_image)(const void* assembly);
    const char* (*il2cpp_image_get_name)(void* image);
    void* (*il2cpp_class_from_name)(const void* image, const char* namespaze, const char* name);
    void* (*il2cpp_class_get_field_from_name)(void* klass, const char* name);
    void (*il2cpp_field_static_get_value)(void* field, void* value);
    void (*il2cpp_field_static_set_value)(void* field, void* value);
    void* (*il2cpp_class_get_method_from_name)(void* klass, const char* name, int argsCount);
    size_t(*il2cpp_field_get_offset)(void* field);
}

void* IL2Cpp::Il2CppGetImageByName(const char* image) {
    size_t size;

    void** assemblies = il2cpp_domain_get_assemblies(il2cpp_domain_get(), &size);

    for (int i = 0; i < size; ++i) {
        void* img = (void*)il2cpp_assembly_get_image(assemblies[i]);
        const char* img_name = il2cpp_image_get_name(img);

        if (strcmp(img_name, image) == 0) {
            return img;
        }
    }
    return nullptr;
}

void* IL2Cpp::Il2CppGetClassType(const char* image, const char* namespaze, const char* clazz) {
    std::map<std::string, void*> cache;

    std::string s = image;
    s += namespaze;
    s += clazz;
    if (cache.count(s) > 0)
        return cache[s];

    void* img = IL2Cpp::Il2CppGetImageByName(image);
    if (!img) {
        return nullptr;
    }

    void* klass = il2cpp_class_from_name(img, namespaze, clazz);
    if (!klass) { 
        return nullptr;
    }

    cache[s] = klass;
    return klass;
}

void IL2Cpp::Il2CppGetStaticFieldValue(const char* image, const char* namespaze, const char* clazz, const char* name, void* output) {
    void* img = IL2Cpp::Il2CppGetImageByName(image);
    if (!img) {
        return;
    }
    void* klass = IL2Cpp::Il2CppGetClassType(image, namespaze, clazz);
    if (!klass) {
        return;
    }
    void* field = il2cpp_class_get_field_from_name(klass, name);
    if (!field) {
        return;
    }
    il2cpp_field_static_get_value(field, output);
}

void IL2Cpp::Il2CppSetStaticFieldValue(const char* image, const char* namespaze, const char* clazz, const char* name, void* value) {
    void* img = IL2Cpp::Il2CppGetImageByName(image);
    if (!img) {
        return;
    }
    void* klass = IL2Cpp::Il2CppGetClassType(image, namespaze, clazz);
    if (!klass) {
        return;
    }
    void* field = il2cpp_class_get_field_from_name(klass, name);
    if (!field) {
        return;
    }
    il2cpp_field_static_set_value(field, value);
}

void* IL2Cpp::Il2CppGetMethodOffset(const char* image, const char* namespaze, const char* clazz, const char* name, int argsCount) {
    void* img = IL2Cpp::Il2CppGetImageByName(image);
    if (!img) {
        return nullptr;
    }
    void* klass = IL2Cpp::Il2CppGetClassType(image, namespaze, clazz);
    if (!klass) {
        return nullptr;
    }
    void** method = (void**)il2cpp_class_get_method_from_name(klass, name, argsCount);
    if (!method) {
        return nullptr;
    }
    return *method;
}

size_t IL2Cpp::Il2CppGetFieldOffset(const char* image, const char* namespaze, const char* clazz, const char* name) {
    void* img = IL2Cpp::Il2CppGetImageByName(image);
    if (!img) {
        return -1;
    }
    void* klass = IL2Cpp::Il2CppGetClassType(image, namespaze, clazz);
    if (!klass) {
        return -1;
    }
    void* field = il2cpp_class_get_field_from_name(klass, name);
    if (!field) {
        return -1;
    }
    auto result = il2cpp_field_get_offset(field);
    return result;
}

int is_surrogate(UTF16 uc) {
    return (uc - 0xd800u) < 2048u;
}

int is_high_surrogate(UTF16 uc) {
    return (uc & 0xfffffc00) == 0xd800;
}

int is_low_surrogate(UTF16 uc) {
    return (uc & 0xfffffc00) == 0xdc00;
}

UTF32 surrogate_to_utf32(UTF16 high, UTF16 low) {
    return (high << 10) + low - 0x35fdc00;
}

void utf16_to_utf8(const UTF16* source, size_t len, std::string& out) {
    std::u16string s(source, source + len);
    std::wstring_convert<std::codecvt_utf8_utf16<char16_t>, char16_t> convert;
    out = convert.to_bytes(s);
}

const wchar_t* utf16_to_utf32(const UTF16* source, size_t len) {
    auto output = new UTF32[len + 1];

    for (int i = 0; i < len; i++) {
        const UTF16 uc = source[i];
        if (!is_surrogate(uc)) {
            output[i] = uc;
        }
        else {
            if (is_high_surrogate(uc) && is_low_surrogate(source[i]))
                output[i] = surrogate_to_utf32(uc, source[i]);
            else
                output[i] = L'?';
        }
    }

    output[len] = L'\0';
    return output;
}

std::string Il2CppString::CString() {
    std::string out;
    utf16_to_utf8(&this->start_char, this->length,out);
    return out;
}

const wchar_t* Il2CppString::WCString() {
    return utf16_to_utf32(&this->start_char, this->length);
}

Il2CppString* Il2CppString::Create(const char* s) {
    return il2cpp_string_new(s);
}

Il2CppString* Il2CppString::Create(const wchar_t* s, int len) {
    return il2cpp_string_new_utf16(s, len);
}

void IL2Cpp::Il2CppAttach() {
    void* IL2Cpp_Handle = nullptr;

    while (!IL2Cpp_Handle) {
        IL2Cpp_Handle = reinterpret_cast<void*>(GetModuleHandleA("GameAssembly.dll"));
        Sleep(1);
    }

    il2cpp_domain_get_assemblies = reinterpret_cast<void** (*)(const void*, size_t*)>
        (GetProcAddress((HMODULE)IL2Cpp_Handle, "il2cpp_domain_get_assemblies"));
    il2cpp_string_new = reinterpret_cast<Il2CppString * (*)(const char*)>
        (GetProcAddress((HMODULE)IL2Cpp_Handle, "il2cpp_string_new"));
    il2cpp_string_new_utf16 = reinterpret_cast<Il2CppString * (*)(const wchar_t*, int32_t)>
        (GetProcAddress((HMODULE)IL2Cpp_Handle, "il2cpp_string_new_utf16"));
    il2cpp_domain_get = reinterpret_cast<void* (*)()>
        (GetProcAddress((HMODULE)IL2Cpp_Handle, "il2cpp_domain_get"));
    il2cpp_assembly_get_image = reinterpret_cast<const void* (*)(const void*)>
        (GetProcAddress((HMODULE)IL2Cpp_Handle, "il2cpp_assembly_get_image"));
    il2cpp_image_get_name = reinterpret_cast<const char* (*)(void*)>
        (GetProcAddress((HMODULE)IL2Cpp_Handle, "il2cpp_image_get_name"));
    il2cpp_class_from_name = reinterpret_cast<void* (*)(const void*, const char*, const char*)>
        (GetProcAddress((HMODULE)IL2Cpp_Handle, "il2cpp_class_from_name"));
    il2cpp_class_get_field_from_name = reinterpret_cast<void* (*)(void*, const char*)>
        (GetProcAddress((HMODULE)IL2Cpp_Handle, "il2cpp_class_get_field_from_name"));
    il2cpp_field_static_get_value = reinterpret_cast<void (*)(void*, void*)>
        (GetProcAddress((HMODULE)IL2Cpp_Handle, "il2cpp_field_static_get_value"));
    il2cpp_field_static_set_value = reinterpret_cast<void (*)(void*, void*)>
        (GetProcAddress((HMODULE)IL2Cpp_Handle, "il2cpp_field_static_set_value"));
    il2cpp_class_get_method_from_name = reinterpret_cast<void* (*)(void*, const char*, int)>
        (GetProcAddress((HMODULE)IL2Cpp_Handle, "il2cpp_class_get_method_from_name"));
    il2cpp_field_get_offset = reinterpret_cast<size_t(*)(void*)>
        (GetProcAddress((HMODULE)IL2Cpp_Handle, "il2cpp_field_get_offset"));
}