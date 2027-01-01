#pragma once
#include "Views.hpp"
#include "../Core/Sound.hpp"
#include "Png.hpp"
#include <windowsx.h>
#include <shellapi.h>
#include <shlobj.h>
#include <objbase.h>
#include <shellscalingapi.h>
#include <mmsystem.h>
#include <commdlg.h>
#include <winver.h>
#include <chrono>

namespace desktop {
inline double seconds() {
    using namespace std::chrono;
    return duration<double>(steady_clock::now().time_since_epoch()).count();
}

struct Display {
    HMONITOR screen{};
    RECT bounds{}, work{};
    float scale=1;
    bool update(POINT p,bool invalidate=false) {
        auto target=MonitorFromPoint(p,MONITOR_DEFAULTTONEAREST);
        if (screen==target && !invalidate) return false;
        MONITORINFO info{}; info.cbSize=sizeof(info);
        if (!GetMonitorInfo(target,&info)) return false;
        bounds=info.rcMonitor; work=info.rcWork; screen=target;
        UINT dx=96,dy=96;
        if (FAILED(GetDpiForMonitor(screen,MDT_EFFECTIVE_DPI,&dx,&dy))) dx=96;
        scale=dx/96.f;
        return true;
    }
    void size(View &v,const Model &m) const {
        v.scale=min(scale,min(float(work.right-work.left)/v.width(),float(work.bottom-work.top)/v.height(m)));
    }
    void clamp(View &v,const Model &m) const {
        v.x=std::clamp(v.x,int(work.left),max(int(work.left),int(work.right)-v.pixels(v.width())));
        v.y=std::clamp(v.y,int(work.top),max(int(work.top),int(work.bottom)-v.pixels(v.height(m))));
    }
};
inline POINT mousePosition() { POINT p{}; GetCursorPos(&p); return p; }
inline bool pressed(int key) { return (GetAsyncKeyState(key)&0x8000)!=0; }
inline int modifiers() {
    return (pressed(VK_CONTROL)?MOD_CONTROL:0) | (pressed(VK_MENU)?MOD_ALT:0) |
           (pressed(VK_SHIFT)?MOD_SHIFT:0) | ((pressed(VK_LWIN)||pressed(VK_RWIN))?MOD_WIN:0);
}
inline int modifierKey(int key) {
    if (key==VK_CONTROL || key==VK_LCONTROL || key==VK_RCONTROL) return MOD_CONTROL;
    if (key==VK_MENU || key==VK_LMENU || key==VK_RMENU) return MOD_ALT;
    if (key==VK_SHIFT || key==VK_LSHIFT || key==VK_RSHIFT) return MOD_SHIFT;
    if (key==VK_LWIN || key==VK_RWIN) return MOD_WIN;
    return 0;
}
inline bool holdPressed(Shortcut key) {
    // AltGr produces Ctrl+Alt on many keyboard layouts. Never swallow a
    // user's clicks merely because they are typing international characters.
    if ((!key.mods && !key.vk) || (key.mods==(MOD_CONTROL|MOD_ALT) && pressed(VK_RMENU))) return false;
    return key.mods==modifiers() && (!key.vk || pressed(key.vk));
}

constexpr const wchar_t *settingsKey=L"Software\\Pointly";
constexpr const wchar_t *runKey=L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
inline std::wstring readString(const wchar_t* subkey,const wchar_t *name) {
    wchar_t text[4096]{};
    DWORD length=sizeof(text);
    if (RegGetValue(HKEY_CURRENT_USER,subkey,name,RRF_RT_REG_SZ,nullptr,text,&length)!=ERROR_SUCCESS) return {};
    return text;
}
inline bool setValue(const wchar_t *subkey,const wchar_t *name,DWORD kind,const void* data,DWORD size) {
    HKEY key=nullptr;
    if (RegCreateKeyEx(HKEY_CURRENT_USER,subkey,0,nullptr,0,KEY_SET_VALUE,nullptr,&key,nullptr)!=ERROR_SUCCESS) return false;
    auto status=RegSetValueEx(key,name,0,kind,static_cast<const BYTE*>(data),size);
    RegCloseKey(key);
    return status==ERROR_SUCCESS;
}
inline bool saveProfiles(const Model &m) {
    auto data=m.presets.encode();
    return !data.empty() && data.size()<=1024*1024 &&
        setValue(settingsKey,L"SoundProfiles",REG_BINARY,data.data(),DWORD(data.size()*2));
}
inline bool saveImageSettings(const ImageSettings &settings) {
    return settings.valid() && setValue(settingsKey,L"ImageSettings",REG_BINARY,&settings,sizeof(settings));
}
inline void loadPreferences(Model &m) {
    ImageSettings image;
    DWORD bytes=sizeof(image);
    if (RegGetValue(HKEY_CURRENT_USER,settingsKey,L"ImageSettings",RRF_RT_REG_BINARY,nullptr,&image,&bytes)==ERROR_SUCCESS &&
        bytes==sizeof(image) && image.valid()) m.png=image;
    m.image=decodePng(readPng(localPng()));
    m.logo=loadLogo();
    Preferences saved;
    DWORD length=sizeof(saved);
    if (RegGetValue(HKEY_CURRENT_USER,settingsKey,L"Preferences",RRF_RT_REG_BINARY,nullptr,&saved,&length)==ERROR_SUCCESS &&
        migratePreferences(saved,length)) m.prefs=saved;
    DWORD size=0;
    bool restored=false;
    if (RegGetValue(HKEY_CURRENT_USER,settingsKey,L"SoundProfiles",RRF_RT_REG_BINARY,nullptr,nullptr,&size)==ERROR_SUCCESS &&
        size>=4 && size<=2*1024*1024 && !(size%2)) {
        Presets::Words data(size/2);
        if (RegGetValue(HKEY_CURRENT_USER,settingsKey,L"SoundProfiles",RRF_RT_REG_BINARY,nullptr,data.data(),&size)==ERROR_SUCCESS)
            restored=m.presets.decode(data);
        if (restored && data.front()!=Presets::format && !saveProfiles(m))
            m.message=L"Windows could not save the upgraded sound settings.";
    }
    if (!restored)
        m.presets.migrate(m.prefs,readString(settingsKey,L"TapWAV"),readString(settingsKey,L"TransitionWAV"));
    m.login=!readString(runKey,L"Pointly").empty();
}
inline bool savePreferences(const Preferences &p) {
    return setValue(settingsKey,L"Preferences",REG_BINARY,&p,sizeof(p));
}
inline bool setLogin(bool enable) {
    if (!enable) return RegDeleteKeyValue(HKEY_CURRENT_USER,runKey,L"Pointly")==ERROR_SUCCESS;
    wchar_t path[4096]{};
    auto count=GetModuleFileName(nullptr,path,4096);
    if (!count || count>=4096) return false;
    std::wstring command=L"\""; command+=path; command+=L"\" --login";
    return setValue(runKey,L"Pointly",REG_SZ,command.c_str(),DWORD(2*(command.size()+1)));
}

inline std::wstring pickFile(HWND parent,bool audio) {
    wchar_t file[4096]{};
    OPENFILENAME dialog{};
    dialog.lStructSize=sizeof(dialog); dialog.hwndOwner=parent;
    dialog.lpstrFile=file; dialog.nMaxFile=4096;
    dialog.lpstrTitle=audio?L"Choose a sound":L"Choose a downloaded Pointly release";
    dialog.lpstrFilter=audio?L"PCM Wave (*.wav)\0*.wav\0":L"Pointly executable (*.exe)\0*.exe\0";
    dialog.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR|OFN_EXPLORER;
    if (!GetOpenFileName(&dialog)) return {};
    return file;
}
inline Wave openWave(const std::wstring &path) {
    if (path.empty()) return {};
    HANDLE file=CreateFile(path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
    if (file==INVALID_HANDLE_VALUE) return {};
    LARGE_INTEGER length{};
    Wave bytes;
    if (GetFileSizeEx(file,&length) && length.QuadPart>=44 && length.QuadPart<=16*1024*1024) {
        bytes.resize(size_t(length.QuadPart)); DWORD read=0;
        if (!ReadFile(file,bytes.data(),DWORD(bytes.size()),&read,nullptr) || read!=bytes.size()) bytes.clear();
    }
    CloseHandle(file);
    return bytes;
}

inline std::wstring soundsDir(bool create) {
    wchar_t path[MAX_PATH]{};
    if (FAILED(SHGetFolderPathW(nullptr,CSIDL_LOCAL_APPDATA,nullptr,SHGFP_TYPE_CURRENT,path))) return {};
    std::wstring dir=std::wstring(path)+L"\\Pointly";
    if (create && !CreateDirectoryW(dir.c_str(),nullptr) && GetLastError()!=ERROR_ALREADY_EXISTS) return {};
    dir+=L"\\Sounds";
    if (create && !CreateDirectoryW(dir.c_str(),nullptr) && GetLastError()!=ERROR_ALREADY_EXISTS) return {};
    return dir+L"\\";
}

// Only generated GUID filenames are owned by Pointly. Original paths from
// version 1.0 remain read-only even when the user removes the last preset.
inline std::wstring managedFile(const std::wstring &key,bool create=false) {
    if (key.size()!=39 || key[0]!=L'@' || key[1]!=L'{' || key.back()!=L'}') return {};
    for (size_t i=2;i<38;++i) {
        if (i==10 || i==15 || i==20 || i==25) {
            if (key[i]!=L'-') return {};
        } else if (!iswxdigit(key[i])) return {};
    }
    auto dir=soundsDir(create);
    return dir.empty()?dir:dir+key.substr(1)+L".wav";
}

inline std::wstring copyWave(const Wave &data) {
    GUID id{};
    wchar_t value[40]{};
    if (FAILED(CoCreateGuid(&id)) || StringFromGUID2(id,value,40)!=39) return {};
    auto key=std::wstring(L"@")+value;
    auto path=managedFile(key,true);
    if (path.empty()) return {};
    HANDLE h=CreateFileW(path.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    if (h==INVALID_HANDLE_VALUE) return {};
    DWORD written=0;
    bool ok=WriteFile(h,data.data(),DWORD(data.size()),&written,nullptr) && written==data.size();
    CloseHandle(h);
    if (!ok) { DeleteFileW(path.c_str()); return {}; }
    return key;
}
inline void discardUnused(const Presets &presets,const std::wstring &key) {
    if (key.empty() || presets.uses(key)) return;
    auto file=managedFile(key);
    if (!file.empty()) DeleteFileW(file.c_str());
}

struct Audio {
    Wave cache[3]; // tap, reveal, dismiss
    AudioProfile previous;
    bool ready=false, protectedTap=false;
    double lastTap=-10;
    int lastStyle=-1, lastPreset=-1;
    ~Audio() { stop(); }
    void stop() { PlaySound(nullptr,nullptr,0); protectedTap=false; }
    bool choose(HWND owner,bool transition,Model &m) {
        auto path=pickFile(owner,true);
        if (path.empty()) return false;
        auto file=openWave(path);
        if (pcmAtVolume(file,100).empty()) {
            m.message=L"Choose an 8-bit or 16-bit PCM WAV clip up to 15 seconds.";
            return false;
        }
        auto key=copyWave(file);
        if (key.empty()) {
            m.message=L"The WAV could not be copied to your local sound library.";
            return false;
        }
        auto &profile=m.sound();
        auto old=profile;
        profile.files[transition]=key;
        profile.captions[transition]=path.substr(path.find_last_of(L"\\/")+1);
        (transition?profile.transition:profile.tap)=-2;
        if (!saveProfiles(m)) {
            profile=old;
            discardUnused(m.presets,key);
            m.message=L"Windows could not save your sound preset.";
            return false;
        }
        discardUnused(m.presets,old.files[transition]);
        return true;
    }
    void refresh(Model &m) {
        const auto &p=m.sound();
        if (lastStyle!=m.prefs.style || lastPreset!=int(m.choices().selected) || previous.single!=p.single) {
            lastStyle=m.prefs.style;
            lastPreset=int(m.choices().selected);
            previous.single=p.single;
            lastTap=-10;
        }
        if (ready && previous.soundsMatch(p)) return;
        ready=true;
        previous=p;
        lastTap=-10;
        stop();
        for (int i=0;i<3;++i) {
            int effect=i?p.transition:p.tap;
            if (effect==-2) {
                if (i==2) { cache[i]=cache[1]; continue; }
                const auto &key=p.files[i];
                auto path=!key.empty() && key.front()==L'@'?managedFile(key):key;
                cache[i]=pcmAtVolume(openWave(path),p.volume);
                if (cache[i].empty()) m.message=L"Sound unavailable. Choose the WAV file again.";
            } else cache[i]=pointly::sound(effect+(i==2 && effect>=0?3:0),p.volume*.01);
        }
    }
    DWORD playbackFlags(int i) const {
        // Let the wand chime finish even on rapid repeated taps.
        bool protectTail=protectedTap && i==0;
        return SND_MEMORY|SND_NODEFAULT|SND_ASYNC|(protectTail ? SND_NOSTOP : 0);
    }
    void play(int i) {
        if (!ready || !previous.volume || cache[i].empty()) return;
        if (PlaySound(reinterpret_cast<LPCWSTR>(cache[i].data()),nullptr,playbackFlags(i)))
            protectedTap=i==0 && previous.tap==MagicTap;
    }
    void tap(bool single,double now) {
        if (single || now-lastTap<.36) play(0);
        lastTap=now;
    }
};

// Inspect only version resources. Never launch the file or download code.
constexpr uint64_t appVersion=(uint64_t(POINTLY_MAJOR)<<48)|(uint64_t(POINTLY_MINOR)<<32)|
                              (uint64_t(POINTLY_PATCH)<<16);
inline std::wstring compareVersion(const std::wstring &path) {
    if (path.empty()) return {};
    const wchar_t *bad=L"Could not read a Pointly version in that file.";
    DWORD unused=0, bytes=GetFileVersionInfoSize(path.c_str(),&unused);
    if (!bytes || bytes>1024*1024) return bad;
    std::vector<BYTE> data(bytes);
    if (!GetFileVersionInfo(path.c_str(),0,bytes,data.data())) return bad;
    UINT size=0; void *value=nullptr;
    if (!VerQueryValue(data.data(),L"\\StringFileInfo\\040904B0\\ProductName",&value,&size) ||
        size!=8 || wcsncmp(static_cast<wchar_t*>(value),L"Pointly",8)) return bad;
    if (!VerQueryValue(data.data(),L"\\",&value,&size) || size<sizeof(VS_FIXEDFILEINFO)) return bad;
    auto &v=*static_cast<VS_FIXEDFILEINFO*>(value);
    uint64_t number=(uint64_t(v.dwFileVersionMS)<<32)|v.dwFileVersionLS;
    wchar_t result[128];
    swprintf(result,128,L"Version %u.%u.%u  ·  %ls",HIWORD(v.dwFileVersionMS),LOWORD(v.dwFileVersionMS),
            HIWORD(v.dwFileVersionLS),number>appVersion?L"A newer build is available in that file.":
            number==appVersion?L"Same version as this installation.":L"This file is an older build.");
    return result;
}
inline bool copyInfo(HWND owner) {
#if defined(_M_ARM64) || defined(__aarch64__)
    constexpr wchar_t text[]=L"Pointly " POINTLY_VERSION_W L" (Windows ARM64)\r\nSteps to reproduce:\r\nExpected:\r\nActual:\r\n";
#else
    constexpr wchar_t text[]=L"Pointly " POINTLY_VERSION_W L" (Windows x64)\r\nSteps to reproduce:\r\nExpected:\r\nActual:\r\n";
#endif
    HGLOBAL block=GlobalAlloc(GMEM_MOVEABLE,sizeof(text));
    if (!block) return false;
    void *memory=GlobalLock(block);
    if (!memory) { GlobalFree(block); return false; }
    memcpy(memory,text,sizeof(text)); GlobalUnlock(block);
    bool success=false;
    if (OpenClipboard(owner)) {
        if (EmptyClipboard()) success=SetClipboardData(CF_UNICODETEXT,block)!=nullptr;
        CloseClipboard();
    }
    if (!success) GlobalFree(block);
    return success;
}

struct PointerLayer {
    HWND hwnd=nullptr;
    pointly::Motion motion;
    Surface surface;
    Display display;
    bool dirty=true, showing=false;
    void top() {
        SetWindowPos(hwnd,HWND_TOPMOST,0,0,0,0,SWP_NOACTIVATE|SWP_NOMOVE|SWP_NOSIZE);
    }
    bool position(POINT cursor) {
        if (!display.update(cursor)) return false;
        motion.resetDisplay();
        dirty=true;
        return true;
    }
    void click(double now,int style,POINT cursor) {
        position(cursor);
        auto &r=display.bounds;
        motion.click(now,style,(cursor.x-r.left)/display.scale,(cursor.y-r.top)/display.scale);
    }
    void update(double now,const Model &m,bool held,bool editing=false) {
        const auto &p=m.prefs;
        if (!motion.active() && !showing) return;
        POINT cursor=mousePosition();
        bool newScreen=position(cursor);
        auto &r=display.bounds;
        double dpi=display.scale;
        bool changed=motion.step(now,(cursor.x-r.left)/dpi,(cursor.y-r.top)/dpi,
                                 (r.right-r.left)/dpi,(r.bottom-r.top)/dpi,held);
        if (!motion.active()) {
            if (showing) { ShowWindow(hwnd,SW_HIDE); showing=false; surface.clear(); }
            return;
        }
        if (!dirty && !changed && !newScreen && showing) return;
        dirty=false;
        pointly::Options o{p.style,bool(p.stick),bool(p.light),bool(p.flashes),p.size*.01};
        if (!editing) o.image=m.imageOptions();
        auto b=pointly::bounds(motion,o);
        // Clip at the current monitor's physical edge. Multiple displays can
        // have different scaling factors and negative virtual coordinates.
        int x=max(0,int(std::floor(b.left*dpi))), y=max(0,int(std::floor(b.top*dpi)));
        int w=min(int(r.right-r.left),int(std::ceil(b.right*dpi)))-x;
        int h=min(int(r.bottom-r.top),int(std::ceil(b.bottom*dpi)))-y;
        if (!surface.paint(hwnd,x+r.left,y+r.top,w,h,[&](Graphics &g) {
            Canvas canvas(g,m.image.pixels.get()); pointly::draw(canvas,motion,o,-x,-y,dpi);
        })) {
            if (showing) ShowWindow(hwnd,SW_HIDE);
            showing=false;
        } else if (!showing || !IsWindowVisible(hwnd)) {
            ShowWindow(hwnd,SW_SHOWNOACTIVATE); top(); showing=!!IsWindowVisible(hwnd);
        }
    }
};
}
