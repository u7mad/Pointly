#pragma once
#include "Canvas.hpp"
#include "Presets.hpp"
#include <string>
#include <array>

// Windows/build.py derives POINTLY_VERSION from Pointly.rc.
#define POINTLY_WIDEN_LITERAL(x) L##x
#define POINTLY_WIDEN(x) POINTLY_WIDEN_LITERAL(x)
#define POINTLY_VERSION_W POINTLY_WIDEN(POINTLY_VERSION)
namespace desktop {
enum Control {
    None=-1, Show, Presentation, Floating, Stick, Flashes, Size, Dark, Light, Settings,
    Exit, StylePicker, Login, TapPicker, Single, SoundPicker, Volume, Restore, CheckVersion,
    Feedback, Drag, Close, Minimize, Bigger, Smaller, Invert, Expand, PreviewTap, PreviewSlide,
    PresetPicker, DuplicatePreset, RenamePreset, DeletePreset, SavePreset, EditSound, GitHubProfile, XProfile,
    AutoCheck, AutoDownload, UpdateCheck, UpdateDownload, UpdateOpen, UpdateReveal, UpdateReleases,
    Style=50, Tab=60, Record=70, Clear=90,
    EditImage=110, ChooseImage, RemoveImage, ResetImage, ImageSize, ImageOpacity, ImageRotation,
    ImageMirror, ImagePress, ImageRing, Anchor, ShowImage
};
enum Page { General, ImagePage, Sound, Shortcuts, License, Updates, About, PageCount };
enum WindowKind { Panel, TrayMenu, Inspector };
constexpr const wchar_t *styles[]={L"Tiny hand",L"Cat paw",L"Middle child",L"Classic arrow",
                                  L"Robot",L"Foam finger",L"Dragon",L"Sword",L"Magic wand",L"Custom PNG"};
static_assert(sizeof(styles) / sizeof(*styles) == StyleCount);
constexpr const wchar_t *tabs[]={L"General",L"Custom PNG",L"Sound",L"Shortcuts",L"License",L"Updates",L"About"};
constexpr const wchar_t *soundNames[]={L"Soft",L"Tick",L"Glass",L"Pop",L"Slap",L"Impact",
                                       L"Ratchet",L"Swoosh",L"Whistle"};
inline const wchar_t *soundTitle(int id) {
    return id==MagicTap ? L"Magic" : id==-1 ? L"Off" : id==-2 ? L"Custom WAV" : soundNames[id];
}
inline const wchar_t *effectLabel(int style) {
    if (style==ImageStyle) return L"Click ring";
    if (style==MagicStyle) return L"Show magic on taps";
    if (style==SwordStyle) return L"Show slash on taps";
    return L"Show flashes on taps";
}
inline std::wstring shortcutName(Shortcut key) {
    std::wstring out;
    if (key.mods&MOD_CONTROL) out+=L"Ctrl + ";
    if (key.mods&MOD_ALT) out+=L"Alt + ";
    if (key.mods&MOD_SHIFT) out+=L"Shift + ";
    if (key.mods&MOD_WIN) out+=L"Win + ";
    if (key.vk) {
        wchar_t name[48]{};
        auto scan=MapVirtualKey(key.vk,MAPVK_VK_TO_VSC_EX);
        if (!GetKeyNameText(((scan&255)<<16) | ((scan>255)<<24),name,48)) swprintf(name,48,L"Key %d",key.vk);
        out+=name;
    } else if (out.size()>=3) out.resize(out.size()-3);
    return out;
}
struct UpdateState {
    bool check=true,download=true,arm=false,busy=false,failed=false,available=false,ready=false;
    int progress=-1;
    std::wstring status=L"Check GitHub for the latest stable release.",latest,checked;
};
struct Model {
    UpdateState updates;
    Preferences prefs;
    ImageSettings png;
    ImageAsset image, logo;
    pointly::ImageOptions imageOptions() const { return png.options(image.width,image.height); }
    Presets presets;
    StylePresets &choices() { return presets.styles[prefs.style]; }
    const StylePresets &choices() const { return presets.styles[prefs.style]; }
    AudioProfile &sound() { return choices().active(); }
    const AudioProfile &sound() const { return choices().active(); }
    bool visible=false,present=false,holding=false,expanded=false,login=false;
    bool conflicts[ActionCount]{};
    int page=General,record=-1;
    double flashUntil=0;
    int flashKey=-1;
    std::wstring message;
    bool shown() const { return visible || present || holding; }
};

inline bool isSlider(int id) { return id==Size || id==Volume || (id>=ImageSize && id<=ImageRotation); }
inline int sliderMin(int id) { return id==ImageSize?24:id==ImageOpacity?20:id==ImageRotation?-180:0; }
inline int sliderMax(int id) { return id==ImageSize?320:id==ImageRotation?180:100; }
inline int &sliderSetting(Model &m,int id) {
    if (id==ImageSize) return m.png.size;
    if (id==ImageOpacity) return m.png.opacity;
    if (id==ImageRotation) return m.png.rotation;
    return id==Size?m.prefs.size:m.sound().volume;
}
struct Region { int id; Box b; };
struct View {
    WindowKind kind;
    HWND hwnd=nullptr;
    int x=0,y=0;
    float scale=1;
    Surface surface;
    int hover=None, down=None, focus=None;
    Region regions[64]{};
    int count=0;
    explicit View(WindowKind what):kind(what) {}
    int width() const { return kind==Panel?50:kind==TrayMenu?280:700; }
    int height(const Model &m) const { return kind==Panel?(m.expanded?240+36*StyleCount:150):kind==TrayMenu?625:700; }
    int pixels(float points) const { return int(std::round(points*scale)); }
    int hit(float px,float py) const {
        for (int i=count-1;i>=0;--i) if (regions[i].b.contains(px,py)) return regions[i].id;
        return None;
    }
    Box region(int id) const {
        for (int i=0;i<count;++i) if (regions[i].id==id) return regions[i].b;
        return {};
    }
    void focusNext(bool reverse) {
        int pos=-1;
        for (int i=0;i<count;++i) if (regions[i].id==focus) pos=i;
        for (int n=0;n<count;++n) {
            if (pos<0) pos=reverse?count: -1;
            pos=(pos+(reverse?-1:1)+count)%count;
            if (regions[pos].id!=Drag) { focus=regions[pos].id; return; }
        }
    }
    void add(int id,Box b) { if (count<64) regions[count++]={id,b}; }
    bool hot(int id) const { return id==hover || id==down || id==focus; }
    void toggle(UI &ui,int id,Box b,bool value) {
        add(id,b);
        if (hot(id)) ui.box(b,7,0x0fffffff);
        float x=b.x+b.w-57,y=b.y+b.h/2-10;
        ui.box({x,y,43,20},10,value?mint:0xff4c607c);
        ui.box({x+(value?20:3),y+2,20,16},8,value?onMint:white);
    }
    void slider(UI &ui,int id,Box b,int value,float captionWidth) {
        add(id,b);
        float left=b.x+captionWidth,right=b.x+b.w-captionWidth,y=b.y+b.h/2;
        float knob=left+(right-left)*value/100.f;
        ui.box({left,y-2.5f,right-left,5},2.5f,0x44ffffff);
        if (value>0) ui.box({left,y-2.5f,knob-left,5},2.5f,mint);
        if (id==Size) for (int i=0;i<5;++i) ui.box({left+i*(right-left)/4-1,y+7,2,2},1,0x70ffffff);
        ui.box({knob-10,y-8,20,16},8,hot(id)?white:0xffdfdfe4,0x20000000);
        bool loud=id==Volume;
        Box a{b.x,b.y,captionWidth-6,b.h};
        Box z{right+6,b.y,captionWidth-6,b.h};
        ui.text(a,loud?L"Off":L"Small",11,muted,StringAlignmentFar);
        ui.text(z,loud?L"Loud":L"Large",11,muted);
    }
    float sliderInset(int id) const { return kind==TrayMenu || id>=ImageSize?12.f:id==Size?74.f:44.f; }
    int sliderValue(int id,float px) const {
        Box b=region(id);
        float inset=sliderInset(id);
        float fraction=std::clamp((px-b.x-inset)/(b.w-2*inset),0.f,1.f);
        return id==Size?int(std::round(4*fraction))*25:
            sliderMin(id)+int(std::round((sliderMax(id)-sliderMin(id))*fraction));
    }
    void colorChoice(UI &ui,float x,float y,bool light) {
        ui.box({x,y,116,26},6,0x18ffffff);
        for (int i=0;i<2;++i) {
            Box b{x+58*i,y,58,26}; add(Dark+i,b);
            if (i==light || hot(Dark+i)) ui.box(b,6,i==light?mint:0x20ffffff);
            ui.text(b,i?L"Light":L"Dark",13,i==light?onMint:white,StringAlignmentCenter);
        }
    }
    void panel(UI &ui,const Model &m) {
        float heightNow=float(height(m));
        ui.box({2,2,46,heightNow-4},15,0xf011192b,0x55ffffff);
        add(Drag,{2,2,46,30});
        for (int i=0;i<6;++i) ui.box({17.f+i%3*7,11.f+i/3*6,3,3},1.5,hot(Drag)?white:0x8cffffff);
        ui.line(10,28,40,28,0x35ffffff);
        const int endControls[]={Bigger,Smaller,Invert,Close};
        const float endY[]={77,113,149,197};
        const float span=36.f*StyleCount;
        ui.line(10,65,40,65,0x35ffffff);
        if (m.expanded) {
            ui.line(10,72+span,40,72+span,0x35ffffff);
            ui.line(10,188+span,40,188+span,0x35ffffff);
        } else ui.line(10,106,40,106,0x35ffffff);
        for (int index=0; index<(m.expanded?StyleCount+5:3); ++index) {
            int id=Presentation;
            float y=29;
            if (!m.expanded && index>0) {
                id=index==1?Expand:Close;
                y=index==1?70:109;
            } else if (index>StyleCount) {
                int j=index-StyleCount-1;
                id=endControls[j];
                y=span+endY[j];
            } else if (index>0) {
                id=Style+index-1;
                y=70+36*(index-1);
            }
            Box b{7,y,36,35};
            add(id,b);
            bool selected=(id==Presentation && (m.present||m.holding)) || (id==Invert && (m.prefs.style==ImageStyle?m.png.mirror:m.prefs.light)) ||
                          ((id==Style+m.prefs.style || id==Expand) && m.shown());
            const bool custom=m.prefs.style==ImageStyle;
            bool dim=(id==Bigger && (custom?m.png.size>=320:m.prefs.size>=100)) ||
                     (id==Smaller && (custom?m.png.size<=24:m.prefs.size<=0));
            if ((hot(id) || selected) && !dim) ui.box(b.inset(1),8,selected?(id==Presentation?0xff275657:0x58ffffff):0x30ffffff);
            if (id==Expand || (id>=Style && id<Style+StyleCount)) ui.icon(b,id==Expand?m.prefs.style:id-Style,m.prefs.light,23);
            else if (index==0) {
                ui.box({16,b.y+10,18,14},2,0,white,1.7f);
                ui.canvas.begin(); ui.canvas.move(23,b.y+13); ui.canvas.line(23,b.y+21);
                ui.canvas.line(29,b.y+17); ui.canvas.close(); ui.canvas.paint(0xffffffff,0,0);
            } else if (id==Invert && custom) ui.glyph(b,L"\uE8AB",17);
            else if (id==Invert) {
                Pen outline(Color(white),1.6f); SolidBrush fill{Color(white)};
                ui.g.DrawEllipse(&outline,17.f,b.y+9,16.f,16.f);
                ui.g.FillPie(&fill,17.f,b.y+9,16.f,16.f,90.f,180.f);
            } else ui.glyph(b,id==Bigger?L"\uE710":id==Smaller?L"\uE738":L"\uE711",17,dim?0x66ffffff:white);
        }
    }
    void menu(UI &ui,const Model &m) {
        const auto &p=m.prefs;
        ui.box({2,2,276,621},15,0xfa11192b,0x50ffffff);
        auto row=[&](float y,int id,const wchar_t *label,int action,bool checked=false){
            Box b{8,y,264,29}; add(id,b);
            bool highlight=hot(id);
            if (highlight) ui.box(b,6,0xff275657);
            if (checked) ui.glyph({11,y,22,29},L"\uE73E",12);
            ui.text({34,y,149,29},label,14);
            if (action>=0)
                ui.text({167,y,96,29},shortcutName(p.keys[action]).c_str(),12,highlight?white:muted,StringAlignmentFar);
        };
        row(8,Show,m.shown()?L"Hide pointer":L"Show pointer",Toggle);
        row(37,Presentation,L"Presentation mode",Present,m.present);
        row(66,Floating,L"Floating panel",-1,p.panel);
        for (int y:{99,510,579}) ui.line(16,y,264,y,0x27ffffff);
        ui.text({34,103,200,24},L"Pointer mood",12,muted,StringAlignmentNear,true);
        const bool hasStick=p.style<SwordStyle;
        const bool custom=p.style==ImageStyle;
        toggle(ui,custom?ImageRing:hasStick?Stick:Flashes,{10,127,267,31},custom?m.png.ring:hasStick?p.stick:p.flashes);
        ui.text({34,127,185,31},hasStick?L"Show stick":effectLabel(p.style));
        Box track{22,159,243,30}; add(custom?ImageSize:Size,track);
        float start=track.x+12, end=track.x+track.w-12, thumb=start+(end-start)*(custom?(m.png.size-24)/296.f:p.size/100.f);
        ui.box({start,171,end-start,5},2,0x40ffffff);
        if (thumb>start) ui.box({start,171,thumb-start,5},2,mint);
        ui.box({thumb-10,165,20,17},8,hot(custom?ImageSize:Size)?white:0xffdedee1);
        ui.text({34,186,105,17},custom?L"24 px":L"Small",10,muted);
        ui.text({140,186,113,17},custom?L"320 px":L"Large",10,muted,StringAlignmentFar);
        for (int i=0;i<StyleCount;++i) {
            float y=209+30*i;
            Box b{8,y,264,29}; add(Style+i,b);
            if (hot(Style+i) || p.style==i) ui.box(b,6,hot(Style+i)?0xff275657:0x29ffffff);
            ui.icon({12,y,30,29},i,p.light,22);
            ui.text({48,y,134,29},styles[i],14);
            ui.text({174,y,88,29},shortcutName(p.keys[Tiny+i]).c_str(),12,
                    hot(Style+i)?white:muted,StringAlignmentFar);
        }
        if (custom) button(ui,{16,514,246,26},EditImage,L"Edit custom PNG…");
        else {
            ui.text({20,513,100,30},L"Color");
            colorChoice(ui,146,515,p.light);
        }
        ui.text({20,545,90,30},L"Sound");
        button(ui,{85,546,177,26},PresetPicker,m.sound().name.c_str(),true);
        button(ui,{16,587,125,27},Settings,L"Settings…");
        if (m.updates.available) ui.box({118,597,7,7},3.5f,mint);
        button(ui,{146,587,118,27},Exit,L"Quit Pointly");
    }
    void button(UI &ui,Box b,int id,const wchar_t* label,bool picker=false) {
        add(id,b);
        unsigned fill=hot(id)?0xff435a77:0xff31445f;
        bool primary=id==Show || id==ShowImage || id==SavePreset || id==ChooseImage ||
                     id==UpdateDownload || id==UpdateOpen;
        if (primary) fill=hot(id)?0xff89f6dc:mint;
        ui.box(b,6,fill,0x0cffffff);
        Box title=b; if (picker) title.w-=20;
        ui.text(title,label,13,primary?onMint:id==RemoveImage?0xffffa7aa:white,StringAlignmentCenter,primary);
        if (picker) ui.glyph({b.x+b.w-24,b.y,20,b.h},L"\uE70D",11);
    }
    void imageSlider(UI &ui,int id,Box b,int value,const wchar_t* unit) {
        add(id,b);
        const float start=b.x+12,y=b.y+b.h/2;
        const float t=float(value-sliderMin(id))/(sliderMax(id)-sliderMin(id));
        const float span=b.w-24;
        ui.box({start,y-2,span,4},2,0xff425574);
        if (t>0) ui.box({start,y-2,t*span,4},2,mint);
        if (id==ImageRotation) ui.line(start+span/2,y+5,start+span/2,y+9,muted);
        ui.box({start+t*span-8,y-8,16,16},8,hot(id)?mint:white,0x35000000);
        auto text=std::to_wstring(value)+unit;
        ui.text({598,b.y,62,b.h},text.c_str(),13,white,StringAlignmentFar,true);
    }
    static Box anchorImage(const Model &m) {
        auto p=pointly::imagePose(m.imageOptions(),294,281,166,1,true);
        return {float(p.x-p.w/2),float(p.y-p.h/2),float(p.w),float(p.h)};
    }
    void imagePage(UI &ui,const Model &m) {
        const auto &a=m.png;
        const bool has=m.image.loaded();
        const bool live=m.shown() && m.prefs.style==ImageStyle;
        if (has) button(ui,{454,18,142,30},ShowImage,live?L"Hide pointer":L"Show PNG");
        ui.box({171,82,504,66},12,card);
        ui.text({187,90,244,24},has?L"Pointer image":L"Import a PNG",15,white,StringAlignmentNear,true);
        auto dims=std::to_wstring(m.image.width)+L" × "+std::to_wstring(m.image.height)+L" px";
        ui.text({187,113,270,24},has?dims.c_str():L"Transparent backgrounds work best.",12,muted);
        button(ui,{has?452.f:523.f,100,has?105.f:136.f,30},ChooseImage,has?L"Replace…":L"Choose PNG…");
        if (has) button(ui,{567,100,92,30},RemoveImage,L"Remove");
        auto checkers=[&](Box b) {
            ui.box(b,12,card);
            for (int j=0;j<11;++j) for (int i=0;i<14;++i)
                ui.box({b.x+11+16*i,193.f+16*j,16,16},0,(i+j)%2?0xff142035:0xff19283e);
        };
        checkers({171,162,246,238}); checkers({429,162,246,238});
        ui.text({186,163,205,30},L"Hotspot",13,white,StringAlignmentNear,true);
        ui.text({444,163,205,30},L"Preview",13,white,StringAlignmentNear,true);
        if (has) {
            auto opt=m.imageOptions();
            auto r=anchorImage(m);
            Box area{182,193,224,176}; add(Anchor,area);
            ui.canvas.image(pointly::imagePose(opt,294,281,166,1,true));
            float x=r.x+r.w*float(opt.hotX),y=r.y+r.h*float(opt.hotY);
            Pen edge(Color(ink),5), center(Color(mint),2);
            for (auto pen:{&edge,&center}) {
                ui.g.DrawEllipse(pen,x-6,y-6,12.f,12.f);
                ui.g.DrawLine(pen,x-11,y,x+11,y);
                ui.g.DrawLine(pen,x,y-11,x,y+11);
            }
            if (hot(Anchor)) ui.box(area,3,0,mint);
            auto pose=pointly::imagePose(opt,552,281,134*std::sqrt(opt.size/320.),1);
            const double dx=(pose.hotX-.5)*pose.w*(pose.mirror?-1.:1.);
            const double dy=(pose.hotY-.5)*pose.h;
            pose.hotX=pose.hotY=.5;
            ui.canvas.image(pose);
            const float px=float(pose.x+std::cos(pose.angle)*dx-std::sin(pose.angle)*dy);
            const float py=float(pose.y+std::sin(pose.angle)*dx+std::cos(pose.angle)*dy);
            ui.box({px-4,py-4,8,8},4,mint,ink,2);
            auto coords=L"X "+std::to_wstring(int(std::round(opt.hotX*(m.image.width-1))))+
                        L"     Y "+std::to_wstring(int(std::round(opt.hotY*(m.image.height-1))));
            ui.text({178,369,232,30},coords.c_str(),12,muted,StringAlignmentCenter);
            ui.text({436,369,232,30},L"Scaled to fit",12,muted,StringAlignmentCenter);
        } else {
            ui.icon({244,229,100,100},ImageStyle,false,58);
            ui.icon({502,229,100,100},ImageStyle,false,58);
            ui.text({178,369,232,30},L"Choose an image to begin",12,muted,StringAlignmentCenter);
            ui.text({436,369,232,30},L"Your pointer appears here",12,muted,StringAlignmentCenter);
        }
        ui.text({174,404,505,27},has?L"Click or drag on the left image to set the exact click point.":
                L"Up to 32 MiB, 8192 px per side and 32 million pixels.",12,muted);
        ui.box({171,440,504,182},12,card);
        const wchar_t *names[]={L"Size",L"Opacity",L"Rotation"};
        const wchar_t *units[]={L" px",L"%",L"°"};
        const int values[]={a.size,a.opacity,a.rotation};
        for (int i=0;i<3;++i) {
            float y=444.f+i*41;
            ui.text({188,y,92,41},names[i],14);
            imageSlider(ui,ImageSize+i,{278,y,315,41},values[i],units[i]);
        }
        ui.line(186,568,660,568,0x20ffffff);
        const int ids[]={ImageMirror,ImagePress,ImageRing};
        const wchar_t *labels[]={L"Mirror",L"Press effect",L"Click ring"};
        const bool checked[]={bool(a.mirror),bool(a.press),bool(a.ring)};
        for (int i=0;i<3;++i) {
            float x=176.f+165*i;
            toggle(ui,ids[i],{x,573,164,42},checked[i]);
            ui.text({x+12,573,94,42},labels[i],13);
        }
        ui.text({174,628,315,30},L"Changes are saved on this computer.",12,muted);
        button(ui,{519,629,155,29},ResetImage,L"Reset adjustments");
    }
    void settings(UI &ui,const Model &m) {
        const auto &p=m.prefs;
        ui.box({1,1,698,698},15,ink);
        ui.box({1,1,145,698},15,0xff17233a); ui.box({125,1,21,698},0,0xff17233a);
        ui.box({1,1,698,698},15,0,0x38ffffff);
        add(Drag,{2,2,696,64});
        ui.logo({14,15,34,34},m.logo.pixels.get());
        ui.text({51,14,90,36},L"Pointly",16,white,StringAlignmentNear,true);
        ui.text({171,8,370,50},tabs[m.page],18,white,StringAlignmentNear,true);
        ui.line(171,66,675,66,0x26ffffff);
        for (int i=0;i<2;++i) {
            int id=i?Close:Minimize;
            Box b{611.f+41*i,13,37,36}; add(id,b);
            if (hot(id)) ui.box(b,7,i?0xffcc353f:0x20ffffff);
            ui.glyph(b,i?L"\uE8BB":L"\uE921",13);
        }
        const wchar_t *symbols[]={L"\uE713",L"\uEB9F",L"\uE767",L"\uE765",L"\uE8D7",L"\uE895",L"\uE946"};
        for (int i=0;i<PageCount;++i) {
            float y=i==About?596.f:72.f+i*47;
            Box b{9,y,128,41}; add(Tab+i,b);
            const bool active=i==m.page;
            if (active || hot(Tab+i)) ui.box(b,9,active?0xff22484f:0x14ffffff);
            ui.glyph({14,y,29,41},symbols[i],15,active?mint:muted);
            if (i==Updates && m.updates.available) ui.box({120,y+17,7,7},3.5f,mint);
            ui.text({44,y,91,41},tabs[i],13,active?mint:white,StringAlignmentNear,active);
        }
        ui.line(18,650,128,650,0x28ffffff);
        ui.text({8,654,130,36},L"made by a7mad",12,muted,StringAlignmentCenter);
        auto section=[&](int y,const wchar_t* name,int h) {
            ui.text({175,float(y),490,33},name,14,white,StringAlignmentNear,true);
            ui.box({171,float(y+36),504,float(h)},11,card);
        };
        auto label=[&](int y,const wchar_t* title,bool separator=true) {
            ui.text({185,float(y),295,44},title);
            if (separator) ui.line(185,y+44,661,y+44,0x17ffffff);
        };
        auto setting=[&](int y,const wchar_t* title,int id,bool on,bool sep=true){
            toggle(ui,id,{172,float(y),502,44},on); label(y,title,sep);
        };
        auto hint=[&](int y,const wchar_t *msg) { ui.text({185,float(y),470,20},msg,12,muted); };
        if (m.page==General) {
            button(ui,{459,18,137,30},Show,m.shown()?L"Hide pointer":L"Show pointer");
            section(79,L"Pointer mood",290);
            if (p.style==ImageStyle) {
                label(115,L"Custom PNG");
                button(ui,{470,124,191,27},EditImage,m.image.loaded()?L"Edit image and hotspot":L"Choose image…");
            } else if (p.style<SwordStyle) setting(115,L"Show stick",Stick,p.stick);
            else {
                label(115,L"Tap sound");
                const auto &a=m.sound();
                auto title=a.tap==-2 && !a.captions[0].empty()?a.captions[0].c_str():soundTitle(a.tap);
                button(ui,{477,124,184,26},TapPicker,title,true);
            }
            if (p.style==ImageStyle) {
                setting(160,L"Click ring",ImageRing,m.png.ring);
                label(205,L"Size"); imageSlider(ui,ImageSize,{315,205,278,44},m.png.size,L" px");
            } else {
                setting(160,effectLabel(p.style),Flashes,p.flashes);
                label(205,L"Size"); slider(ui,Size,{340,205,321,44},p.size,sliderInset(Size));
            }
            label(250,L"Style"); button(ui,{518,259,143,26},StylePicker,styles[p.style],true);
            for (int i=0;i<StyleCount;++i) {
                Box b{185.f+i*48.f,304,44,47}; add(Style+i,b);
                if (p.style==i || hot(Style+i)) ui.box(b,9,p.style==i?0xff255357:0x29ffffff);
                ui.icon(b,i,p.light,34);
            }
            ui.line(185,359,661,359,0x17ffffff);
            if (p.style==ImageStyle) setting(360,L"Mirror horizontally",ImageMirror,m.png.mirror,false);
            else { label(360,L"Color",false); colorChoice(ui,545,369,p.light); }
            section(419,L"Sound",47);
            label(456,L"Preset",false);
            button(ui,{353,465,205,27},PresetPicker,m.sound().name.c_str(),true);
            button(ui,{567,465,94,27},EditSound,L"Edit sounds");
            section(514,L"App",90);
            setting(550,L"Floating panel",Floating,p.panel);
            setting(595,L"Launch at login",Login,m.login,false);
        } else if (m.page==ImagePage) {
            imagePage(ui,m);
        } else if (m.page==Sound) {
            const auto &sound=m.sound();
            section(79,L"Sound presets",159);
            ui.icon({185,123,52,51},p.style,p.light,41);
            ui.text({249,119,176,28},L"Pointer style",13,muted);
            ui.text({249,144,177,27},styles[p.style],16,white,StringAlignmentNear,true);
            button(ui,{480,134,181,29},StylePicker,styles[p.style],true);
            ui.line(185,179,661,179,0x17ffffff);
            label(180,L"Active preset",false);
            button(ui,{373,189,288,27},PresetPicker,sound.name.c_str(),true);
            button(ui,{185,232,114,28},DuplicatePreset,L"Duplicate…");
            button(ui,{306,232,93,28},RenamePreset,L"Rename…");
            if (m.choices().sets.size()>1) button(ui,{406,232,84,28},DeletePreset,L"Delete…");
            button(ui,{543,232,118,28},SavePreset,L"Save preset");
            hint(282,L"Each pointer keeps its sounds. Duplicate a preset to save another version.");
            section(314,L"Sound effects",208);
            for (int i=0;i<2;++i) {
                float y=i?469:350;
                label(int(y),i?L"Show / hide":L"Tap");
                Box b{371,y+9,31,26}; int id=i?PreviewSlide:PreviewTap; add(id,b);
                if (hot(id)) ui.box(b,6,0x25ffffff);
                ui.glyph(b,L"\uE768",14);
                int effect=i?sound.transition:sound.tap;
                auto title=effect==-2 && !sound.captions[i].empty()?sound.captions[i].c_str():soundTitle(effect);
                button(ui,{411,y+9,250,26},i?SoundPicker:TapPicker,title,true);
            }
            toggle(ui,Single,{172,395,502,72},sound.single);
            label(391,L"Sound on single taps",false); hint(430,L"When off, only quick repeated taps make a sound.");
            ui.line(185,467,661,467,0x17ffffff);
            label(514,L"Volume",false); slider(ui,Volume,{340,514,321,44},sound.volume,sliderInset(Volume));
            hint(571,L"Choose File imports a copy of a PCM WAV file, up to 15 seconds.");
            hint(593,L"Use the play buttons to preview. Edits are saved automatically.");
        } else if (m.page==Shortcuts) {
            section(74,L"App",180);
            section(297,L"Pointer style",290);
            const int y[]={110,146,198,252};
            const wchar_t *actions[]={L"Toggle pointer",L"Presentation mode",L"Push-to-poke mode",L"Quit Pointly"};
            for (int i=0;i<ActionCount;++i) {
                bool tall=i==Present || i==Hold;
                float top=i<Tiny?float(y[i]):333.f+29*(i-Tiny);
                float h=i==Toggle?36:i==Quit?38:tall?52:29;
                if (i<Tiny) {
                    ui.text({185,top,252,tall?27.f:h},actions[i],14);
                    if (tall) ui.text({185,top+24,278,20},i==Present?
                        L"Tap without activating other apps.":L"Hold to temporarily block clicks.",12,muted);
                } else {
                    ui.icon({182,top,36,h},i-Tiny,p.light,23);
                    ui.text({227,top,220,h},styles[i-Tiny],14);
                }
                if (i!=Quit && i!=ActionCount-1) ui.line(185,top+h,661,top+h,0x17ffffff);
                Box b{465,top+(h-24)/2,196,24};
                add(Record+i,b); add(Clear+i,{b.x+167,b.y,29,24});
                bool edit=m.record==i;
                auto text=edit?L"Press keys…":shortcutName(p.keys[i]);
                ui.box(b,11,i==m.flashKey?0xff275657:hot(Record+i)?0xff31445f:ink,
                       edit?mint:m.conflicts[i]?0xffff725e:0x18ffffff);
                ui.text({b.x+4,b.y,160,24},text.empty()?L"Set shortcut":text.c_str(),13,white,StringAlignmentCenter);
                ui.glyph({b.x+167,b.y,29,24},L"\uEA39",14,hot(Clear+i)?white:muted);
            }
            if (m.message.empty())
                ui.text({175,631,340,36},L"Click a shortcut to edit it. Red means in use.",12,muted);
            button(ui,{535,636,140,29},Restore,L"Restore Defaults");
        } else if (m.page==Updates) {
            const auto &u=m.updates;
            ui.box({171,86,504,208},13,card);
            ui.logo({188,102,56,56},m.logo.pixels.get());
            ui.text({256,104,270,25},L"Pointly " POINTLY_VERSION_W,17,white,StringAlignmentNear,true);
            ui.text({256,129,260,24},u.arm?L"Windows  /  ARM64":L"Windows  /  x64",13,muted);
            if (!u.busy) button(ui,{509,114,149,30},UpdateCheck,L"Check now");
            else ui.text({509,114,149,30},L"Working…",13,muted,StringAlignmentCenter);
            ui.line(187,171,659,171,0x25ffffff);
            auto latest=u.latest.empty()?L"Latest release":L"Latest release    "+u.latest;
            ui.text({188,183,270,25},latest.c_str(),14,white,StringAlignmentNear,true);
            ui.text({188,209,472,24},u.status.c_str(),13,u.failed?0xffffc180:mint);
            if (u.busy && u.progress>=0) {
                ui.box({188,259,403,5},2,0x35ffffff);
                if (u.progress) ui.box({188,259,4.03f*u.progress,5},2,mint);
                ui.text({596,247,62,28},(std::to_wstring(u.progress)+L"%").c_str(),13,mint,StringAlignmentFar);
            } else if (u.available && !u.busy) {
                if (u.ready) button(ui,{188,246,142,30},UpdateReveal,L"Show in folder");
                button(ui,{503,246,155,30},u.ready?UpdateOpen:UpdateDownload,u.ready?L"Open installer":L"Download Setup");
            } else {
                auto checked=u.checked.empty()?L"No successful checks yet":L"Last checked    "+u.checked;
                ui.text({188,246,472,30},checked.c_str(),12,muted);
            }
            section(310,L"Automatic updates",142);
            toggle(ui,AutoCheck,{172,346,502,70},u.check);
            label(345,L"Check for updates",false);
            hint(384,L"On launch and every six hours while Pointly is running.");
            ui.line(185,417,661,417,0x17ffffff);
            toggle(ui,AutoDownload,{172,418,502,70},u.download);
            label(416,L"Download new versions",false);
            hint(455,L"Save Setup to this PC after checking for updates.");
            ui.text({175,497,490,25},L"Setup opens only when you choose to install. Pointly then quits.",12,muted);
            section(538,L"Release source",78);
            ui.text({188,584,286,26},L"GitHub   /   u7mad   /   Pointly",14,white,StringAlignmentNear,true);
            ui.text({188,608,299,24},L"Stable releases with SHA-256 verification",12,muted);
            button(ui,{509,597,149,30},UpdateReleases,L"View releases  ↗");
        } else if (m.page==License) {
            section(79,L"License",90);
            label(115,L"Status"); ui.text({350,115,310,44},L"Free local edition",14,0xff35ce73,StringAlignmentFar);
            label(160,L"Activation",false);
            ui.text({350,160,310,44},L"No license key needed",14,muted,StringAlignmentFar);
            ui.text({175,215,480,28},L"Copy the app to another PC to use it there.",13,muted);
        } else {
            ui.box({171,86,504,95},11,card);
            ui.logo({190,107,53,53},m.logo.pixels.get());
            ui.text({259,101,260,31},L"Pointly",18,white,StringAlignmentNear,true);
            ui.text({259,132,340,26},L"Version " POINTLY_VERSION_W L"  ·  Windows",14,muted);
            ui.box({171,204,504,90},11,card);
            section(375,L"Developer",102);
            ui.text({185,419,462,24},L"Ahmad (a7mad)",15,white,StringAlignmentNear,true);
            ui.text({185,442,462,19},L"Made by A7MAD · @U7MADX",12,muted);
            button(ui,{185,472,149,27},GitHubProfile,L"GitHub @u7mad  ↗");
            button(ui,{342,472,129,27},XProfile,L"X @u7madx  ↗");
            label(204,L"Updates"); button(ui,{490,213,171,26},CheckVersion,L"Check local update…");
            label(249,L"Found a bug or have an idea?",false);
            button(ui,{490,258,171,26},Feedback,L"Copy app information");
            ui.text({175,310,491,22},L"Choose a downloaded Pointly .exe to compare versions without running it.",12,muted);
            ui.text({175,332,491,22},L"Paste the app information into your feedback to the developer.",12,muted);
        }
        if (!m.message.empty()) ui.text({173,664,502,25},m.message.c_str(),12,0xffffc180);
    }
    bool render(const Model &m) {
        count=0;
        return surface.paint(hwnd,x,y,pixels(width()),pixels(height(m)),[&](Graphics &g) {
            g.ScaleTransform(scale,scale);
            UI ui(g,m.image.pixels.get(),m.imageOptions());
            if (kind==Panel) panel(ui,m);
            else if (kind==TrayMenu) menu(ui,m);
            else settings(ui,m);
            if (focus>=0 && region(focus).w>0) ui.box(region(focus).inset(1),6,0,mint,1.5f);
        });
    }
};
}
