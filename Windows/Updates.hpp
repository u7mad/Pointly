#pragma once
#include "Host.hpp"
#include "../Core/Update.hpp"
#include <winhttp.h>
#include <bcrypt.h>
#include <atomic>
#include <process.h>

namespace desktop::updates {
using pointly_update::Release;

inline std::wstring wide(const std::string &s) { return {s.begin(),s.end()}; }
inline bool nativeArm() {
#if defined(_M_ARM64) || defined(__aarch64__)
    return true;
#else
    // A standalone x64 build can also run under emulation on Windows on Arm.
    USHORT process=0,native=0;
    using Query=BOOL(WINAPI *)(HANDLE,USHORT *,USHORT *);
    auto proc=GetProcAddress(GetModuleHandleW(L"kernel32.dll"),"IsWow64Process2");
    Query fn=nullptr;
    static_assert(sizeof(fn)==sizeof(proc));
    std::memcpy(&fn,&proc,sizeof(fn));
    return fn && fn(GetCurrentProcess(),&process,&native) && native==IMAGE_FILE_MACHINE_ARM64;
#endif
}

struct Internet {
    HINTERNET h;
    ~Internet() { if (h) WinHttpCloseHandle(h); }
};
struct File {
    HANDLE h=INVALID_HANDLE_VALUE;
    ~File() { if (valid()) CloseHandle(h); }
    bool valid() const { return h!=INVALID_HANDLE_VALUE; }
};

enum class Failure { None, Network, RateLimit, Metadata, Invalid, Storage };
inline const wchar_t *problem(Failure failure) {
    switch (failure) {
        case Failure::Network: return L"Could not reach GitHub. Check your connection and try again.";
        case Failure::RateLimit: return L"GitHub limited this request. Please try again later.";
        case Failure::Metadata: return L"GitHub has no verifiable installer for this PC. Check again later.";
        case Failure::Invalid: return L"Installer verification failed. Download a fresh copy.";
        case Failure::Storage: return L"Could not save Setup. Check disk space and folder permissions.";
        default: return L"";
    }
}

// Do not follow arbitrary redirects. API requests never redirect, while release
// assets may move to GitHub's signed HTTPS object URL. No cookies or tokens.
template<class Write>
Failure fetch(const std::wstring &url,bool metadata,uint64_t limit,Write write) {
    Internet session{WinHttpOpen(L"Pointly/" POINTLY_VERSION_W,WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
                                 WINHTTP_NO_PROXY_NAME,WINHTTP_NO_PROXY_BYPASS,0)};
    if (!session.h || !WinHttpSetTimeouts(session.h,10000,10000,15000,30000)) return Failure::Network;
    std::wstring address=url;
    const auto deadline=GetTickCount64()+180000;
    for (int hop=0;hop<3;++hop) {
        auto slash=address.find(L'/',8);
        if (address.compare(0,8,L"https://")!=0 || slash==std::wstring::npos ||
            address.find_first_of(L"\r\n\\# ")!=std::wstring::npos) return Failure::Metadata;
        auto host=address.substr(8,slash-8);
        if (!hop) {
            if (host!=(metadata?L"api.github.com":L"github.com")) return Failure::Metadata;
        } else if (host!=L"release-assets.githubusercontent.com" && host!=L"objects.githubusercontent.com")
            return Failure::Metadata;
        Internet conn{WinHttpConnect(session.h,host.c_str(),INTERNET_DEFAULT_HTTPS_PORT,0)};
        if (!conn.h) return Failure::Network;
        Internet req{WinHttpOpenRequest(conn.h,L"GET",address.c_str()+slash,nullptr,
            WINHTTP_NO_REFERER,WINHTTP_DEFAULT_ACCEPT_TYPES,WINHTTP_FLAG_SECURE|WINHTTP_FLAG_ESCAPE_DISABLE)};
        DWORD disable=WINHTTP_DISABLE_REDIRECTS|WINHTTP_DISABLE_COOKIES|WINHTTP_DISABLE_AUTHENTICATION;
        const wchar_t *headers=metadata?L"Accept: application/vnd.github+json\r\n":L"Accept: application/octet-stream\r\n";
        if (!req.h || !WinHttpSetOption(req.h,WINHTTP_OPTION_DISABLE_FEATURE,&disable,sizeof(disable)) ||
            !WinHttpSendRequest(req.h,headers,DWORD(-1),WINHTTP_NO_REQUEST_DATA,0,0,0) ||
            !WinHttpReceiveResponse(req.h,nullptr)) return Failure::Network;
        DWORD code=0,n=sizeof(code);
        if (!WinHttpQueryHeaders(req.h,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,
                nullptr,&code,&n,nullptr)) return Failure::Network;
        if (!metadata && (code==301 || code==302 || code==303 || code==307 || code==308)) {
            wchar_t location[8192]{};
            n=sizeof(location);
            if (!WinHttpQueryHeaders(req.h,WINHTTP_QUERY_LOCATION,nullptr,location,&n,nullptr)) return Failure::Metadata;
            address=location;
            continue;
        }
        if (code==403 || code==429) return Failure::RateLimit;
        if (code!=200) return code==404?Failure::Metadata:Failure::Network;
        uint64_t total=0;
        while (GetTickCount64()<deadline) {
            BYTE block[32768]; DWORD read=0;
            if (!WinHttpReadData(req.h,block,sizeof(block),&read)) return Failure::Network;
            if (!read) {
                if (metadata) return total?Failure::None:Failure::Metadata;
                return total==limit?Failure::None:Failure::Invalid;
            }
            total+=read;
            if (total>limit) return metadata?Failure::Metadata:Failure::Invalid;
            if (!write(block,read,total)) return Failure::Storage;
        }
        return Failure::Network;
    }
    return Failure::Metadata;
}

inline std::wstring folder(bool create) {
    wchar_t base[MAX_PATH]{};
    if (FAILED(SHGetFolderPathW(nullptr,CSIDL_LOCAL_APPDATA,nullptr,SHGFP_TYPE_CURRENT,base))) return {};
    std::wstring dir=base;
    for (auto part:{L"\\Pointly",L"\\Updates"}) {
        dir+=part;
        if (create && !CreateDirectoryW(dir.c_str(),nullptr) && GetLastError()!=ERROR_ALREADY_EXISTS) return {};
        DWORD a=GetFileAttributesW(dir.c_str());
        if (a==INVALID_FILE_ATTRIBUTES || !(a&FILE_ATTRIBUTE_DIRECTORY) || (a&FILE_ATTRIBUTE_REPARSE_POINT)) return {};
    }
    return dir;
}

// Keep this read handle open through ShellExecute so no writer can change
// the verified bytes between the final check and the user's launch.
inline bool verify(const std::wstring &path,const Release &info,File &file) {
    if (path.empty() || !info.size || info.size>128ull*1024*1024 || info.sha256.size()!=64) return false;
    file.h=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,
                       FILE_FLAG_OPEN_REPARSE_POINT|FILE_FLAG_SEQUENTIAL_SCAN,nullptr);
    BY_HANDLE_FILE_INFORMATION attrs{};
    if (!file.valid() || !GetFileInformationByHandle(file.h,&attrs) ||
        (attrs.dwFileAttributes & (FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_DIRECTORY)) ||
        attrs.nNumberOfLinks!=1 || attrs.nFileSizeHigh || attrs.nFileSizeLow!=info.size) return false;
    BCRYPT_ALG_HANDLE alg=nullptr;
    BCRYPT_HASH_HANDLE hash=nullptr;
    BYTE digest[32]{};
    bool ok=BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,nullptr,0)==0 &&
        BCryptCreateHash(alg,&hash,nullptr,0,nullptr,0,0)==0;
    DWORD remaining=attrs.nFileSizeLow;
    while (ok && remaining) {
        BYTE block[32768]; DWORD read=0;
        ok=ReadFile(file.h,block,std::min<DWORD>(sizeof(block),remaining),&read,nullptr) &&
            read && BCryptHashData(hash,block,read,0)==0;
        remaining-=read;
    }
    if (ok) ok=BCryptFinishHash(hash,digest,sizeof(digest),0)==0;
    if (hash) BCryptDestroyHash(hash);
    if (alg) BCryptCloseAlgorithmProvider(alg,0);
    if (!ok) return false;
    const char *hex="0123456789abcdef";
    for (size_t i=0;i<sizeof(digest);++i)
        if (hex[digest[i]>>4]!=info.sha256[2*i] || hex[digest[i]&15]!=info.sha256[2*i+1]) return false;
    return true;
}
inline bool markInternet(const std::wstring &path,const std::string &url) {
    auto marker=path+L":Zone.Identifier";
    File stream{CreateFileW(marker.c_str(),GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr)};
    auto text="[ZoneTransfer]\r\nZoneId=3\r\nHostUrl="+url+"\r\n";
    DWORD written=0;
    return stream.valid() && WriteFile(stream.h,text.data(),DWORD(text.size()),&written,nullptr) &&
           written==text.size() && FlushFileBuffers(stream.h);
}

inline bool hasInternetMark(const std::wstring &path) {
    auto marker=path+L":Zone.Identifier";
    File stream{CreateFileW(marker.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr)};
    constexpr char prefix[]="[ZoneTransfer]\r\nZoneId=3\r\n";
    char bytes[sizeof(prefix)-1];
    DWORD read=0;
    return stream.valid() && ReadFile(stream.h,bytes,sizeof(bytes),&read,nullptr) &&
           read==sizeof(bytes) && !std::memcmp(bytes,prefix,read);
}

enum class Task { Check, Download, Open };
struct Job {
    Task task;
    bool arm;
    Release release{};
    Failure error=Failure::None;
    std::wstring path;
    bool ready=false;
    File verified;
    std::atomic<int> percent{0};
    std::atomic<bool> finished{false};

    Failure run() {
        std::string name=arm?"Pointly-Setup-ARM64.exe":"Pointly-Setup-x64.exe";
        if (task==Task::Check) {
            std::string json;
            auto result=fetch(L"https://api.github.com/repos/u7mad/Pointly/releases/latest",true,2*1024*1024,
                [&](BYTE *bytes,DWORD size,uint64_t){json.append(reinterpret_cast<char *>(bytes),size); return true;});
            if (result!=Failure::None) return result;
            if (!pointly_update::parseRelease(json,name,release)) return Failure::Metadata;
        }
        if (!pointly_update::isNewer(release.version,POINTLY_VERSION)) return Failure::None;
        auto dir=folder(task==Task::Download);
        if (dir.empty()) return task==Task::Check?Failure::None:Failure::Storage;
        path=dir+L"\\"+wide(name);
        if (task==Task::Open) {
            if (!verify(path,release,verified) || !hasInternetMark(path)) return Failure::Invalid;
            ready=true;
            return Failure::None;
        }
        {
            File cached;
            ready=verify(path,release,cached) && hasInternetMark(path);
        }
        if (ready || task==Task::Check) return Failure::None;
        GUID id{}; wchar_t token[40]{};
        if (FAILED(CoCreateGuid(&id)) || StringFromGUID2(id,token,40)!=39) return Failure::Storage;
        auto temp=path+token+L".part";
        Failure result;
        {
            File file{CreateFileW(temp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr)};
            if (!file.valid()) return Failure::Storage;
            result=fetch(wide(release.url),false,release.size,[&](BYTE *bytes,DWORD size,uint64_t got){
                DWORD written=0;
                if (!WriteFile(file.h,bytes,size,&written,nullptr) || written!=size) return false;
                percent=int(got*100/release.size);
                return true;
            });
            if (result==Failure::None && !FlushFileBuffers(file.h)) result=Failure::Storage;
        }
        if (result==Failure::None) {
            File staged;
            if (!verify(temp,release,staged)) result=Failure::Invalid;
        }
        if (result==Failure::None && (!markInternet(temp,release.url) ||
            !MoveFileExW(temp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)))
            result=Failure::Storage;
        if (result!=Failure::None) DeleteFileW(temp.c_str());
        ready=result==Failure::None;
        return result;
    }
    // The worker only owns its job. It never calls UI code or touches App
    // during shutdown. The UI reads results after the atomic completion flag.
    static unsigned __stdcall worker(void *arg) {
        std::unique_ptr<std::shared_ptr<Job>> job(static_cast<std::shared_ptr<Job> *>(arg));
        auto com=CoInitializeEx(nullptr,COINIT_MULTITHREADED);
        (*job)->error=(*job)->run();
        if (SUCCEEDED(com)) CoUninitialize();
        (*job)->finished=true;
        return 0;
    }
};

inline bool readFlag(const wchar_t *key) {
    DWORD n=0,size=sizeof(n);
    return RegGetValueW(HKEY_CURRENT_USER,settingsKey,key,RRF_RT_REG_DWORD,nullptr,&n,&size)!=ERROR_SUCCESS || n!=0;
}
inline std::wstring checkedNow() {
    SYSTEMTIME now{};
    GetLocalTime(&now);
    wchar_t date[64]{},time[64]{};
    GetDateFormatEx(LOCALE_NAME_USER_DEFAULT,DATE_SHORTDATE,&now,nullptr,date,64,nullptr);
    GetTimeFormatEx(LOCALE_NAME_USER_DEFAULT,TIME_NOSECONDS,&now,nullptr,time,64);
    return std::wstring(date)+L"  "+time;
}
struct Controller {
    static constexpr UINT_PTR timer=8;
    static constexpr UINT interval=6*60*60*1000;
    std::shared_ptr<Job> work;
    Release release{};
    void start(UpdateState &u,Task task) {
        if (work || u.busy || (task!=Task::Check && !u.available) || (task==Task::Open && !u.ready)) return;
        auto next=std::make_shared<Job>();
        next->task=task;
        next->arm=u.arm;
        if (task!=Task::Check) next->release=release;
        auto *owner=new std::shared_ptr<Job>(next);
        auto thread=_beginthreadex(nullptr,0,&Job::worker,owner,0,nullptr);
        if (!thread) {
            delete owner;
            u.failed=true; u.status=L"Could not start this request. Try again.";
            return;
        }
        CloseHandle(reinterpret_cast<HANDLE>(thread));
        work=std::move(next);
        u.busy=true;
        u.failed=false;
        u.progress=task==Task::Download?0:-1;
        u.status=task==Task::Check?L"Checking GitHub for updates…":task==Task::Open?
            L"Verifying Setup before opening…":L"Downloading Setup from GitHub…";
    }
    void initialize(HWND owner,UpdateState &u) {
        u.arm=nativeArm();
        u.check=readFlag(L"CheckForUpdates");
        u.download=readFlag(L"DownloadUpdates");
        u.checked=readString(settingsKey,L"LastUpdateCheck");
        if (u.check) {
            SetTimer(owner,timer,interval,nullptr);
            start(u,Task::Check);
        }
    }
    void toggle(HWND owner,Model &m,int id) {
        auto &u=m.updates;
        bool automatic=id==AutoCheck;
        auto &flag=automatic?u.check:u.download;
        DWORD n=!flag;
        if (!setValue(settingsKey,automatic?L"CheckForUpdates":L"DownloadUpdates",REG_DWORD,&n,sizeof(n))) {
            m.message=L"Could not save update settings.";
            return;
        }
        flag=!flag;
        if (automatic) {
            if (flag) {
                SetTimer(owner,timer,interval,nullptr);
                start(u,Task::Check);
            } else KillTimer(owner,timer);
        } else if (flag && u.available && !u.ready) start(u,Task::Download);
    }
    // Return true only after explicit Open installer and successful launch.
    bool poll(HWND owner,UpdateState &u,bool &changed) {
        if (!work) return false;
        if (!work->finished.load()) {
            if (u.progress>=0) {
                int progress=work->percent.load();
                changed=u.progress!=progress;
                u.progress=progress;
            }
            return false;
        }
        changed=true;
        auto job=std::move(work);
        u.progress=-1;
        u.busy=false;
        if (job->error!=Failure::None) {
            u.status=problem(job->error);
            u.failed=true;
            if (job->task!=Task::Check) u.ready=false;
            return false;
        }
        if (job->task==Task::Check) {
            release=job->release;
            u.checked=checkedNow();
            setValue(settingsKey,L"LastUpdateCheck",REG_SZ,u.checked.c_str(),DWORD((u.checked.size()+1)*sizeof(wchar_t)));
            u.latest=wide(release.version);
            u.available=pointly_update::isNewer(release.version,POINTLY_VERSION);
        }
        u.ready=job->ready;
        if (job->task==Task::Open && job->ready && job->verified.valid()) {
            u.busy=true;
            SHELLEXECUTEINFOW run{};
            run.cbSize=sizeof(run); run.fMask=SEE_MASK_NOASYNC;
            run.hwnd=owner; run.lpVerb=L"open"; run.lpFile=job->path.c_str(); run.nShow=SW_SHOWNORMAL;
            if (ShellExecuteExW(&run)) return true;
            u.status=L"Setup did not open. You can try again or view the file.";
            u.failed=true;
            u.busy=false;
        } else if (!u.available) u.status=L"Pointly is up to date.";
        else if (u.ready) u.status=L"Setup is verified and ready to open.";
        else if (u.download) start(u,Task::Download);
        else u.status=L"A new version of Pointly is available.";
        return false;
    }
};
}
