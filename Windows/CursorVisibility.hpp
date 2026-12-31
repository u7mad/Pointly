#pragma once

#include <windows.h>
#include <cwchar>
#include <cstring>
#include <cstdint>
#include <vector>

// MagShowSystemCursor operates on the desktop cursor without replacing the
// user's cursor scheme or changing input routing. Use one owner on a single
// thread. It can restore the native cursor even if the overlay process dies.
namespace desktop {
class Magnification {
    using Init = BOOL(WINAPI *)();
    using Show = BOOL(WINAPI *)(BOOL);
    HMODULE api = LoadLibraryExW(L"Magnification.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
    Init finish = nullptr;
    Show show = nullptr;
    bool hidden = false;
    template<class Function>
    Function load(const char *name) {
        auto address=GetProcAddress(api,name);
        Function result{};
        static_assert(sizeof(address)==sizeof(result));
        std::memcpy(&result,&address,sizeof(result));
        return result;
    }
public:
    Magnification() {
        if (!api) return;
        auto initialize = load<Init>("MagInitialize");
        auto uninitialize = load<Init>("MagUninitialize");
        auto cursor = load<Show>("MagShowSystemCursor");
        if (initialize && uninitialize && cursor && initialize()) {
            finish = uninitialize;
            show = cursor;
        }
    }
    bool ready() const { return show != nullptr; }
    bool setHidden(bool value) {
        if (value == hidden) return true;
        if (!show || !show(!value)) return false;
        hidden = value;
        return true;
    }
    void restore() { if (show && show(TRUE)) hidden = false; }
    ~Magnification() {
        if (hidden) restore();
        if (finish) finish();
        if (api) FreeLibrary(api);
    }
};

struct CursorVisibility {
    // Four private inherited handles. There is no cross-user channel, file,
    // system pointer replacement or long-lived background service.
    enum Role { Parent, Stop, Pulse, WantHidden, Count };
    HANDLE handles[Count]{};
    HANDLE process = nullptr;
    double next = 0;
    bool hidden = false;
    static constexpr wchar_t command[] = L"--cursor-guard ";
    static constexpr size_t prefix = sizeof(command)/sizeof(wchar_t)-1;
    static int guard(const wchar_t *args) {
        HANDLE h[Count]{};
        for (auto &item : h) {
            wchar_t *end = nullptr;
            uint64_t value = std::wcstoull(args, &end, 10);
            if (!value || !end || end==args) return 2;
            item = reinterpret_cast<HANDLE>(uintptr_t(value));
            DWORD flags = 0;
            if (!GetHandleInformation(item, &flags)) return 2;
            args=end;
        }
        if (*args || !GetProcessId(h[Parent])) return 2;
        Magnification mag;
        if (!mag.ready()) return 3;
        ULONGLONG deadline = 0;
        for (;;) {
            // A hard crash wakes the parent handle immediately. A stalled
            // render loop eventually stops sending pulses and fails open.
            auto now=GetTickCount64();
            auto delay=deadline ? DWORD(deadline>now ? deadline-now : 0) : INFINITE;
            constexpr DWORD watched=Pulse+1;
            DWORD result=delay ? MsgWaitForMultipleObjectsEx(watched,h,delay,QS_ALLINPUT,MWMO_INPUTAVAILABLE) : WAIT_TIMEOUT;
            if (result==WAIT_OBJECT_0+watched) {
                // Pump any windows owned by the Magnification API, including
                // broadcasts during display changes and session shutdown.
                MSG message{};
                for (int i=0;i<64 && PeekMessageW(&message,nullptr,0,0,PM_REMOVE);++i) {
                    if (message.message==WM_QUIT) return mag.setHidden(false) ? 0 : 5;
                    TranslateMessage(&message);
                    DispatchMessageW(&message);
                }
                continue;
            }
            if (result!=WAIT_OBJECT_0+Pulse && result!=WAIT_TIMEOUT) break;
            bool hide = result == WAIT_OBJECT_0+Pulse &&
                        WaitForSingleObject(h[WantHidden],0)==WAIT_OBJECT_0;
            if (!mag.setHidden(hide)) return 4;
            deadline=hide ? GetTickCount64()+1400 : 0;
        }
        return mag.setHidden(false) ? 0 : 5;
    }
    bool start() {
        wchar_t path[4096]{};
        auto n=GetModuleFileNameW(nullptr,path,4096);
        if (!n || n>=4096) return false;
        SECURITY_ATTRIBUTES attrs{sizeof(attrs),nullptr,TRUE};
        HANDLE self=GetCurrentProcess();
        if (!DuplicateHandle(self,self,self,&handles[Parent],
                             SYNCHRONIZE|PROCESS_QUERY_LIMITED_INFORMATION,TRUE,0)) return false;
        for (int i=Stop;i<Count;++i) {
            handles[i]=CreateEventW(&attrs,i!=Pulse,FALSE,nullptr);
            if (!handles[i]) return false;
        }
        SIZE_T size=0;
        InitializeProcThreadAttributeList(nullptr,1,0,&size);
        if (!size) return false;
        std::vector<unsigned char> storage(size);
        STARTUPINFOEXW startup{};
        startup.StartupInfo.cb=sizeof(startup);
        startup.lpAttributeList=reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(storage.data());
        if (!InitializeProcThreadAttributeList(startup.lpAttributeList,1,0,&size)) return false;
        PROCESS_INFORMATION info{};
        wchar_t line[4352]{};
        int count=std::swprintf(line,4352,L"\"%ls\" %ls%llu %llu %llu %llu",path,command,
                                uint64_t(handles[0]),uint64_t(handles[1]),uint64_t(handles[2]),uint64_t(handles[3]));
        bool ok=count>0 && UpdateProcThreadAttribute(startup.lpAttributeList,0,PROC_THREAD_ATTRIBUTE_HANDLE_LIST,
                                   handles,sizeof(handles),nullptr,nullptr) &&
                CreateProcessW(path,line,nullptr,nullptr,TRUE,EXTENDED_STARTUPINFO_PRESENT,nullptr,
                               nullptr,&startup.StartupInfo,&info);
        DeleteProcThreadAttributeList(startup.lpAttributeList);
        if (!ok) return false;
        CloseHandle(info.hThread);
        process=info.hProcess;
        CloseHandle(handles[Parent]); handles[Parent]=nullptr;
        for (int i=Stop;i<Count;++i) SetHandleInformation(handles[i],HANDLE_FLAG_INHERIT,0);
        return true;
    }
    void stop() {
        if (process) {
            SetEvent(handles[Stop]);
            DWORD status=0;
            if (WaitForSingleObject(process,1800)!=WAIT_OBJECT_0 ||
                !GetExitCodeProcess(process,&status) || status!=0) {
                // The guard itself was interrupted. Do a last-resort restore
                // here, only for a visibility change that we requested.
                if (hidden) { Magnification emergency; emergency.restore(); }
            }
            CloseHandle(process); process=nullptr;
        }
        for (auto &item:handles) if (item) { CloseHandle(item); item=nullptr; }
        hidden=false;
    }
    bool update(bool want,double now) {
        if (want==hidden && (!want || now<next)) return true;
        if (process && WaitForSingleObject(process,0)!=WAIT_TIMEOUT) {
            stop(); next=now+4; return false;
        }
        if (!process && want) {
            if (now<next) return false;
            if (!start()) { stop(); next=now+4; return false; }
        }
        if (!process) return true;
        BOOL ok=want ? SetEvent(handles[WantHidden]) : ResetEvent(handles[WantHidden]);
        if (!ok || !SetEvent(handles[Pulse])) { stop(); next=now+4; return false; }
        hidden=want;
        next=want?now+.28:0;
        return true;
    }
    ~CursorVisibility() { stop(); }
};
}
