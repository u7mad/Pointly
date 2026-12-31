// Portable checks for the Windows preference and custom PCM paths.
// c++ -std=c++17 -O2 Tests.cpp -o pointly-tests && ./pointly-tests
#include "Presets.hpp"
#include "../Core/Sound.hpp"
#include "ImageSettings.hpp"
#include <cassert>
#include <cstdio>

using namespace desktop;
int main() {
    Preferences p;
    assert(p.valid());
    static_assert(sizeof(Preferences)==164, "Update the settings version when changing the saved layout");
    for (int i=0;i<ActionCount;++i) {
        assert(p.unique(i,p.keys[i]));
        assert(!p.unique((i+1)%ActionCount,p.keys[i]));
        assert(p.unique(i,{0,0}));
    }
    p.style=StyleCount; assert(!p.valid());
    p.style=ImageStyle; assert(p.valid() && ImageStyle==9);
    assert(p.keys[CustomImage].mods==3 && p.keys[CustomImage].vk=='0'); p.style=2;
    p.size=101; assert(!p.valid()); p.size=75;
    p.transition=5; assert(!p.valid()); p.transition=-2;
    p.tap=-2; assert(p.valid());
    p.keys[Hold]={3,0}; assert(p.valid());
    p.keys[Hold]={16,0}; assert(!p.valid());

    Preferences old;
    old.revision=1; old.keys[Toggle]={3,'8'};
    old.tap=-2; old.transition=-2; old.volume=67;
    assert(!migratePreferences(old,115));
    assert(migratePreferences(old,116) && old.valid());
    assert(old.keys[Toggle].vk=='8' && !old.keys[Sword].vk && old.keys[Wand].vk=='9');
    assert(migratePreferences(old,sizeof(old)));
    Preferences prior;
    prior.style=MagicStyle; prior.revision=2;
    prior.keys[Wand]={3,'0'};
    prior.keys[Robot]={0,0};
    assert(!migratePreferences(prior,155));
    assert(migratePreferences(prior,156) && prior.valid() && prior.style==MagicStyle);
    assert(prior.keys[Wand].vk=='0' && !prior.keys[Robot].vk && !prior.keys[CustomImage].vk);
    prior.revision=2; prior.style=ImageStyle;
    assert(!migratePreferences(prior,156));
    prior.revision=2; prior.style=SwordStyle; prior.keys[Wand]={3,'9'};
    assert(migratePreferences(prior,156) && prior.keys[CustomImage].vk=='0');
    Presets oldProfiles, upgraded;
    const auto &image=oldProfiles.styles[ImageStyle].active();
    assert(image.tap==-1 && image.transition==-1 && image.single);
    // Recreate the 1.1.x format with only the nine entries it could store.
    auto older=[](const Presets &profiles,uint16_t version){
        auto bytes=profiles.encode();
        const auto &entry=profiles.styles[ImageStyle].active();
        assert(profiles.styles[ImageStyle].sets.size()==1);
        bytes.resize(bytes.size()-(2+4+5+entry.name.size()));
        bytes[0]=version;
        bytes[1]=ImageStyle;
        return bytes;
    };
    static_assert(MagicTap==12);
    auto &wand=oldProfiles.styles[MagicStyle];
    assert(wand.active().tap==MagicTap && wand.active().transition==-1);
    wand.active().transition=7;
    wand.active().volume=31;
    assert(wand.duplicate(L"Second wand"));
    assert(wand.duplicate(L"Custom"));
    wand.active().transition=-2;
    wand.active().files[1]=L"special.wav";
    oldProfiles.styles[0].active().tap=MagicTap;
    auto legacy=older(oldProfiles,2);
    Presets current;
    assert(current.decode(legacy) && current.encode()==oldProfiles.encode());
    // Deprecated sound IDs are mapped to Off only for earlier profile
    // formats. Preserve filenames, selected copies, custom taps and volume.
    for (int format:{3,4}) {
        Presets tables;
        auto &list=tables.styles[ImageStyle];
        list.active().volume=34;
        assert(list.duplicate(L"Personal"));
        list.active().tap=-2;
        list.active().files[0]=L"@sample.wav";
        list.active().captions[0]=L"Tone ♪.wav";
        auto old=tables.encode();
        old[0]=format;
        size_t first=4+9*(2+4+5+7);
        old[first]=(format==3?13:14)+2;
        old[4]=15;
        tables.styles[0].active().tap=-1;
        assert(upgraded.decode(old) && upgraded.encode()==tables.encode());
        old[0]=Presets::format;
        assert(!upgraded.decode(old));
    }
    auto oldData=older(oldProfiles,1);
    assert(upgraded.decode(oldData));
    auto &saved=upgraded.styles[MagicStyle];
    assert(saved.selected==2 && saved.sets[0].transition==-1);
    assert(saved.sets[0].volume==31 && saved.sets[0].tap==MagicTap);
    assert(saved.sets[1].transition==7 && saved.active().files[1]==L"special.wav");
    assert(upgraded.styles[0].active().transition==7);
    saved.sets[0].transition=7; // a deliberate choice on the new version
    Presets reloaded;
    assert(reloaded.decode(upgraded.encode()) && reloaded.encode()==oldProfiles.encode());
    for (int change=0;change<5;++change) {
        Presets custom=oldProfiles;
        auto &entry=custom.styles[MagicStyle].sets.front();
        if (change==0) entry.name=L"Named";
        if (change==1) entry.tap=3;
        if (change==2) entry.transition=8;
        if (change==3) { entry.transition=-2; entry.files[1]=L"file.wav"; }
        if (change==4) { entry.tap=-2; entry.files[0]=L"tap.wav"; }
        auto storage=older(custom,1);
        assert(reloaded.decode(storage) && reloaded.encode()==custom.encode());
    }

    Presets table;
    table.migrate(old,L"tap.wav",L"slide.wav");
    assert(table.styles[ImageStyle].active().tap==-1);
    assert(table.styles[ImageStyle].active().volume==67);
    assert(table.styles[ImageStyle].active().single && table.styles[ImageStyle].active().transition==-1);
    assert(table.styles[MagicStyle].active().tap==12);
    assert(table.styles[MagicStyle].active().volume==67);
    assert(table.styles[MagicStyle].active().transition==-1);
    assert(table.styles[MagicStyle].active().files[1].empty());
    assert(table.styles[MagicStyle].active().files[0].empty());
    assert(table.styles[1].active().files[1]==L"slide.wav");
    auto &library=table.styles[0];
    assert(!library.remove() && !library.duplicate(L""));
    assert(library.duplicate(L"Custom sound ♫"));
    assert(library.active().files[0]==L"tap.wav");
    library.active().files[0]=L"other.wav"; library.active().single=0;
    library.active().volume=18; library.active().captions[0]=L"Knock.wav";
    assert(library.sets[0].files[0]==L"tap.wav" && table.styles[1].active().volume==67);
    assert(table.uses(L"other.wav"));
    auto encoded=table.encode();
    Presets loaded;
    assert(loaded.decode(encoded) && loaded.encode()==encoded);
    auto &copy=loaded.styles[0];
    assert(copy.selected==1 && copy.active().name==L"Custom sound ♫");
    assert(copy.active().captions[0]==L"Knock.wav" && !copy.active().single);
    for (size_t i=0; i<encoded.size(); ++i)
        assert(!loaded.decode({encoded.begin(),encoded.begin()+i}));
    for (size_t index : {0,1,2,3,4,5,6,7,8,9}) {
        auto broken=encoded;
        broken[index]=index==9?0:65535;
        assert(!loaded.decode(broken));
    }
    assert(loaded.encode()==encoded && copy.remove() && !copy.remove());
    assert(!loaded.uses(L"other.wav") && table.uses(L"other.wav"));
    copy.active().tap=6; assert(loaded.encode().empty());
    copy.active().tap=12; assert(!loaded.encode().empty());
    for (int id:{13,14,15}) { copy.active().tap=id; assert(loaded.encode().empty()); }
    ClickState buttons;
    assert(buttons.update(0,true,100));
    assert(!buttons.update(0,true,200));
    assert(!buttons.update(0,false,201));
    assert(buttons.update(0,true,209));
    assert(!buttons.update(0,false,210));
    assert(!buttons.update(0,true,214));
    assert(!buttons.update(0,false,218));
    assert(buttons.update(1,true,219));
    assert(buttons.update(0,true,252));
    assert(buttons.update(2,true,0xfffffff0));
    assert(!buttons.update(2,false,0xffffffff));
    assert(!buttons.update(2,true,4));
    assert(!buttons.update(2,false,10));
    assert(buttons.update(2,true,60));

    for (int sound=0;sound<=MagicTap;++sound) {
        const auto wave=pointly::sound(sound,.8);
        assert(!wave.empty() && pcmAtVolume(wave,100)==wave);
        if (sound==MagicTap) {
            assert(readLE(&wave[22],2)==1 && readLE(&wave[24],4)==44100);
            assert(readLE(&wave[32],2)==2 && readLE(&wave[34],2)==16);
            assert(readLE(&wave[40],4)==wave.size()-44);
            // The trimmed 1.1.3 clip is 2.400 s. Actual playback relies
            // on WinMM to know when the sound has finished.
            assert((wave.size()-44)/2==105840);
            // Both edge windows should contain sound while the actual
            // endpoints should be zero to avoid a click.
            auto nonzero=[](auto byte){return byte!=0;};
            constexpr int edgeBytes=2*44100/20; // first and last 50 ms
            assert(std::any_of(wave.begin()+44,wave.begin()+44+edgeBytes,nonzero));
            assert(std::any_of(wave.end()-edgeBytes,wave.end(),nonzero));
            assert(!readLE(&wave[44],2) && !readLE(&wave[wave.size()-2],2));
        }
        auto muted=pcmAtVolume(wave,0);
        for (size_t i=44;i<muted.size();++i) assert(!muted[i]);
        auto half=pcmAtVolume(wave,50);
        for (size_t i=44;i<wave.size();i+=2) {
            int input=int16_t(readLE(&wave[i],2));
            int output=int16_t(readLE(&half[i],2));
            assert(output==input/2);
        }
        Wave malformed=wave;
        malformed[40]=malformed[41]=malformed[42]=malformed[43]=0xff;
        assert(pcmAtVolume(malformed,40).empty());
        malformed=wave; malformed[20]=3;
        assert(pcmAtVolume(malformed,40).empty());
        malformed=wave; malformed[34]=24;
        assert(pcmAtVolume(malformed,40).empty());
        malformed=wave; malformed.pop_back();
        assert(pcmAtVolume(malformed,40).empty());
    }
    const Wave eightBit={
        'R','I','F','F',40,0,0,0,'W','A','V','E',
        'f','m','t',' ',16,0,0,0,1,0,1,0,0x40,0x1f,0,0,0x40,0x1f,0,0,1,0,8,0,
        'd','a','t','a',4,0,0,0,0,64,128,255};
    auto half=pcmAtVolume(eightBit,50);
    assert(half.size()==48 && half[44]==64 && half[45]==96 && half[46]==128 && half[47]==191);
    assert(pcmAtVolume({},50).empty());
    ImageSettings png;
    assert(png.valid() && png.size==104 && png.press && png.ring && !png.mirror);
    png.anchor(1.2,-.4);
    assert(png.hotX==10000 && png.hotY==0);
    png.size=320; png.opacity=20; png.rotation=-180; png.mirror=1;
    auto config=png.options(160,80); assert(png.valid());
    auto pose=pointly::imagePose(config,42,57,config.size,.5);
    assert(pose.x==42 && pose.y==57 && pose.w==320 && pose.h==160 && pose.mirror);
    assert(pose.hotX==1 && pose.hotY==0 && std::abs(pose.opacity-.1)<1e-9);
    png.size=23; assert(!png.valid()); png.size=24; assert(png.valid());
    png.opacity=19; assert(!png.valid()); png.opacity=100;
    png.rotation=181; assert(!png.valid()); png.rotation=180;
    png.press=2; assert(!png.valid());
    // Header validation runs before allocating any decoder surfaces.
    PngBytes header={137,80,78,71,13,10,26,10,0,0,0,13,'I','H','D','R',0,0,0,1,0,0,0,1};
    header.resize(33);
    header.insert(header.end(),{0,0,0,1,'I','D','A','T',0,0,0,0,0,0,0,0,0,'I','E','N','D',0,0,0,0});
    int w=0,h=0;
    assert(pngDimensions(header,w,h) && w==1 && h==1);
    for (size_t i=0;i<header.size();++i)
        assert(!pngDimensions({header.begin(),header.begin()+i},w,h));
    auto corrupt=header; corrupt[0]=0; assert(!pngDimensions(corrupt,w,h));
    corrupt=header; corrupt[33]=255; assert(!pngDimensions(corrupt,w,h));
    header[19]=0; assert(!pngDimensions(header,w,h));
    header[18]=32; assert(pngDimensions(header,w,h) && w==8192);
    header[19]=1; assert(!pngDimensions(header,w,h));
    header[19]=0; header[22]=32; header[23]=0; assert(!pngDimensions(header,w,h));
    std::puts("Passed migration, shortcuts, presets, click filtering, 13 sounds, PCM, PNG geometry and limits.");
}
