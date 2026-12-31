import AppKit
import AVFoundation
import UniformTypeIdentifiers

struct SoundProfile: Codable, Equatable {
    var name = "Default"
    var tap=5, transition=7, singles=true, volume=0.4
    var tapFile="", transitionFile=""
    static let magicID=12
    static let effects = [0:"Soft",1:"Tick",2:"Glass",3:"Pop",4:"Slap",5:"Impact",
                          6:"Ratchet",7:"Swoosh",8:"Whistle",magicID:"Magic"]
    static let tapIDs = [0,1,2,3,4,5,magicID]
    static let transitionIDs = [6,7,8]
    mutating func sanitize() {
        if !Self.tapIDs.contains(tap) && tap != -1 && tap != -2 {tap = -1}
        if !Self.transitionIDs.contains(transition) && transition != -1 && transition != -2 {transition=7}
        volume=min(1,max(0,volume))
    }
}
struct StyleSounds: Codable, Equatable {
    var entries: [SoundProfile]
    var selected = 0
    init(style: Int,original:SoundProfile = SoundProfile()) {
        var preset=original
        if style == Command.wandIndex || style == Command.pngIndex {
            preset.tap = style == Command.pngIndex ? -1 : SoundProfile.magicID
            preset.tapFile=""
            preset.transition = -1
            preset.transitionFile=""
            preset.singles=true
        }
        entries=[preset]
    }
    mutating func sanitize() {
        if entries.isEmpty {entries=[SoundProfile()]}
        selected=min(entries.count-1,max(0,selected))
        for i in entries.indices {entries[i].sanitize()}
    }
}
struct Preferences: Codable, Equatable {
    var style=0, size=0.5
    var stick=true, flashes=true, light=false, floating=true
    var shortcuts = Command.allCases.map { Optional($0.standard) }
    private var soundRevision = 4
    var png = PNGSettings()
    var sounds = Command.styles.indices.map {StyleSounds(style:$0)}

    var profileIndex: Int {
        get {sounds[style].selected}
        set {if sounds[style].entries.indices.contains(newValue) {sounds[style].selected=newValue}}
    }
    var profile: SoundProfile {
        get {sounds[style].entries[profileIndex]}
        set {let i=profileIndex; sounds[style].entries[i]=newValue}
    }
    var profiles:[SoundProfile] {sounds[style].entries}
    mutating func duplicate(name:String) {
        let original=profile
        sounds[style].entries.append(original)
        profileIndex=profiles.count-1
        profile.name=name
    }
    mutating func deleteCurrent() {
        guard profiles.count>1 else {return}
        let index=profileIndex
        sounds[style].entries.remove(at:index)
        profileIndex=min(index,profiles.count-1)
    }
    init() {}
    // Keep the old shortcut slots, including intentionally cleared ones.
    // New styles get their own defaults unless a saved binding conflicts.
    private struct Legacy: Decodable {
        var tap:Int,transition:Int,singles:Bool,volume:Double,tapFile:String,transitionFile:String
    }
    init(from decoder:Decoder) throws {
        let fields=try decoder.container(keyedBy:CodingKeys.self)
        let count=Command.styles.count
        style=min(count-1,max(0,try fields.decode(Int.self,forKey:.style)))
        size=min(1,max(0,try fields.decode(Double.self,forKey:.size)))
        stick=try fields.decode(Bool.self,forKey:.stick)
        flashes=try fields.decode(Bool.self,forKey:.flashes)
        light=try fields.decode(Bool.self,forKey:.light)
        floating=try fields.decode(Bool.self,forKey:.floating)
        png=(try? fields.decode(PNGSettings.self,forKey:.png)) ?? PNGSettings()
        png.sanitize()
        let saved=try fields.decode([BindingKey?].self,forKey:.shortcuts)
        for i in shortcuts.indices {
            if i<saved.count {shortcuts[i]=saved[i]}
            else if saved.contains(shortcuts[i]) {shortcuts[i]=nil}
        }
        if let entries=try fields.decodeIfPresent([StyleSounds].self,forKey:.sounds) {
            for i in sounds.indices where i<entries.count && !entries[i].entries.isEmpty {
                sounds[i]=entries[i]
                sounds[i].sanitize()
            }
            // The stock wand in 1.1.0 inherited Swoosh. Migrate only its
            // untouched sound pair. Keep named and imported profiles intact.
            let revision=try fields.decodeIfPresent(Int.self,forKey:.soundRevision) ?? 1
            let i=Command.wandIndex, first=sounds[i].entries[0]
            if revision<2 && first.name=="Default" && first.tap==SoundProfile.magicID && first.transition==7
                && first.tapFile.isEmpty && first.transitionFile.isEmpty {
                sounds[i].entries[0].transition = -1
            }
        } else if let old=try? Legacy(from:decoder) {
            var original=SoundProfile(tap:old.tap,transition:old.transition,singles:old.singles,
                                      volume:old.volume,tapFile:old.tapFile,transitionFile:old.transitionFile)
            original.sanitize()
            sounds=Command.styles.indices.map {StyleSounds(style:$0,original:original)}
        }
    }
    static func load() -> Self {
        guard let data=UserDefaults.standard.data(forKey:"preferences"),
              let prefs=try? JSONDecoder().decode(Self.self,from:data) else {return Self()}
        return prefs
    }
}

final class SoundBank {
    private var players=[Int:AVAudioPlayer]()
    private(set) var active:AVAudioPlayer?
    private var loaded:[String:AVAudioPlayer]=[:]
    private var lastTap = -10.0
    private var lastPlayback = -10.0
    func prepare(sample:(Int32)->CFData? = PointSoundCreate) {
        for id in 0...SoundProfile.magicID {
            if let bytes=sample(Int32(id)),
               let player=try? AVAudioPlayer(data:bytes as Data) {players[id]=player}
        }
    }
    func reset() {
        active?.stop()
        active=nil
        lastTap = -10
        lastPlayback = -10
    }
    private func player(file:String) throws -> AVAudioPlayer {
        if let cached=loaded[file] {return cached}
        let player=try AVAudioPlayer(contentsOf:URL(fileURLWithPath:file))
        guard player.duration>0 else {throw CocoaError(.fileReadCorruptFile)}
        if loaded.count>=6 {loaded.removeAll()}
        loaded[file]=player
        return player
    }
    func importedFile(_ url:URL,under directory:URL?=nil) throws -> String {
        let fileManager=FileManager.default
        let library=try directory ?? fileManager.url(for:.applicationSupportDirectory,in:.userDomainMask,
                                                        appropriateFor:nil,create:true)
            .appendingPathComponent("Pointly/Sounds",isDirectory:true)
        let local=library.appendingPathComponent(UUID().uuidString,isDirectory:true)
        let file=local.appendingPathComponent(url.lastPathComponent)
        try fileManager.createDirectory(at:local,withIntermediateDirectories:true)
        do {
            try fileManager.copyItem(at:url,to:file)
            _=try player(file:file.path)
            return file.path
        } catch {
            try? fileManager.removeItem(at:local)
            throw error
        }
    }
    /// Let the chime finish on fast repeated taps.
    /// A style change or a change to the active profile still stops playback.
    @discardableResult
    func play(_ p:Preferences,tap:Bool,hide:Bool=false,preview:Bool=false,
              now:Double=CACurrentMediaTime()) -> Bool {
        let profile=p.profile
        if !tap {lastTap = -10}
        if tap && !preview {
            let repeated=now-lastTap<0.36
            lastTap=now
            if !profile.singles && !repeated {return false}
            if now-lastPlayback<0.060 {return false}
        }
        let id=tap ? profile.tap:profile.transition
        guard id != -1,profile.volume>0 else {return false}
        let player:AVAudioPlayer?
        if id == -2 {
            player=try? self.player(file:tap ? profile.tapFile:profile.transitionFile)
        } else {player=players[id + (hide ? 3:0)]}
        guard let player else {return false}
        if id==SoundProfile.magicID && active===player && player.isPlaying {return false}
        active?.stop()
        player.currentTime=0
        player.volume=Float(profile.volume)
        guard player.play() else {active=nil;return false}
        active=player
        if tap {lastPlayback=now}
        return true
    }
}

extension State {
    func chooseSound(tap: Bool) {
        let dialog=NSOpenPanel()
        dialog.allowedContentTypes=[.audio]
        dialog.allowsMultipleSelection=false
        dialog.prompt="Use Sound"
        let style=p.style, index=p.profileIndex
        guard dialog.runModal() == .OK, let url=dialog.url else {return}
        do {
            var preset=p.sounds[style].entries[index]
            let path=try sound.importedFile(url)
            if tap { preset.tapFile=path; preset.tap = -2 }
            else {preset.transitionFile=path; preset.transition = -2}
            p.sounds[style].entries[index]=preset
            if p.style==style && p.profileIndex==index {sound.play(p,tap:tap,preview:true)}
        } catch {report("Couldn’t load the sound",error.localizedDescription)}
    }
    func saveProfile(copy: Bool) {
        let alert=NSAlert()
        let style=p.style, index=p.profileIndex
        alert.messageText=copy ? "Duplicate sound profile" : "Rename sound profile"
        alert.informativeText=copy ? "The copy starts with the same sounds. Changes to it leave the original intact." :
            "Give the current sound settings for \(Command.styles[style].name) a name."
        let name=NSTextField(frame:NSRect(x:0,y:0,width:288,height:24))
        name.stringValue=p.profile.name
        if copy {
            let base=String(p.profile.name.prefix(29))+" copy"
            var candidate=base,n=2
            while p.profiles.contains(where:{$0.name==candidate}) {candidate=base+" \(n)";n+=1}
            name.stringValue=candidate
        }
        alert.accessoryView=name
        alert.window.initialFirstResponder=name
        alert.addButton(withTitle:"Save")
        alert.addButton(withTitle:"Cancel")
        guard alert.runModal() == .alertFirstButtonReturn,p.style==style,p.profileIndex==index else {return}
        let cleaned=String(name.stringValue.trimmingCharacters(in:.whitespacesAndNewlines).prefix(40))
        guard !cleaned.isEmpty,!p.profiles.enumerated().contains(where:{
            (copy || $0.offset != index) && $0.element.name.caseInsensitiveCompare(cleaned) == .orderedSame
        }) else {report("Choose a different name","Enter a unique name for this pointer.");return}
        if copy {p.duplicate(name:cleaned)} else {p.profile.name=cleaned}
    }
    func removeProfile() {
        let alert=NSAlert()
        let style=p.style,index=p.profileIndex
        alert.messageText="Delete “\(p.profile.name)”?"
        alert.informativeText="Other profiles and the original sound files will be kept."
        alert.addButton(withTitle:"Delete")
        alert.addButton(withTitle:"Cancel")
        guard alert.runModal() == .alertFirstButtonReturn,p.style==style,p.profileIndex==index else {return}
        p.deleteCurrent()
    }
}
