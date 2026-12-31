import AppKit
import AVFoundation
import ImageIO

@main
struct MacSmoke {
    static func main() throws {
        let state=Preferences()
        let saved=try JSONEncoder().encode(state)
        let decoded=try JSONDecoder().decode(Preferences.self,from:saved)
        precondition(decoded==state && state.shortcuts.count==14)
        let labels=Set(Command.allCases.map{$0.standard.label})
        precondition(labels.count==14 && labels.contains("⌃⌥0") && labels.contains("⌃⌥P") && labels.contains("⌃⌥"))
        try profiles(state,saved)
        var clicks=ClickGate()
        precondition(clicks.take(timestamp:10,button:0))
        precondition(!clicks.take(timestamp:10,button:0))
        precondition(!clicks.take(timestamp:10.003,button:0))
        precondition(clicks.take(timestamp:10.1,button:0))
        precondition(clicks.take(timestamp:10.11,button:1))
        precondition(!clicks.take(timestamp:10.1,button:0))
        let pointer=PointCreate()!
        defer {PointFree(pointer)}
        let wh=CGSize(width:920,height:800)
        let location=CGPoint(x:250,y:180)
        let context=CGContext(data:nil,width:920,height:800,bitsPerComponent:8,bytesPerRow:920*4,
                              space:CGColorSpaceCreateDeviceRGB(),bitmapInfo:CGImageAlphaInfo.premultipliedLast.rawValue)!
        context.translateBy(x:0,y:800)
        context.scaleBy(x:1,y:-1)
        PointShow(pointer,true,0)
        _=PointStep(pointer,0.4,location,wh,false)
        precondition(PointActive(pointer))
        precondition(!PointStep(pointer,0.5,location,wh,false))
        var areas=Set<Int>()
        for i in 0..<10 {
            PointOptions(pointer,Int32(i),0.5,true,false,true)
            context.clear(CGRect(origin:.zero,size:wh))
            PointDraw(pointer,context,.zero)
            let data=context.data!.assumingMemoryBound(to:UInt8.self)
            var area=0
            var feather=0
            for y in 0..<800 { for x in 0..<920 {
                let alpha=data[4*(y*920+x)+3]
                if alpha==255 {area += 1}
                if alpha>0 && alpha<255 {feather += 1}
            }}
            if i==Command.pngIndex {precondition(area>150 && feather>30)}
            else {precondition(area>700 && feather>200)}
            areas.insert(area)
        }
        precondition(areas.count==10)
        PointOptions(pointer,8,0.5,true,false,true)
        let target=CGPoint(x:714,y:629)
        precondition(!PointBounds(pointer).contains(target))
        PointClickAt(pointer,0.55,target)
        _=PointStep(pointer,0.64,location,wh,false)
        precondition(PointBounds(pointer).contains(target))
        PointResetDisplay(pointer)
        precondition(!PointBounds(pointer).contains(target))
        PointShow(pointer,false,1)
        _=PointStep(pointer,1.15,location,wh,false)
        precondition(!PointActive(pointer))
        for i in 0...12 {
            let bytes=PointSoundCreate(Int32(i))!
            let player=try AVAudioPlayer(data:bytes as Data)
            precondition(player.duration>0.05 && player.duration<(i==12 ? 2.41:0.5))
        }
        try png()
        print("macOS: settings, shortcut labels, native Quartz rendering, idle, transitions and audio decoding passed.")
    }
    static func wandMigration() throws {
        var p=Preferences()
        p.style=Command.wandIndex
        precondition(p.profile.tap==12 && p.profile.transition == -1)
        p.profile.transition=7
        p.profile.volume=0.3
        p.duplicate(name:"Night")
        let copy=p.profile
        p.duplicate(name:"Personal")
        p.profile.tap = -2
        p.profile.tapFile="Mine.wav"
        let current=p.profile
        var prior=try JSONSerialization.jsonObject(with:JSONEncoder().encode(p)) as! [String:Any]
        prior["soundRevision"]=nil
        var migrated=try JSONDecoder().decode(Preferences.self,from:JSONSerialization.data(withJSONObject:prior))
        precondition(migrated.profile==current && migrated.profiles[1]==copy)
        migrated.profileIndex=0
        precondition(migrated.profile.tap==12 && migrated.profile.transition == -1 && migrated.profile.volume==0.3)
        precondition(migrated.sounds[0].entries[0].transition==7)
        migrated.profile.transition=7
        let again=try JSONDecoder().decode(Preferences.self,from:JSONEncoder().encode(migrated))
        precondition(again.profile.transition==7)
        print("Wand: silent transitions, retained custom profiles and one-time migration passed.")
    }
    static func png() throws {
        var settings=Preferences()
        settings.style=Command.pngIndex
        precondition(Command.png.name=="Custom PNG" && Command.png.standard.label=="⌃⌥0")
        precondition(settings.profile.tap == -1 && settings.profile.transition == -1)
        precondition(settings.png.size==104 && settings.png.press && settings.png.ring)
        settings.profile.tap=13
        settings.duplicate(name:"Quiet")
        settings.profile.tap=14
        settings.duplicate(name:"Own sound")
        settings.profile.tap = -2
        settings.profile.tapFile="Own.wav"
        var prior=try JSONSerialization.jsonObject(with:JSONEncoder().encode(settings)) as! [String:Any]
        prior["png"]=nil
        prior["soundRevision"]=3
        var restored=try JSONDecoder().decode(Preferences.self,from:JSONSerialization.data(withJSONObject:prior))
        precondition(restored.profile==settings.profile && restored.png==PNGSettings())
        precondition(restored.profiles[0].tap == -1 && restored.profiles[1].tap == -1)
        restored.png=PNGSettings(name:"Art.png",size:143,opacity:0.64,rotation:42,hotX:0.12,hotY:0.76,
                                 mirror:true,press:false,ring:false)
        let loaded=try JSONDecoder().decode(Preferences.self,from:JSONEncoder().encode(restored))
        precondition(loaded==restored)
        var bad=PNGSettings(size:2000,opacity:0,rotation:300,hotX:2,hotY:-1)
        bad.sanitize()
        precondition(bad.size==320 && bad.opacity==0.2 && bad.rotation==180 && bad.hotX==1 && bad.hotY==0)

        let fm=FileManager.default
        let work=fm.temporaryDirectory.appendingPathComponent(UUID().uuidString)
        try fm.createDirectory(at:work,withIntermediateDirectories:true)
        defer {try? fm.removeItem(at:work)}
        let source=work.appendingPathComponent("Original.png")
        let library=work.appendingPathComponent("Library",isDirectory:true)
        func write(_ w:Int,_ h:Int,blank:Bool=false) {
            let context=CGContext(data:nil,width:w,height:h,bitsPerComponent:8,bytesPerRow:4*w,
                                  space:CGColorSpaceCreateDeviceRGB(),bitmapInfo:CGImageAlphaInfo.premultipliedLast.rawValue)!
            if !blank {
                context.setFillColor(red:1,green:0,blue:0,alpha:1)
                context.fill(CGRect(x:0,y:h/2,width:w,height:h/2))
                context.setFillColor(red:0,green:0,blue:1,alpha:1)
                context.fill(CGRect(x:0,y:0,width:w,height:h/2))
            }
            let dst=CGImageDestinationCreateWithURL(source as CFURL,"public.png" as CFString,1,nil)!
            CGImageDestinationAddImage(dst,context.makeImage()!,nil)
            precondition(CGImageDestinationFinalize(dst))
        }
        write(2048,1024)
        let first=try PNGStore.store(source,under:library)
        precondition(first.width==1024 && first.height==512)
        try fm.removeItem(at:source)
        let stored=try PNGStore.load(under:library)
        precondition(stored.width==1024)
        func reject(_ failure:PNGStore.Failure) throws {
            do {_=try PNGStore.store(source,under:library);preconditionFailure()}
            catch let error as PNGStore.Failure {precondition(error==failure)}
        }
        try Data("invalid".utf8).write(to:source)
        try reject(.invalid)
        write(8193,2)
        try reject(.tooLarge)
        write(64,32,blank:true)
        try reject(.blank)
        let intact=try PNGStore.load(under:library)
        precondition(intact.width==first.width)
        write(64,32)
        let image=try PNGStore.store(source,under:library)
        precondition(image.width==64 && image.height==32)
        try PNGStore.remove(under:library)
        precondition(fm.fileExists(atPath:source.path) && (try? PNGStore.load(under:library))==nil)

        for angle in [-180.0,-64,0,90,145] {
            for mirror in [true,false] {
                var png=loaded.png
                png.rotation=angle
                png.mirror=mirror
                let layout=PNGLayout(image:image,bounds:CGSize(width:230,height:156),settings:png)
                let point=layout.source(layout.display(x:png.hotX,y:png.hotY))
                precondition(abs(point.x-png.hotX)<0.00001 && abs(point.y-png.hotY)<0.00001)
            }
        }
        let p=PointCreate()!
        defer {PointFree(p);PointSetImageIcon(nil)}
        PointSetImageIcon(image)
        PointOptions(p,9,0.5,false,false,false)
        PointSetImage(p,image,120,0,0,0.75,0,false,true,true)
        PointShow(p,true,0)
        let size=CGSize(width:200,height:200)
        _=PointStep(p,0.4,CGPoint(x:40,y:40),size,false)
        let ctx=CGContext(data:nil,width:200,height:200,bitsPerComponent:8,bytesPerRow:800,
                          space:CGColorSpaceCreateDeviceRGB(),bitmapInfo:CGImageAlphaInfo.premultipliedLast.rawValue)!
        ctx.translateBy(x:0,y:200)
        ctx.scaleBy(x:1,y:-1)
        PointDraw(p,ctx,.zero)
        let rgba=ctx.data!.assumingMemoryBound(to:UInt8.self)
        func pixel(_ x:Int,_ y:Int,_ channel:Int) -> UInt8 {rgba[(200*y+x)*4+channel]}
        precondition(pixel(60,50,0)>180 && pixel(60,90,2)>180 && pixel(30,30,3)==0)
        precondition((189...193).contains(pixel(60,50,3)))
        PointIcon(ctx,9,false,CGPoint(x:100,y:150),60)
        precondition(pixel(100,145,0)>245 && pixel(100,155,2)>245)
        print("PNG: settings, silent migration, local copy, validation, replace, remove, hotspot, opacity and icons passed.")
    }
    static func profiles(_ state:Preferences,_ saved:Data) throws {
        try wandMigration()
        var oldProfile=state
        oldProfile.style=Command.wandIndex
        oldProfile.duplicate(name:"Quiet")
        oldProfile.profile.volume=0.15
        oldProfile.shortcuts[2]=nil
        var prior=try JSONSerialization.jsonObject(with:JSONEncoder().encode(oldProfile)) as! [String:Any]
        prior["sounds"]=Array((prior["sounds"] as! [Any]).prefix(9))
        prior["shortcuts"]=Array((prior["shortcuts"] as! [Any]).prefix(13))
        var next=try JSONDecoder().decode(Preferences.self,from:JSONSerialization.data(withJSONObject:prior))
        precondition(next==oldProfile)
        next.style=Command.pngIndex
        precondition(next.profile.tap == -1 && next.profile.transition == -1 && next.profile.singles)
        var legacy=try JSONSerialization.jsonObject(with:saved) as! [String:Any]
        legacy["sounds"]=nil
        var bindings=legacy["shortcuts"] as! [Any]
        bindings[2]=NSNull()
        bindings[6]=bindings[11]
        legacy["shortcuts"]=Array(bindings.prefix(8))
        legacy.merge(["tap":-2,"transition":8,"singles":false,"volume":0.75,"tapFile":"old.wav","transitionFile":""]) { _, new in new }
        var p=try JSONDecoder().decode(Preferences.self,from:JSONSerialization.data(withJSONObject:legacy))
        precondition(p.style==0 && p.sounds.count==10 && p.shortcuts.count==14 && p.shortcuts[2]==nil && p.shortcuts[11]==nil)
        precondition(p.shortcuts[6]==state.shortcuts[11] && p.shortcuts[12]==state.shortcuts[12])
        let old=p.profile
        precondition(old.tapFile=="old.wav" && !old.singles && old.volume==0.75 && old.transition==8)
        let fm=FileManager.default,bank=SoundBank()
        let temp=fm.temporaryDirectory.appendingPathComponent(UUID().uuidString)
        try fm.createDirectory(at:temp,withIntermediateDirectories:true)
        defer { try? fm.removeItem(at:temp) }
        let origin=temp.appendingPathComponent("Tap.wav")
        let bytes=PointSoundCreate(2)! as Data
        try bytes.write(to:origin)
        let copied=try bank.importedFile(origin,under:temp)
        try fm.removeItem(at:origin)
        let imported=try Data(contentsOf:URL(fileURLWithPath:copied))
        precondition(bytes==imported && copied != origin.path)
        p.duplicate(name:"Test")
        p.profile.tapFile=copied
        p.profile.volume=0.25
        p.style=8
        precondition(p.profile.tap==12 && p.profile.singles && p.profile.tapFile.isEmpty && p.profile.transition == -1)
        p.style=1
        precondition(p.profile==old)
        p.style=0
        var loaded=try JSONDecoder().decode(Preferences.self,from:JSONEncoder().encode(p))
        precondition(loaded==p && loaded.profile.name=="Test" && loaded.profile.tapFile==copied && loaded.profile.volume==0.25)
        // Two silent, long custom samples exercise the real player without
        // changing system volume or making noise in the test environment.
        var silent=PointSoundCreate(12)! as Data
        silent.resetBytes(in:44..<silent.count)
        var wand=Preferences()
        wand.style=Command.wandIndex
        let magic=SoundBank()
        magic.prepare { id in id==12 ? silent as CFData : PointSoundCreate(id) }
        precondition(!magic.play(wand,tap:false,now:0))
        precondition(magic.play(wand,tap:true,now:0.1))
        let ringing=magic.active!
        precondition(ringing.isPlaying && abs(ringing.duration-2.4)<0.001)
        precondition(!magic.play(wand,tap:true,now:0.2))
        precondition(!magic.play(wand,tap:true,preview:true,now:0.3))
        precondition(!magic.play(wand,tap:false,hide:true,now:0.4))
        precondition(magic.active===ringing && ringing.isPlaying)
        Thread.sleep(forTimeInterval:1.5)
        precondition(ringing.isPlaying && !magic.play(wand,tap:true,now:1.7))
        Thread.sleep(forTimeInterval:ringing.duration-1.5+0.2)
        precondition(!ringing.isPlaying && magic.play(wand,tap:true,now:2.75))
        magic.reset()
        try silent.write(to:origin)
        var test=loaded
        test.profile.tapFile=try bank.importedFile(origin,under:temp)
        test.profile.transitionFile=try bank.importedFile(origin,under:temp)
        test.profile.transition = -2
        precondition(!bank.play(test,tap:true,now:1.0))
        precondition(bank.play(test,tap:true,now:1.13))
        precondition(!bank.play(test,tap:true,now:1.14))
        let first=bank.active!
        precondition(bank.play(test,tap:false,now:1.15))
        precondition(first !== bank.active && !first.isPlaying)
        let second=bank.active!
        test.profile.singles=true
        precondition(bank.play(test,tap:true,now:1.32))
        precondition(bank.active===first && !second.isPlaying)
        precondition(!bank.play(test,tap:true,now:1.33))
        precondition(bank.play(test,tap:true,now:1.46))
        bank.reset()
        precondition(!first.isPlaying && !second.isPlaying && bank.active==nil)
        print("Audio: single output, fast retrigger, transition interrupts, duplicate suppression and reset passed.")
        loaded.deleteCurrent()
        loaded.deleteCurrent()
        precondition(loaded.profile==old && loaded.profiles.count==1)
        print("Profiles: per-style persistence, legacy settings, conflicts, local sound imports, duplicate and delete passed.")
    }
}
