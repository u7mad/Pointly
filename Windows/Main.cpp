#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif
#include "Host.hpp"
#include "Updates.hpp"
#include "CursorVisibility.hpp"
#include <wtsapi32.h>

namespace desktop {
constexpr wchar_t className[]=L"PointlyDesktopController.1";
constexpr UINT trayEvent=WM_APP+10, showSettingsEvent=WM_APP+12;
constexpr int hotkeyBase=0x6700;
constexpr int iconId=1;
LRESULT CALLBACK handleWindow(HWND,UINT,WPARAM,LPARAM);
constexpr int escapeHotkey=hotkeyBase+ActionCount;

struct PresetDialog {
    std::wstring name;
    bool copy;
    static INT_PTR CALLBACK proc(HWND h,UINT msg,WPARAM wp,LPARAM lp) {
        if (msg==WM_INITDIALOG) {
            auto *self=reinterpret_cast<PresetDialog *>(lp);
            SetWindowLongPtrW(h,DWLP_USER,lp);
            SetWindowTextW(h,self->copy?L"Duplicate sound preset":L"Rename sound preset");
            SendDlgItemMessageW(h,240,EM_SETLIMITTEXT,48,0);
            SetDlgItemTextW(h,240,self->name.c_str());
            SendDlgItemMessageW(h,240,EM_SETSEL,0,-1);
            return TRUE;
        }
        if (msg==WM_COMMAND && LOWORD(wp)==IDOK) {
            auto *self=reinterpret_cast<PresetDialog *>(GetWindowLongPtrW(h,DWLP_USER));
            wchar_t name[49]{};
            GetDlgItemTextW(h,240,name,49);
            self->name=name;
            auto start=self->name.find_first_not_of(L" \r\t\n");
            if (start==std::wstring::npos) {
                SetFocus(GetDlgItem(h,240));
                return TRUE;
            }
            self->name=self->name.substr(start,self->name.find_last_not_of(L" \r\t\n")-start+1);
            EndDialog(h,IDOK); return TRUE;
        }
        if (msg==WM_CLOSE || (msg==WM_COMMAND && LOWORD(wp)==IDCANCEL)) {
            EndDialog(h,IDCANCEL); return TRUE;
        }
        return FALSE;
    }
};

struct App {
    HINSTANCE instance;
    HWND main=nullptr;
    HWND shield=nullptr;
    bool shielded=false, rawInput=false, escapeRegistered=false;
    double overSince=0;
    ClickState clicks;
    CursorVisibility native;
    bool suspended=false,locked=false,sessionEvents=false,modal=false;
    HICON appIcon=nullptr, trayIcon=nullptr;
    int trayStyle=-1;
    UINT taskbarCreated=RegisterWindowMessage(L"TaskbarCreated");
    Model m;
    updates::Controller updater;
    Audio audio;
    View panel{Panel},menu{TrayMenu},settings{Inspector};
    PointerLayer pointer;
    int recordMods=0;
    bool inhibitHold=false, quitting=false, ignoreHold=false, escapeWasDown=false;
    double collapseAfter=0, hideUntil=0, suppressHoldUntil=0, checkZOrder=0;
    POINT dragStart{},windowStart{};
    explicit App(HINSTANCE h):instance(h) {}

    bool notify(DWORD operation) {
        NOTIFYICONDATA n{};
        n.cbSize=sizeof(n); n.hWnd=main; n.uID=iconId;
        n.uFlags=NIF_ICON|NIF_MESSAGE|NIF_TIP;
        if (operation!=NIM_DELETE && trayStyle!=m.prefs.style) {
            Bitmap bitmap(32,32,PixelFormat32bppARGB);
            {
                Graphics g(&bitmap);
                g.Clear(Color(0,0,0,0)); g.SetSmoothingMode(SmoothingModeAntiAlias);
                Canvas c(g,m.image.pixels.get()); pointly::icon(c,m.prefs.style,false,15,16,29,m.imageOptions());
            }
            HICON next=nullptr;
            if (bitmap.GetHICON(&next)==Ok && next) {
                if (trayIcon) DestroyIcon(trayIcon);
                trayIcon=next; trayStyle=m.prefs.style;
            }
        }
        n.hIcon=trayIcon?trayIcon:appIcon; n.uCallbackMessage=trayEvent;
        wcscpy(n.szTip,m.present?L"Pointly  ·  Presentation mode  ·  Esc to exit":
                            m.shown()?L"Pointly  ·  Pointer on":L"Pointly  ·  Show pointer or settings");
        return Shell_NotifyIcon(operation,&n);
    }
    void button(int index,bool down,uint32_t stamp) {
        if (!clicks.update(index,down,stamp) || modal || !m.shown() || locked || suspended) return;
        POINT cursor=mousePosition();
        // A press on our own controls either previews a sound explicitly or
        // performs a UI action. Do not also play its ordinary pointer tap.
        HWND hit=WindowFromPoint(cursor);
        DWORD pid=0;
        if (hit!=shield && hit!=pointer.hwnd && hit && GetWindowThreadProcessId(hit,&pid) &&
                pid==GetCurrentProcessId()) return;
        if (hit==pointer.hwnd) {
            for (auto h:{settings.hwnd,panel.hwnd,menu.hwnd}) {
                RECT rect{};
                if (IsWindowVisible(h) && GetWindowRect(h,&rect) && PtInRect(&rect,cursor)) return;
            }
        }
        NOTIFYICONIDENTIFIER tray{};
        tray.cbSize=sizeof(tray); tray.hWnd=main; tray.uID=iconId;
        RECT rect{};
        if (SUCCEEDED(Shell_NotifyIconGetRect(&tray,&rect)) && PtInRect(&rect,cursor)) return;
        double now=seconds();
        pointer.click(now,m.prefs.style,cursor);
        audio.tap(m.sound().single,now);
    }
    static int physicalButtons() {
        return pressed(VK_LBUTTON) | (pressed(VK_RBUTTON)<<1) | (pressed(VK_MBUTTON)<<2) |
               (pressed(VK_XBUTTON1)<<3) | (pressed(VK_XBUTTON2)<<4);
    }
    void mouseInput(bool enable) {
        if (enable==rawInput) return;
        RAWINPUTDEVICE device{1,2,enable?DWORD(RIDEV_INPUTSINK):DWORD(RIDEV_REMOVE),enable?main:nullptr};
        if (RegisterRawInputDevices(&device,1,sizeof(device))) rawInput=enable;
        clicks={}; clicks.down=unsigned(physicalButtons());
    }
    void raiseControls() {
        auto bring=[](HWND h,HWND layer) {
            SetWindowPos(h,layer,0,0,0,0,SWP_NOACTIVATE|SWP_NOMOVE|SWP_NOSIZE);
        };
        bring(settings.hwnd,shielded?HWND_TOPMOST:HWND_NOTOPMOST);
        bring(panel.hwnd,HWND_TOPMOST); bring(menu.hwnd,HWND_TOPMOST);
        pointer.top();
    }
    void shieldSync(bool reposition=false) {
        bool wanted=m.present || m.holding;
        if (wanted==shielded && !reposition) return;
        if (wanted) {
            // A nearly transparent, nonactivating window receives ordinary
            // mouse events. No synthetic input and no global input hook.
            int left=GetSystemMetrics(SM_XVIRTUALSCREEN),top=GetSystemMetrics(SM_YVIRTUALSCREEN);
            int width=GetSystemMetrics(SM_CXVIRTUALSCREEN),height=GetSystemMetrics(SM_CYVIRTUALSCREEN);
            SetWindowRgn(shield,nullptr,FALSE);
            NOTIFYICONIDENTIFIER ident{};
            ident.cbSize=sizeof(ident); ident.hWnd=main; ident.uID=iconId;
            RECT r{};
            if (SUCCEEDED(Shell_NotifyIconGetRect(&ident,&r)) && r.right>r.left && r.bottom>r.top) {
                HRGN region=CreateRectRgn(0,0,width,height);
                HRGN icon=CreateRectRgn(r.left-left,r.top-top,r.right-left,r.bottom-top);
                if (region) {
                    if (icon) CombineRgn(region,region,icon,RGN_DIFF);
                    if (!SetWindowRgn(shield,region,FALSE)) DeleteObject(region);
                }
                if (icon) DeleteObject(icon);
            }
            if (!SetWindowPos(shield,HWND_TOPMOST,left,top,width,height,SWP_NOACTIVATE|SWP_SHOWWINDOW)) {
                m.present=m.holding=false; inhibitHold=true;
                m.message=L"Could not create the presentation surface. Click blocking is off.";
                openSettings();
                return;
            }
            if (!escapeRegistered) escapeRegistered=!!RegisterHotKey(main,escapeHotkey,MOD_NOREPEAT,VK_ESCAPE);
            shielded=true;
            raiseControls();
            if (WindowFromPoint(mousePosition())==shield) SetCursor(nullptr);
        } else if (shielded) {
            ShowWindow(shield,SW_HIDE);
            SetCursor(LoadCursor(nullptr,IDC_ARROW));
            if (escapeRegistered) { UnregisterHotKey(main,escapeHotkey); escapeRegistered=false; }
            shielded=false;
            raiseControls();
        }
    }
    void leavePresentation() {
        m.present=m.holding=false; inhibitHold=true; sync();
    }
    void registerKeys(bool bind) {
        for (int i=0;i<ActionCount;++i) if (i!=Hold) UnregisterHotKey(main,hotkeyBase+i);
        for (int i=0;i<ActionCount;++i) {
            if (i==Hold) continue;
            auto k=m.prefs.keys[i];
            m.conflicts[i]=bind && k.vk && !RegisterHotKey(main,hotkeyBase+i,k.mods|MOD_NOREPEAT,k.vk);
        }
    }
    void cancelRecording() {
        if (m.record<0) return;
        m.record=-1; recordMods=0; registerKeys(true); m.message.clear();
    }
    void assign(int action,Shortcut key) {
        if (!m.prefs.unique(action,key)) {
            m.message=L"This shortcut already belongs to another Pointly action.";
        } else {
            m.prefs.keys[action]=key;
            m.message.clear();
            savePreferences(m.prefs);
        }
        m.record=-1; recordMods=0; registerKeys(true);
        if (m.conflicts[action]) m.message=L"Windows or another app already uses that shortcut.";
        inhibitHold=true;
        settings.render(m);
    }
    bool recordKey(int vk,bool down) {
        if (m.record<0) return false;
        if (down && vk==VK_ESCAPE) { cancelRecording(); settings.render(m); return true; }
        if (modifierKey(vk)) {
            if (down) recordMods|=modifierKey(vk);
            else if (m.record==Hold && recordMods) {
                if (recordMods & (recordMods-1)) assign(Hold,{recordMods,0});
                else {
                    m.message=L"Hold at least two modifiers together. Esc cancels.";
                    recordMods=0; settings.render(m);
                }
            } else recordMods&=~modifierKey(vk);
            return true;
        }
        if (!down) return true;
        int mods=modifiers()|recordMods;
        if (vk==VK_DELETE || vk==VK_BACK) assign(m.record,{0,0});
        else if (!(mods & (MOD_ALT|MOD_CONTROL|MOD_WIN)) && !(vk>=VK_F1 && vk<=VK_F24)) {
            m.message=L"Include Ctrl, Alt or Win, or use a function key.";
            settings.render(m);
        } else assign(m.record,{mods,vk});
        return true;
    }
    void repaintViews() {
        for (View *v:{&panel,&menu,&settings}) {
            if (IsWindowVisible(v->hwnd) && !IsIconic(v->hwnd)) v->render(m);
        }
        if (pointer.showing) pointer.top();
    }
    void sync() {
        shieldSync();
        mouseInput(m.shown() && !suspended && !locked);
        if (!m.shown() || suspended || locked) native.update(false,seconds());
        audio.refresh(m);
        if (m.shown()!=pointer.motion.visible) {
            audio.lastTap=-10;
            pointer.motion.show(m.shown(),seconds());
            audio.play(m.shown()?1:2);
        }
        pointer.dirty=true;
        notify(NIM_MODIFY);
        repaintViews();
    }
    void hideMenu() {
        menu.hover=menu.down=menu.focus=None;
        ShowWindow(menu.hwnd,SW_HIDE);
    }
    void openMenu(POINT at) {
        cancelRecording();
        Display d; d.update(at); d.size(menu,m);
        menu.x=at.x-menu.pixels(menu.width()/2);
        menu.y=at.y;
        if (menu.y+menu.pixels(menu.height(m))>d.work.bottom) menu.y-=menu.pixels(menu.height(m));
        d.clamp(menu,m);
        menu.hover=menu.down=menu.focus=None;
        menu.render(m);
        ShowWindow(menu.hwnd,SW_SHOW);
        SetForegroundWindow(menu.hwnd);
        if (pointer.showing) pointer.top();
    }
    void placePanel() {
        if (!m.prefs.panel) { ShowWindow(panel.hwnd,SW_HIDE); overSince=0; return; }
        bool first=m.prefs.panelX==-99999;
        POINT p=first?mousePosition():POINT{m.prefs.panelX,m.prefs.panelY};
        Display d; d.update(p); d.size(panel,m);
        panel.x=first?d.work.right-panel.pixels(62):p.x;
        panel.y=first?(d.work.bottom+d.work.top-panel.pixels(panel.height(m)))/2:p.y;
        d.clamp(panel,m);
        panel.render(m);
        ShowWindow(panel.hwnd,SW_SHOWNOACTIVATE);
    }
    void expand(bool enabled) {
        if (m.expanded==enabled) return;
        m.expanded=enabled;
        if (enabled && m.prefs.panelX==-99999) {
            m.prefs.panelX=panel.x; m.prefs.panelY=panel.y;
        }
        panel.hover=None;
        placePanel();
    }
    void openSettings() {
        hideMenu();
        if (shielded) leavePresentation();
        if (!IsWindowVisible(settings.hwnd)) {
            Display d; d.update(mousePosition()); d.size(settings,m);
            settings.x=(d.work.left+d.work.right-settings.pixels(settings.width()))/2;
            settings.y=(d.work.top+d.work.bottom-settings.pixels(settings.height(m)))/2;
            settings.hover=settings.down=settings.focus=None;
        }
        settings.render(m);
        ShowWindow(settings.hwnd,SW_RESTORE); SetForegroundWindow(settings.hwnd);
        if (pointer.showing) pointer.top();
    }
    void persistImage() {
        if (!saveImageSettings(m.png)) m.message=L"Windows could not save your image settings.";
    }
    void setAnchor(float x,float y,bool save) {
        if (!m.image.loaded()) return;
        auto rect=View::anchorImage(m);
        m.png.anchor((x-rect.x)/rect.w,(y-rect.y)/rect.h);
        pointer.dirty=true;
        if (save) persistImage();
        settings.render(m);
    }
    void changeSlider(int id,int value,bool save) {
        value=std::clamp(value,sliderMin(id),sliderMax(id));
        int &target=sliderSetting(m,id);
        if (target!=value) {
            target=value;
            pointer.dirty=true;
            repaintViews();
        }
        if (!save) return;
        if (id==Volume) {
            if (!saveProfiles(m)) m.message=L"Windows could not save the volume.";
            audio.refresh(m); audio.play(0);
        } else if (id==Size) savePreferences(m.prefs);
        else persistImage();
    }
    // Native menus and file dialogs run a nested Windows loop. Keep drawing
    // while it owns the thread, and suppress synthetic preview taps.
    struct Modal {
        App &a;
        explicit Modal(App &owner):a(owner) {
            a.modal=true;
            SetTimer(a.main,7,15,nullptr);
        }
        ~Modal() {
            KillTimer(a.main,7);
            a.modal=false;
            a.clicks.down=unsigned(physicalButtons());
        }
    };
    void importImage() {
        Modal dialog(*this);
        auto path=choosePng(settings.hwnd);
        if (path.empty()) return;
        auto bytes=readPng(path);
        auto next=decodePng(bytes);
        if (!next.loaded()) {
            m.message=L"Choose a visible PNG up to 32 MiB, 8192 px per side and 32 MP.";
            return;
        }
        if (!savePng(bytes)) {
            m.message=L"Windows could not save your PNG. The current pointer is unchanged.";
            return;
        }
        m.image=std::move(next);
        m.prefs.style=ImageStyle;
        m.png.anchor(.5,.5);
        persistImage();
        trayStyle=-1;
    }
    void removeImage() {
        auto file=localPng();
        if (file.empty() || (!DeleteFileW(file.c_str()) && GetLastError()!=ERROR_FILE_NOT_FOUND)) {
            m.message=L"Windows could not remove the local copy.";
            return;
        }
        m.image={};
        m.png={};
        persistImage();
        trayStyle=-1;
        m.message=L"Local copy removed. Your original PNG is unchanged.";
    }
    void editPreset(int id) {
        Modal tracking(*this);
        auto &list=m.choices();
        auto old=list;
        auto current=list.active();
        if (id==DeletePreset) {
            auto prompt=L"Delete “"+current.name+L"” from "+styles[m.prefs.style]+L"?";
            if (list.sets.size()==1 || MessageBoxW(settings.hwnd,prompt.c_str(),
                    L"Pointly",MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2)!=IDYES) return;
            list.remove();
        } else {
            const bool copy=id==DuplicatePreset;
            if (copy && list.sets.size()>=256) {
                m.message=L"This style has 256 presets. Delete an unused one first.";
                return;
            }
            PresetDialog d{current.name,copy};
            if (copy) {
                auto prefix=current.name.substr(0,40);
                for (int no=2;no<=258;++no) {
                    d.name=prefix+L" "+std::to_wstring(no);
                    if (std::none_of(list.sets.begin(),list.sets.end(),[&](const auto &s){return s.name==d.name;})) break;
                }
            }
            for (;;) {
                auto result=DialogBoxParamW(instance,MAKEINTRESOURCEW(201),settings.hwnd,
                                             PresetDialog::proc,reinterpret_cast<LPARAM>(&d));
                if (result!=IDOK) {
                    if (result==-1) m.message=L"Could not open the name dialog.";
                    return;
                }
                bool duplicate=false;
                for (size_t i=0;i<list.sets.size();++i)
                    if ((i!=list.selected || copy) && list.sets[i].name==d.name) duplicate=true;
                if (!duplicate) break;
                MessageBoxW(settings.hwnd,L"This name is already in use for this pointer. Choose another name.",
                            L"Pointly",MB_OK|MB_ICONINFORMATION);
            }
            if (copy) list.duplicate(d.name);
            else list.active().name=d.name;
        }
        if (!saveProfiles(m)) {
            list=std::move(old);
            m.message=L"Windows could not save this preset.";
            return;
        }
        if (id==DeletePreset) for (const auto &key:current.files) discardUnused(m.presets,key);
        m.message=id==DeletePreset ? L"Preset deleted." : L"Preset saved.";
    }
    void picker(View &owner,int id) {
        Modal tracking(*this);
        auto &p=m.prefs;
        auto &sound=m.sound();
        HMENU list=CreatePopupMenu();
        if (!list) return;
        bool style=id==StylePicker, preset=id==PresetPicker,transition=id==SoundPicker;
        int selected=style?p.style:preset?int(m.choices().selected):transition?sound.transition:sound.tap;
        auto item=[&](int value,const wchar_t* title) {
            std::wstring escaped;
            for (;*title;++title) {
                if (*title==L'&') escaped+=L'&';
                escaped+=*title;
            }
            AppendMenu(list,MF_STRING|(selected==value?MF_CHECKED:0),20+value,escaped.c_str());
        };
        if (style) {
            for (int i=0;i<StyleCount;++i) item(i,styles[i]);
        } else if (preset) {
            const auto &choices=m.choices().sets;
            for (size_t i=0;i<choices.size();++i) item(int(i),choices[i].name.c_str());
        } else {
            for (int i=transition?6:0;i<(transition?9:6);++i) item(i,soundNames[i]);
            if (!transition) item(MagicTap,soundTitle(MagicTap));
            AppendMenu(list,MF_SEPARATOR,0,nullptr);
            if (!sound.files[transition].empty())
                item(-2,sound.captions[transition].empty()?L"Custom WAV":sound.captions[transition].c_str());
            item(-3,L"Choose File…"); item(-1,L"Off");
        }
        Box anchor=owner.region(id);
        int chosen=TrackPopupMenu(list,TPM_RETURNCMD|TPM_NONOTIFY|TPM_RIGHTALIGN,
            owner.x+owner.pixels(anchor.x+anchor.w),owner.y+owner.pixels(anchor.y+anchor.h),
            0,owner.hwnd,nullptr);
        DestroyMenu(list);
        if (!chosen) return;
        int result=chosen-20;
        if (style) p.style=result;
        else if (preset) {
            if (unsigned(result)<m.choices().sets.size()) m.choices().selected=unsigned(result);
        } else {
            if (result==-3) {
                if (!audio.choose(settings.hwnd,transition,m)) return;
            } else {
                (transition?sound.transition:sound.tap)=result;
            }
            audio.refresh(m); audio.play(transition?1:0);
        }
        if (!style && !saveProfiles(m)) m.message=L"Windows could not save your sound settings.";
    }
    void requestQuit() {
        if (quitting) return;
        quitting=true; m.visible=m.holding=m.present=false; native.update(false,seconds());
        if (modal) {
            HWND active=GetActiveWindow();
            DWORD pid=0;
            if (active && GetWindowThreadProcessId(active,&pid) && pid==GetCurrentProcessId() &&
                    GetWindow(active,GW_OWNER)==settings.hwnd) PostMessageW(active,WM_CLOSE,0,0);
            EndMenu();
        }
        PostQuitMessage(0);
    }
    void invoke(View *v,int id) {
        if (id==None || id==Drag) return;
        auto &p=m.prefs;
        m.message.clear();
        if (v==&menu && id!=Stick && id!=Flashes && id!=ImageRing && !isSlider(id) && id!=Dark && id!=Light && id!=PresetPicker) hideMenu();
        if (id>=Tab && id<Tab+PageCount) { m.page=id-Tab; cancelRecording(); settings.focus=None; }
        else if (id>=Style && id<Style+StyleCount) {
            if (v==&panel && p.style==id-Style) { invoke(v,Show); return; }
            p.style=id-Style;
            if (v!=&settings && !m.present) m.visible=true;
            if (p.style==ImageStyle && !m.image.loaded()) {
                m.page=ImagePage;
                settings.focus=None;
                if (v!=&settings) openSettings();
            }
        }
        else if (id>=Record && id<Record+ActionCount) {
            m.record=id-Record; recordMods=0; registerKeys(false);
            m.message=m.record==Hold?L"Hold two modifiers or press a shortcut. Esc cancels.":
                                     L"Press the new shortcut. Esc cancels.";
        }
        else if (id>=Clear && id<Clear+ActionCount) assign(id-Clear,{0,0});
        else switch (id) {
            case Show:
                if (m.shown()) {
                    m.visible=m.present=m.holding=false; inhibitHold=true;
                } else m.visible=true;
                break;
            case Presentation: m.present=!m.present; break;
            case Floating: p.panel=!p.panel; m.expanded=false; placePanel(); break;
            case Expand: invoke(v,Show); return;
            case Exit: requestQuit(); return;
            case Stick: p.stick=!p.stick; break;
            case Flashes: p.flashes=!p.flashes; break;
            case Single:
                m.sound().single=!m.sound().single;
                if (!saveProfiles(m)) m.message=L"Windows could not save the tap setting.";
                break;
            case Dark: case Light: p.light=(id==Light); break;
            case Invert:
                if (p.style==ImageStyle) { m.png.mirror=!m.png.mirror; persistImage(); }
                else p.light=!p.light;
                break;
            case Bigger: case Smaller:
                if (p.style==ImageStyle) {
                    m.png.size=std::clamp(m.png.size+(id==Bigger?16:-16),24,320);
                    persistImage();
                } else p.size=std::clamp(p.size+(id==Bigger?25:-25),0,100);
                break;
            case ImageMirror: m.png.mirror=!m.png.mirror; persistImage(); break;
            case ImagePress: m.png.press=!m.png.press; persistImage(); break;
            case ImageRing: m.png.ring=!m.png.ring; persistImage(); break;
            case ResetImage: m.png={}; persistImage(); break;
            case ChooseImage: importImage(); break;
            case RemoveImage: removeImage(); settings.focus=None; break;
            case ShowImage:
                if (p.style==ImageStyle && m.shown()) { invoke(v,Show); return; }
                p.style=ImageStyle;
                if (!m.shown()) m.visible=true;
                break;
            case EditImage: m.page=ImagePage; settings.focus=None; openSettings(); break;
            case Settings: openSettings(); break;
            case Login:
                if (setLogin(!m.login)) m.login=!m.login;
                else m.message=L"Windows could not change your startup settings.";
                break;
            case Minimize: ShowWindow(settings.hwnd,SW_MINIMIZE); break;
            case Close:
                if (v==&panel) {
                    p.panel=false; m.expanded=false; placePanel();
                } else { cancelRecording(); ShowWindow(settings.hwnd,SW_HIDE); }
                break;
            case EditSound: m.page=Sound; settings.focus=None; break;
            case StylePicker: case TapPicker: case SoundPicker: case PresetPicker:
                picker(*v,id); break;
            case DuplicatePreset: case RenamePreset: case DeletePreset: editPreset(id); break;
            case SavePreset:
                m.message=saveProfiles(m)?L"Preset saved.":L"Windows could not save your preset.";
                break;
            case PreviewTap: audio.play(0); break;
            case PreviewSlide: audio.play(1); break;
            case Restore:
                std::copy_n(Preferences{}.keys,ActionCount,p.keys);
                cancelRecording(); registerKeys(true); m.message=L"Default shortcuts restored.";
                break;
            case CheckVersion: { Modal dialog(*this); m.message=compareVersion(pickFile(settings.hwnd,false)); break; }
            case AutoCheck: case AutoDownload: updater.toggle(main,m,id); break;
            case UpdateCheck: updater.start(m.updates,updates::Task::Check); break;
            case UpdateDownload: updater.start(m.updates,updates::Task::Download); break;
            case UpdateOpen: updater.start(m.updates,updates::Task::Open); break;
            case UpdateReveal: {
                auto dir=updates::folder(false);
                if (dir.empty() || reinterpret_cast<INT_PTR>(ShellExecuteW(settings.hwnd,L"explore",dir.c_str(),
                        nullptr,nullptr,SW_SHOWNORMAL))<=32) m.message=L"Could not open the Updates folder.";
                break;
            }
            case UpdateReleases: case GitHubProfile: case XProfile: {
                const wchar_t *url=id==UpdateReleases ? L"https://github.com/u7mad/Pointly/releases" :
                    id==GitHubProfile ? L"https://github.com/u7mad" : L"https://x.com/u7madx";
                auto result=ShellExecuteW(settings.hwnd,L"open",url,nullptr,nullptr,SW_SHOWNORMAL);
                if (reinterpret_cast<INT_PTR>(result)<=32) m.message=std::wstring(L"Open in a browser  ")+url;
                break;
            }
            case Feedback: m.message=copyInfo(settings.hwnd)?L"App information copied.":L"Could not open the clipboard."; break;
            default: break;
        }
        if (!savePreferences(p)) m.message=L"Windows could not save your preferences.";
        sync();
    }
    bool testingShortcuts() const {
        return GetForegroundWindow()==settings.hwnd && m.page==Shortcuts && m.record<0;
    }
    void keyAction(int action) {
        if (action<0 || action>=ActionCount || m.record>=0 || modal) return;
        inhibitHold=true; suppressHoldUntil=seconds()+.13;
        m.holding=false;
        if (testingShortcuts()) {
            m.flashKey=action; m.flashUntil=seconds()+.35;
            m.message=L"Shortcut detected.";
            settings.render(m); sync(); return;
        }
        const int ids[]={Show,Presentation,None,Exit};
        invoke(nullptr,action<Tiny?ids[action]:Style+action-Tiny);
    }
    void renderPointer(double now) {
        // Raw input is the only click source while registered. Polling is
        // reserved for the case where registration itself failed.
        int buttons=m.shown()?physicalButtons():0;
        if (!rawInput && m.shown()) {
            DWORD stamp=GetTickCount();
            for (int i=0;i<5;++i) if ((unsigned(buttons)^clicks.down)&(1u<<i))
                button(i,buttons&(1<<i),stamp);
        }
        bool editing=m.page==ImagePage && IsWindowVisible(settings.hwnd) &&
                     (settings.hover==Anchor || settings.down==Anchor);
        pointer.update(now,m,buttons!=0,editing);
        // Native popup menus and always-on-top apps can cover the overlay.
        // Keep the pointer visible without activating its window.
        if (pointer.showing && (modal || now>=checkZOrder)) {
            if (GetWindow(pointer.hwnd,GW_HWNDPREV)) pointer.top();
            checkZOrder=now+.12;
        }
        if (!native.update(!quitting && !locked && !suspended && m.shown() && pointer.showing,now))
            m.message=L"Windows could not hide the system cursor. Try restarting Pointly.";
    }
    void tick() {
        double now=seconds();
        if (locked || suspended) return;
        if (updater.work) {
            bool changed=false;
            if (updater.poll(settings.hwnd,m.updates,changed)) { requestQuit(); return; }
            if (changed && IsWindowVisible(menu.hwnd)) menu.render(m);
            if (changed && IsWindowVisible(settings.hwnd) && !IsIconic(settings.hwnd)) {
                if (!m.updates.busy && settings.focus>=UpdateCheck && settings.focus<=UpdateOpen) settings.focus=None;
                settings.render(m);
            }
        }
        bool escape=pressed(VK_ESCAPE);
        if (!escapeRegistered && escape && !escapeWasDown && shielded) leavePresentation();
        escapeWasDown=escape;
        bool hold=holdPressed(m.prefs.keys[Hold]);
        if (!hold) { ignoreHold=false; inhibitHold=false; hideUntil=0; }
        if (m.record>=0 || now<suppressHoldUntil) inhibitHold=true;
        // Give a longer shortcut (Ctrl+Alt+P, for example) time to finish
        // before treating its modifier prefix as a push-to-poke gesture.
        if (hold && !hideUntil) hideUntil=now+(m.prefs.keys[Hold].vk?0:.135);
        bool active=hold && !m.present && !inhibitHold && now>=hideUntil;
        if (testingShortcuts() && active && !ignoreHold) {
            m.flashKey=Hold; m.flashUntil=now+.35; settings.render(m); ignoreHold=true;
        }
        if (active && testingShortcuts()) active=false;
        if (active!=m.holding) { m.holding=active; sync(); }
        if (m.flashKey>=0 && now>=m.flashUntil) { m.flashKey=-1; settings.render(m); }
        if (m.prefs.panel && panel.down==None && !IsWindowVisible(menu.hwnd)) {
            RECT r{}; GetWindowRect(panel.hwnd,&r);
            if (PtInRect(&r,mousePosition())) {
                collapseAfter=now+.35;
                if (!overSince) overSince=now;
                if (!m.expanded && now-overSince>.15) expand(true);
            } else {
                overSince=0;
                if (m.expanded && now>=collapseAfter) expand(false);
            }
        }
        if (IsWindowVisible(menu.hwnd) && GetForegroundWindow()!=menu.hwnd) hideMenu();
        renderPointer(now);
    }
    void drag(View &v) {
        POINT pt=mousePosition();
        Display d; d.update(pt);
        int px=windowStart.x+pt.x-dragStart.x,py=windowStart.y+pt.y-dragStart.y;
        float oldScale=v.scale;
        d.size(v,m);
        if (oldScale!=v.scale) {
            px=pt.x-int((dragStart.x-windowStart.x)*v.scale/oldScale);
            py=pt.y-int((dragStart.y-windowStart.y)*v.scale/oldScale);
            windowStart={px,py}; dragStart=pt;
        }
        v.x=px; v.y=py;
        d.clamp(v,m);
        if (oldScale!=v.scale) v.render(m);
        else SetWindowPos(v.hwnd,nullptr,v.x,v.y,0,0,SWP_NOZORDER|SWP_NOACTIVATE|SWP_NOSIZE);
    }
    LRESULT onView(View &v,UINT msg,WPARAM wp,LPARAM lp) {
        HWND h=v.hwnd;
        float x=GET_X_LPARAM(lp)/v.scale, y=GET_Y_LPARAM(lp)/v.scale;
        switch (msg) {
            case WM_MOUSEACTIVATE: if (&v==&panel) return MA_NOACTIVATE; break;
            case WM_NCHITTEST: return HTCLIENT;
            case WM_CLOSE:
                if (&v==&menu) hideMenu(); else invoke(&v,Close);
                return 0;
            case WM_ACTIVATE:
                if (LOWORD(wp)==WA_INACTIVE) {
                    if (&v==&menu) hideMenu();
                    else if (&v==&settings && m.record>=0) {
                        cancelRecording(); m.message.clear(); settings.render(m);
                    }
                }
                break;
            case WM_RBUTTONUP:
                if (&v==&panel) openMenu(mousePosition());
                else if (&v==&menu) hideMenu();
                return 0;
            case WM_MOUSEMOVE: {
                if (v.down==Drag) { drag(v); return 0; }
                if (v.down==Anchor) { setAnchor(x,y,false); return 0; }
                if (isSlider(v.down)) {
                    changeSlider(v.down,v.sliderValue(v.down,x),false); return 0;
                }
                TRACKMOUSEEVENT track{sizeof(track),TME_LEAVE,h,0}; TrackMouseEvent(&track);
                int target=v.hit(x,y);
                if (target!=v.hover) { pointer.dirty=true; v.hover=target; v.render(m); }
                return 0;
            }
            case WM_SETCURSOR:
                if (LOWORD(lp)==HTCLIENT) {
                    SetCursor(LoadCursor(nullptr,v.hover==Drag?IDC_SIZEALL:v.hover==None?IDC_ARROW:IDC_HAND));
                    return TRUE;
                }
                break;
            case WM_MOUSELEAVE:
                if (v.hover!=None) { pointer.dirty=true; v.hover=None; v.render(m); }
                return 0;
            case WM_LBUTTONDOWN: {
                int id=v.hit(x,y);
                if (m.record>=0) { cancelRecording(); m.message.clear(); }
                v.focus=None;
                v.down=id;
                if (id!=None) SetCapture(h);
                if (id==Drag) { dragStart=mousePosition(); windowStart={v.x,v.y}; }
                if (id==Anchor) setAnchor(x,y,false);
                else if (isSlider(id)) changeSlider(id,v.sliderValue(id,x),false);
                v.render(m);
                return 0;
            }
            case WM_CAPTURECHANGED:
                if (v.down!=None) { v.down=None; v.render(m); }
                return 0;
            case WM_LBUTTONUP: {
                int id=v.down; v.down=None;
                if (GetCapture()==h) ReleaseCapture();
                if (id==Drag && &v==&panel) {
                    m.prefs.panelX=v.x; m.prefs.panelY=v.y; savePreferences(m.prefs);
                } else if (id==Anchor) setAnchor(x,y,true);
                else if (isSlider(id)) changeSlider(id,v.sliderValue(id,x),true);
                else if (id!=None && id==v.hit(x,y)) invoke(&v,id);
                if (IsWindowVisible(h) && !IsIconic(h)) v.render(m);
                return 0;
            }
            case WM_SYSKEYDOWN: case WM_KEYDOWN:
                if (&v==&settings && recordKey(int(wp),true)) return 0;
                if (wp==VK_ESCAPE) {
                    if (&v==&menu) hideMenu(); else if (shielded) leavePresentation(); else invoke(&v,Close);
                    return 0;
                }
                if (v.focus==Anchor && wp>=VK_LEFT && wp<=VK_DOWN) {
                    int step=pressed(VK_SHIFT)?500:100;
                    m.png.hotX=std::clamp(m.png.hotX+step*((wp==VK_RIGHT)-(wp==VK_LEFT)),0,10000);
                    m.png.hotY=std::clamp(m.png.hotY+step*((wp==VK_DOWN)-(wp==VK_UP)),0,10000);
                    persistImage(); pointer.dirty=true; v.render(m);
                    return 0;
                }
                if (wp==VK_TAB || wp==VK_UP || wp==VK_DOWN) {
                    v.focusNext(wp==VK_UP || (wp==VK_TAB && pressed(VK_SHIFT))); v.render(m); return 0;
                }
                if (isSlider(v.focus) && (wp==VK_LEFT || wp==VK_RIGHT)) {
                    int dir=wp==VK_LEFT?-1:1;
                    int step=v.focus==Size?25:v.focus==Volume?5:pressed(VK_SHIFT)?10:1;
                    changeSlider(v.focus,sliderSetting(m,v.focus)+dir*step,true);
                    v.render(m);
                    return 0;
                }
                if (wp==VK_RETURN || wp==VK_SPACE) {
                    if (!(lp&(LPARAM(1)<<30))) invoke(&v,v.focus);
                    return 0;
                }
                break;
            case WM_KEYUP: case WM_SYSKEYUP:
                if (&v==&settings && recordKey(int(wp),false)) return 0;
                break;
            case WM_SYSCOMMAND:
                if ((wp&0xfff0)==SC_RESTORE) {
                    auto result=DefWindowProc(h,msg,wp,lp); v.render(m); return result;
                }
                break;
        }
        return DefWindowProc(h,msg,wp,lp);
    }
    void resetDisplays() {
        pointer.display.screen=nullptr; pointer.dirty=true;
        placePanel(); hideMenu(); shieldSync(true);
        if (IsWindowVisible(settings.hwnd)) {
            Display d; d.update({settings.x,settings.y}); d.size(settings,m); d.clamp(settings,m); settings.render(m);
        }
    }
    LRESULT onMain(HWND h,UINT msg,WPARAM wp,LPARAM lp) {
        if (taskbarCreated && msg==taskbarCreated) { notify(NIM_ADD); shieldSync(true); return 0; }
        switch(msg) {
            case WM_CLOSE: requestQuit(); return 0;
            case WM_TIMER:
                if (wp==updates::Controller::timer && m.updates.check) {
                    updater.start(m.updates,updates::Task::Check);
                    if (IsWindowVisible(settings.hwnd)) settings.render(m);
                }
                if (wp==7 && modal && !suspended && !locked) renderPointer(seconds());
                return 0;
            case WM_WTSSESSION_CHANGE:
                if (wp==WTS_SESSION_LOCK || wp==WTS_CONSOLE_DISCONNECT || wp==WTS_REMOTE_DISCONNECT) {
                    locked=true; m.present=m.holding=false; inhibitHold=true; sync();
                }
                if (wp==WTS_SESSION_UNLOCK || wp==WTS_CONSOLE_CONNECT || wp==WTS_REMOTE_CONNECT) {
                    locked=false; sync();
                }
                return 0;
            case WM_QUERYENDSESSION: return TRUE;
            case WM_ENDSESSION: if (wp) requestQuit(); return 0;
            case WM_HOTKEY:
                if (wp==escapeHotkey && m.record>=0) { cancelRecording(); settings.render(m); }
                else if (wp==escapeHotkey) leavePresentation();
                else keyAction(int(wp)-hotkeyBase);
                return 0;
            case WM_DISPLAYCHANGE: resetDisplays(); return 0;
            case WM_SETTINGCHANGE: if (wp==SPI_SETWORKAREA) resetDisplays(); return 0;
            case WM_POWERBROADCAST:
                if (wp==PBT_APMSUSPEND) { suspended=true; m.present=m.holding=false; inhibitHold=true; sync(); }
                else if (wp==PBT_APMRESUMEAUTOMATIC || wp==PBT_APMRESUMESUSPEND) { suspended=false; sync(); }
                return TRUE;
            case showSettingsEvent: openSettings(); return 0;
            case WM_INPUT: {
                RAWINPUT input{}; UINT size=sizeof(input);
                if (rawInput && m.shown() && GetRawInputData(reinterpret_cast<HRAWINPUT>(lp),RID_INPUT,&input,&size,
                        sizeof(RAWINPUTHEADER))!=UINT(-1) && input.header.dwType==RIM_TYPEMOUSE) {
                    auto flags=input.data.mouse.usButtonFlags;
                    const DWORD stamp=DWORD(GetMessageTime());
                    // RI_MOUSE_*_DOWN and *_UP use adjacent bit pairs.
                    for (int i=0;i<5 && flags;++i,flags>>=2) {
                        if (flags&1) button(i,true,stamp);
                        if (flags&2) button(i,false,stamp);
                    }
                }
                return DefWindowProc(h,msg,wp,lp);
            }
            case trayEvent:
                if (lp==WM_LBUTTONUP || lp==WM_RBUTTONUP || lp==NIN_KEYSELECT || lp==NIN_SELECT) {
                    if (IsWindowVisible(menu.hwnd)) hideMenu();
                    else openMenu(mousePosition());
                }
                return 0;
        }
        return DefWindowProc(h,msg,wp,lp);
    }

    bool initialize() {
        loadPreferences(m);
        audio.refresh(m);
        appIcon=LoadIcon(instance,MAKEINTRESOURCE(100));
        WNDCLASSEX wc{};
        wc.cbSize=sizeof(wc); wc.hInstance=instance; wc.hIcon=appIcon; wc.hIconSm=appIcon;
        wc.lpfnWndProc=handleWindow; wc.lpszClassName=className; wc.hCursor=LoadCursor(nullptr,IDC_ARROW);
        if (!RegisterClassEx(&wc)) return false;
        main=CreateWindowEx(WS_EX_TOOLWINDOW,className,L"Pointly controller",WS_POPUP,
                            0,0,0,0,nullptr,nullptr,instance,nullptr);
        if (!main) return false;
        sessionEvents=!!WTSRegisterSessionNotification(main,NOTIFY_FOR_THIS_SESSION);
        auto makeView=[&](View &v,DWORD ext,const wchar_t *name) {
            v.hwnd=CreateWindowEx(WS_EX_LAYERED|ext,className,name,WS_POPUP,
                                  0,0,1,1,nullptr,nullptr,instance,&v);
            return v.hwnd!=nullptr;
        };
        if (!makeView(panel,WS_EX_TOOLWINDOW|WS_EX_TOPMOST|WS_EX_NOACTIVATE,L"Pointly controls") ||
            !makeView(menu,WS_EX_TOOLWINDOW|WS_EX_TOPMOST,L"Pointly menu") ||
            !makeView(settings,WS_EX_APPWINDOW,L"Pointly settings")) return false;
        pointer.hwnd=CreateWindowEx(WS_EX_LAYERED|WS_EX_TOPMOST|WS_EX_TRANSPARENT|WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE,
            className,L"Pointly overlay",WS_POPUP,0,0,1,1,nullptr,nullptr,instance,nullptr);
        if (!pointer.hwnd) return false;
        shield=CreateWindowEx(WS_EX_LAYERED|WS_EX_TOPMOST|WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE,
            className,L"Pointly presentation surface",WS_POPUP,0,0,1,1,nullptr,nullptr,instance,nullptr);
        if (!shield || !SetLayeredWindowAttributes(shield,0,1,LWA_ALPHA)) return false;
        registerKeys(true);
        updater.initialize(main,m.updates);
        bool trayReady=notify(NIM_ADD);
        placePanel();
        if (!trayReady || m.conflicts[Toggle] || m.conflicts[Present]) {
            if (!trayReady) {
                m.prefs.panel=1; placePanel();
                m.message=L"Notification icon unavailable. Right-click the toolbar for the menu.";
            }
            else { m.page=Shortcuts; m.message=L"Choose a different shortcut for the highlighted actions."; }
            openSettings();
        }
        return true;
    }
    int run() {
        // High-resolution one-shot timing avoids changing the system timer
        // period. Incoming input events wake the loop immediately.
        constexpr DWORD highResolution=0x2;
        HANDLE timer=CreateWaitableTimerEx(nullptr,nullptr,highResolution,TIMER_MODIFY_STATE|SYNCHRONIZE);
        double next=seconds();
        int result=0;
        while (!quitting) {
            MSG msg{};
            int limit=256;
            while (--limit && PeekMessage(&msg,nullptr,0,0,PM_REMOVE)) {
                if (msg.message==WM_QUIT) { quitting=true; result=int(msg.wParam); break; }
                TranslateMessage(&msg); DispatchMessage(&msg);
            }
            if (quitting) break;
            double now=seconds();
            if (now>=next || (pointer.dirty && pointer.motion.active())) {
                tick();
                next=now+(pointer.motion.active()?1./120.:1./40.);
            }
            double delay=max(.0002,next-seconds());
            LARGE_INTEGER due{}; due.QuadPart=-LONGLONG(delay*1e7);
            bool armed=timer && SetWaitableTimer(timer,&due,0,nullptr,nullptr,FALSE);
            MsgWaitForMultipleObjectsEx(armed?1:0,armed?&timer:nullptr,armed?INFINITE:DWORD(std::ceil(1000*delay)),
                                        QS_ALLINPUT,MWMO_INPUTAVAILABLE);
        }
        if (timer) { CancelWaitableTimer(timer); CloseHandle(timer); }
        return result;
    }
    void cleanup() {
        native.stop();
        if (sessionEvents) WTSUnRegisterSessionNotification(main);
        mouseInput(false);
        if (shielded) { m.present=m.holding=false; shieldSync(); }
        if (main) { registerKeys(false); notify(NIM_DELETE); }
        if (trayIcon) { DestroyIcon(trayIcon); trayIcon=nullptr; }
        for (HWND h:{shield,pointer.hwnd,menu.hwnd,panel.hwnd,settings.hwnd,main}) if (h) DestroyWindow(h);
        UnregisterClass(className,instance);
    }
};

static App *app=nullptr;
LRESULT CALLBACK handleWindow(HWND h,UINT msg,WPARAM wp,LPARAM lp) {
    if (msg==WM_NCCREATE) {
        auto v=static_cast<View*>(reinterpret_cast<CREATESTRUCT*>(lp)->lpCreateParams);
        if (v) { v->hwnd=h; SetWindowLongPtr(h,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(v)); }
    }
    auto v=reinterpret_cast<View*>(GetWindowLongPtr(h,GWLP_USERDATA));
    if (v && app) return app->onView(*v,msg,wp,lp);
    if (app && h==app->main) return app->onMain(h,msg,wp,lp);
    if (app && h==app->shield) {
        switch (msg) {
            case WM_PAINT: {
                PAINTSTRUCT ps{}; HDC dc=BeginPaint(h,&ps);
                FillRect(dc,&ps.rcPaint,static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));
                EndPaint(h,&ps); return 0;
            }
            case WM_SETCURSOR: SetCursor(nullptr); return TRUE;
            case WM_NCHITTEST: return HTCLIENT;
            case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
            case WM_LBUTTONDOWN: case WM_RBUTTONDOWN: case WM_MBUTTONDOWN: case WM_XBUTTONDOWN:
                return TRUE;
            case WM_MOUSEWHEEL: case WM_MOUSEHWHEEL:
            case WM_LBUTTONUP: case WM_RBUTTONUP: case WM_MBUTTONUP: case WM_XBUTTONUP: return TRUE;
        }
    }
    if (msg==WM_NCHITTEST) return HTTRANSPARENT;
    return DefWindowProc(h,msg,wp,lp);
}

// Run without registering hooks, changing preferences or creating a tray icon.
int selfTest() {
    wchar_t executable[4096]{};
    auto count=GetModuleFileNameW(nullptr,executable,4096);
    if (!count || count>=4096 || compareVersion(executable)!=
            L"Version " POINTLY_VERSION_W L"  ·  Same version as this installation.") return 11;
    Model m;
    m.prefs.style=MagicStyle;
    Audio audio;
    audio.refresh(m);
    const auto &wave=audio.cache[0];
    if (m.sound().tap!=MagicTap || m.sound().transition!=-1 ||
            !audio.cache[1].empty() || !audio.cache[2].empty() || wave.size()<=44 ||
            readLE(&wave[24],4)!=44100 || readLE(&wave[22],2)!=1 || readLE(&wave[34],2)!=16 ||
            readLE(&wave[40],4)!=wave.size()-44 ||
            (wave.size()-44)/2!=105840 || pcmAtVolume(wave,100)!=wave) return 12;
    if (audio.playbackFlags(0)&SND_NOSTOP) return 13;
    audio.protectedTap=true;
    if (!(audio.playbackFlags(0)&SND_NOSTOP) || (audio.playbackFlags(1)&SND_NOSTOP)) return 14;
    m.prefs.style=ImageStyle;
    if (m.sound().tap!=-1 || m.sound().transition!=-1) return 18;
    m.logo=loadLogo();
    if (!m.logo.loaded()) return 19;
    m.image=loadLogo();
    if (!m.image.loaded()) return 20;
    View settings{Inspector},panel{Panel},menu{TrayMenu};
    for (float scale:{1.f,1.25f,2.f}) {
        for (View *v:{&settings,&panel,&menu}) {
            v->scale=scale;
            for (int i=0;i<StyleCount*PageCount;++i) {
                m.page=i/StyleCount; m.expanded=m.page%2; m.prefs.style=i%StyleCount;
                if (!v->render(m) || v->count==0) return 2;
                if ((v==&menu || (v==&panel && m.expanded) || (v==&settings && m.page==General)) &&
                    v->region(Style+ImageStyle).w<=0) return 21;
                if (v==&settings && m.page==Updates)
                    for (int id:{AutoCheck,AutoDownload,UpdateCheck,UpdateReleases}) if (v->region(id).w<=0) return 25;
                if (v==&settings && m.page==About &&
                    (v->region(GitHubProfile).w<=0 || v->region(XProfile).w<=0)) return 22;
                if (v==&settings && m.page==General && m.prefs.style==ImageStyle &&
                    (v->region(EditImage).w<=0 || v->region(Stick).w>0)) return 23;
                if (v==&settings && m.page==ImagePage)
                    for (int id:{Anchor,ChooseImage,RemoveImage,ResetImage,ShowImage,ImageSize,ImageOpacity,
                                ImageRotation,ImageMirror,ImagePress,ImageRing}) if (v->region(id).w<=0) return 24;
                auto &s=v->surface;
                if (!s.pixels[(v->pixels(8)*s.w+v->pixels(24))*4+3]) return 3;
                for (int j=0;j<v->count;++j) {
                    auto r=v->regions[j];
                    if (r.b.x<0 || r.b.y<0 || r.b.x+r.b.w>v->width() || r.b.y+r.b.h>v->height(m)) return 4;
                    if (r.id!=Drag && v->hit(r.b.x+r.b.w/2,r.b.y+r.b.h/2)!=r.id) return 5;
                    if (r.id==Size || r.id==Volume) {
                        float start=r.b.x+v->sliderInset(r.id),end=r.b.x+r.b.w-v->sliderInset(r.id);
                        for (int k=0;k<=4;++k)
                            if (v->sliderValue(r.id,start+(end-start)*k/4)!=k*25) return 8;
                    }
                }
                for (int j=0;j<v->count;++j) {
                    v->focusNext(false); if (v->focus==None) return 9;
                    v->focusNext(true); if (v->focus==None) return 10;
                }
                v->focus=None;
            }
        }
    }
    pointly::Motion motion;
    motion.show(true,0); motion.step(.4,150,150,1024,768,false);
    Surface scratch;
    for (int style=0;style<StyleCount;++style) {
        pointly::Options options; options.style=style; options.image=m.imageOptions();
        if (!scratch.paint(nullptr,0,0,480,680,[&](Graphics &g){
            Canvas c(g,m.image.pixels.get()); pointly::draw(c,motion,options);
        })) return 6;
        int opaque=0, translucent=0;
        for (int y=0;y<680;++y) for (int x=0;x<480;++x) {
            auto alpha=scratch.pixels[(y*scratch.w+x)*4+3];
            opaque+=alpha==255; translucent+=alpha>0 && alpha<255;
        }
        if (opaque<250 || translucent<250) return 7;
    }
    static_assert(SwordStyle==pointly::swordID && MagicStyle==pointly::wandID && ImageStyle==pointly::imageID);
    for (int style:{SwordStyle,MagicStyle,ImageStyle}) {
        auto action=motion;
        action.step(.410,220,230,1024,768,false);
        action.click(.410,style,220,230);
        Surface plain;
        bool effectVisible=false;
        unsigned goldPixels=0;
        for (double age:{.03,.08,.14,.22,.33,.48,.67,.92,1.18}) {
            action.step(.410+age,220,230,1024,768,false);
            auto paint=[&](Surface &s,bool effects) {
                pointly::Options options;
                options.style=style; options.flashes=effects; options.image=m.imageOptions(); options.image.ring=effects;
                return s.paint(nullptr,0,0,480,680,[&](Graphics &g){
                    Canvas c(g,m.image.pixels.get()); pointly::draw(c,action,options);
                });
            };
            if (!paint(plain,false) || !paint(scratch,true)) return 15;
            for (int row=0;row<680;++row) {
                auto base=plain.pixels+row*plain.w*4, painted=scratch.pixels+row*scratch.w*4;
                if (!std::memcmp(base,painted,480*4)) continue;
                effectVisible=true;
                if (style!=MagicStyle) continue;
                // Sample only the spell over a transparent backdrop. The
                // premultiplied DIB uses blue, green, red and alpha bytes.
                for (int x=0;x<480*4;x+=4) {
                    if (base[x+3] || painted[x+3]<24) continue;
                    int blue=painted[x], green=painted[x+1], red=painted[x+2];
                    if (red>=green && green>blue+8 && red>blue+20) ++goldPixels;
                }
            }
        }
        if (!effectVisible) return 16;
        if (style==MagicStyle && goldPixels<20) return 17;
    }
    return 0;
}
}

int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,LPWSTR args,int) {
    using namespace desktop;
    if (!wcsncmp(args,CursorVisibility::command,CursorVisibility::prefix))
        return CursorVisibility::guard(args+CursorVisibility::prefix);
    const auto com=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
    GdiplusStartupInput input;
    ULONG_PTR token=0;
    if (GdiplusStartup(&token,&input,nullptr)!=Ok) {
        if (SUCCEEDED(com)) CoUninitialize();
        return 1;
    }
    int status=0;
    if (!wcscmp(args,L"--self-test")) status=selfTest();
    else {
        HANDLE mutex=CreateMutex(nullptr,FALSE,L"Local\\Pointly.Desktop.1");
        if (mutex && GetLastError()==ERROR_ALREADY_EXISTS) {
            HWND target=FindWindow(className,L"Pointly controller");
            if (target && wcscmp(args,L"--login")) { DWORD pid=0; GetWindowThreadProcessId(target,&pid); AllowSetForegroundWindow(pid);
                PostMessage(target,showSettingsEvent,0,0); }
        } else {
            App runner(instance); app=&runner;
            if (runner.initialize()) {
                if (wcscmp(args,L"--login") && !IsWindowVisible(runner.settings.hwnd)) runner.openSettings();
                status=runner.run();
            }
            else { MessageBox(nullptr,L"Pointly could not initialize the desktop overlay.",L"Pointly",MB_ICONERROR); status=1; }
            runner.cleanup(); app=nullptr;
        }
        if (mutex) CloseHandle(mutex);
    }
    GdiplusShutdown(token);
    if (SUCCEEDED(com)) CoUninitialize();
    return status;
}
