#pragma once
#include "Canvas.hpp"
#include <objbase.h>
#include <shlobj.h>
#include <commdlg.h>

namespace desktop {
// Decode the exact bytes we will persist. The codec and its stream are
// discarded after conversion to a bounded premultiplied BGRA bitmap.
inline ImageAsset decodePng(const PngBytes &bytes) {
    int w=0,h=0;
    if (!pngDimensions(bytes,w,h)) return {};
    IStream *raw=nullptr;
    if (FAILED(CreateStreamOnHGlobal(nullptr,TRUE,&raw))) return {};
    auto release=[](IStream *s){ s->Release(); };
    std::unique_ptr<IStream,decltype(release)> stream(raw,release);
    ULONG written=0;
    if (FAILED(raw->Write(bytes.data(),ULONG(bytes.size()),&written)) || written!=bytes.size() ||
            FAILED(raw->Seek(LARGE_INTEGER{},STREAM_SEEK_SET,nullptr))) return {};
    Bitmap decoded(raw,FALSE);
    GUID format{};
    if (decoded.GetLastStatus()!=Ok || decoded.GetRawFormat(&format)!=Ok ||
        !IsEqualGUID(format,ImageFormatPNG) || decoded.GetWidth()!=UINT(w) || decoded.GetHeight()!=UINT(h)) return {};
    const double scale=min(1.,1024./max(w,h));
    int width=max(1,int(std::lround(w*scale))), height=max(1,int(std::lround(h*scale)));
    std::unique_ptr<Bitmap> pixels(new Bitmap(width,height,PixelFormat32bppPARGB));
    if (!pixels || pixels->GetLastStatus()!=Ok) return {};
    {
        Graphics draw(pixels.get());
        draw.Clear(Color(0,0,0,0));
        draw.SetCompositingMode(CompositingModeSourceCopy);
        draw.SetInterpolationMode(InterpolationModeHighQualityBicubic);
        draw.SetPixelOffsetMode(PixelOffsetModeHalf);
        ImageAttributes attrs;
        attrs.SetWrapMode(WrapModeTileFlipXY);
        if (draw.DrawImage(&decoded,Rect(0,0,width,height),0,0,w,h,UnitPixel,&attrs)!=Ok) return {};
    }
    BitmapData data{};
    Rect area(0,0,width,height);
    if (pixels->LockBits(&area,ImageLockModeRead,PixelFormat32bppPARGB,&data)!=Ok) return {};
    bool visible=false;
    for (int y=0;y<height && !visible;++y) {
        const auto *row=static_cast<BYTE*>(data.Scan0)+y*data.Stride;
        for (int x=0;x<width;++x) if (row[4*x+3]) { visible=true; break; }
    }
    if (pixels->UnlockBits(&data)!=Ok || !visible) return {};
    return {std::move(pixels),w,h};
}
inline ImageAsset loadLogo() {
    // Use the high-resolution PNG already embedded in the app icon.
    auto module=GetModuleHandleW(nullptr);
    for (int id=1;id<=32;++id) {
        auto resource=FindResourceW(module,MAKEINTRESOURCEW(id),RT_ICON);
        if (!resource) continue;
        auto bytes=static_cast<const BYTE*>(LockResource(LoadResource(module,resource)));
        DWORD size=SizeofResource(module,resource);
        if (bytes && size>=8 && bytes[0]==137) {
            auto image=decodePng(PngBytes(bytes,bytes+size));
            if (image.loaded()) return image;
        }
    }
    return {};
}
inline std::wstring choosePng(HWND owner) {
    wchar_t path[4096]{};
    OPENFILENAMEW dialog{};
    dialog.lStructSize=sizeof(dialog);
    dialog.hwndOwner=owner;
    dialog.lpstrFile=path;
    dialog.nMaxFile=4096;
    dialog.lpstrTitle=L"Choose a PNG pointer";
    dialog.lpstrFilter=L"PNG images (*.png)\0*.png\0";
    dialog.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR|OFN_EXPLORER;
    return GetOpenFileNameW(&dialog)?path:L"";
}
inline std::wstring localPng(bool create=false) {
    wchar_t base[MAX_PATH]{};
    if (FAILED(SHGetFolderPathW(nullptr,CSIDL_LOCAL_APPDATA,nullptr,SHGFP_TYPE_CURRENT,base))) return {};
    std::wstring dir=std::wstring(base)+L"\\Pointly";
    if (create && !CreateDirectoryW(dir.c_str(),nullptr) && GetLastError()!=ERROR_ALREADY_EXISTS) return {};
    return dir+L"\\Pointer.png";
}
inline PngBytes readPng(const std::wstring &path) {
    if (path.empty()) return {};
    HANDLE file=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
    if (file==INVALID_HANDLE_VALUE) return {};
    LARGE_INTEGER length{};
    PngBytes data;
    if (GetFileSizeEx(file,&length) && length.QuadPart>0 && length.QuadPart<=LONGLONG(maxPngBytes)) {
        data.resize(size_t(length.QuadPart));
        DWORD read=0;
        if (!ReadFile(file,data.data(),DWORD(data.size()),&read,nullptr) || read!=data.size()) data.clear();
    }
    CloseHandle(file);
    return data;
}
inline bool savePng(const PngBytes &data) {
    auto dest=localPng(true);
    if (dest.empty()) return false;
    GUID id{};
    wchar_t guid[40]{};
    if (FAILED(CoCreateGuid(&id)) || StringFromGUID2(id,guid,40)!=39) return false;
    auto temp=dest+guid;
    HANDLE file=CreateFileW(temp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    if (file==INVALID_HANDLE_VALUE) return false;
    DWORD written=0;
    bool ok=WriteFile(file,data.data(),DWORD(data.size()),&written,nullptr) && written==data.size();
    CloseHandle(file);
    if (ok && MoveFileExW(temp.c_str(),dest.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)) return true;
    DeleteFileW(temp.c_str());
    return false;
}
}
