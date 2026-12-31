import AppKit
import SwiftUI
import ServiceManagement
import ImageIO
import UniformTypeIdentifiers
import Carbon.HIToolbox

enum Command: Int, CaseIterable, Codable {
    case toggle, present, hold, quit, hand, paw, middle, arrow, robot, foam, dragon, sword, wand, png
    var name: String {
        ["Toggle pointer", "Presentation mode", "Push-to-poke mode", "Quit Pointly",
         "Tiny hand", "Cat paw", "Middle child", "Classic arrow",
         "Robot", "Foam finger", "Dragon", "Sword", "Magic wand", "Custom PNG"][rawValue]
    }
    var detail: String? {
        switch self {
        case .present: return "Clicks only tap the pointer. Press Esc to exit."
        case .hold: return "Hold these modifiers to tap without clicking through."
        default: return nil
        }
    }
    static let styles = Array(allCases.dropFirst(4))
    static let swordIndex = Command.sword.rawValue - Command.hand.rawValue
    static let wandIndex = Command.wand.rawValue - Command.hand.rawValue
    static let pngIndex = Command.png.rawValue - Command.hand.rawValue
    var tapEffectLabel:String {
        switch self {
        case .wand: return "Show magic"
        case .sword: return "Show slash"
        case .png: return "Click ring"
        default: return "Show flashes"
        }
    }
    var standard: BindingKey {
        let code = [kVK_ANSI_P,kVK_ANSI_T,-1,kVK_ANSI_Q,kVK_ANSI_1,kVK_ANSI_2,kVK_ANSI_3,kVK_ANSI_4,
                    kVK_ANSI_5,kVK_ANSI_6,kVK_ANSI_7,kVK_ANSI_8,kVK_ANSI_9,kVK_ANSI_0][rawValue]
        return BindingKey(code: code, flags: [.control,.option])
    }
}

struct BindingKey: Codable, Equatable {
    var code: Int
    var modifiers: UInt
    init(code: Int, flags: NSEvent.ModifierFlags) {
        self.code = code
        self.modifiers = flags.intersection(Self.allowed).rawValue
    }
    static let allowed: NSEvent.ModifierFlags = [.control,.option,.shift,.command]
    var flags: NSEvent.ModifierFlags { .init(rawValue: modifiers) }
    var carbon: UInt32 {
        var mask = 0
        if flags.contains(.control) { mask |= controlKey }
        if flags.contains(.option) { mask |= optionKey }
        if flags.contains(.shift) { mask |= shiftKey }
        if flags.contains(.command) { mask |= cmdKey }
        return UInt32(mask)
    }
    static let names: [Int:String] = [
        0:"A",1:"S",2:"D",3:"F",4:"H",5:"G",6:"Z",7:"X",8:"C",9:"V",11:"B",12:"Q",13:"W",14:"E",
        15:"R",16:"Y",17:"T",18:"1",19:"2",20:"3",21:"4",22:"6",23:"5",24:"=",25:"9",26:"7",27:"-",
        28:"8",29:"0",30:"]",31:"O",32:"U",33:"[",34:"I",35:"P",36:"↩",37:"L",38:"J",39:"’",40:"K",
        41:";",42:"\\",43:",",44:"/",45:"N",46:"M",47:".",48:"⇥",49:"Space",50:"`",
        96:"F5",97:"F6",98:"F7",99:"F3",100:"F8",101:"F9",103:"F11",109:"F10",111:"F12",118:"F4",120:"F2",122:"F1",
        123:"←",124:"→",125:"↓",126:"↑"]
    var label: String {
        var s = ""
        for (key,glyph) in [(NSEvent.ModifierFlags.control,"⌃"),(.option,"⌥"),(.shift,"⇧"),(.command,"⌘")] {
            if flags.contains(key) { s += glyph }
        }
        return s + (Self.names[code] ?? "")
    }
}

final class State: ObservableObject {
    @Published var p = Preferences.load() {
        didSet {
            if let data = try? JSONEncoder().encode(p) { UserDefaults.standard.set(data, forKey: "preferences") }
            if oldValue != p {
                if oldValue.style != p.style || oldValue.profile != p.profile { sound.reset() }
                changed?(oldValue)
            }
        }
    }
    @Published var copied=false
    weak var editorView:NSView?
    @Published var importing=false
    @Published var dropTarget=false
    var artworkChanged:(()->Void)?
    @Published private(set) var artwork:CGImage?
    @Published var enabled=false
    @Published var presenting=false
    @Published var holding=false
    var edit: ((Command?) -> Void)?
    @Published var editing: Command?
    @Published var conflicts = Set<Command>()
    @Published var testing: Command?
    @Published var status = ""
    @Published var login = SMAppService.mainApp.status == .enabled
    @Published var tab = 0
    let sound = SoundBank()
    var changed: ((Preferences)->Void)?
    var action: ((Command)->Void)?
    var visible: Bool { enabled || holding || presenting }
    var shields: Bool { presenting || holding }
    init() {
        if !p.png.name.isEmpty {artwork=try? PNGStore.load()}
        PointSetImageIcon(artwork)
    }
    func resize(_ step: Int) {
        if p.style==Command.pngIndex {p.png.size=min(320,max(24,p.png.size+Double(step)*16))}
        else {p.size = min(1,max(0,p.size + Double(step) / 4))}
    }
    func toggleLogin(_ on: Bool) {
        do {
            if on { try SMAppService.mainApp.register() } else { try SMAppService.mainApp.unregister() }
            let s = SMAppService.mainApp.status
            login = s == .enabled
            if s == .requiresApproval { SMAppService.openSystemSettingsLoginItems() }
        } catch { report("Launch at login", error.localizedDescription) }
    }
    func report(_ title: String, _ message: String) {
        let a = NSAlert()
        a.messageText = title
        a.informativeText = message
        a.runModal()
    }
}

struct PNGSettings: Codable, Equatable {
    // The display name is never used as a path.
    var name=""
    var size=104.0, opacity=1.0, rotation=0.0
    var hotX=0.5, hotY=0.5
    var mirror=false, press=true, ring=true
    mutating func sanitize() {
        size=min(320,max(24,size))
        opacity=min(1,max(0.2,opacity))
        rotation=min(180,max(-180,rotation))
        hotX=min(1,max(0,hotX))
        hotY=min(1,max(0,hotY))
    }
}

// Fit the rotated artwork in the editor and map clicks back into the
// original, unmirrored bitmap. Both coordinate systems start at top left.
struct PNGLayout {
    let center:CGPoint, imageSize:CGSize
    let cosine:Double, sine:Double, flip:Double
    init(image:CGImage,bounds:CGSize,settings:PNGSettings) {
        center=CGPoint(x:bounds.width/2,y:bounds.height/2)
        let theta=settings.rotation * .pi / 180
        cosine=cos(theta)
        sine=sin(theta)
        flip=settings.mirror ? -1:1
        let w=Double(image.width),h=Double(image.height)
        let width=abs(cosine)*w+abs(sine)*h
        let height=abs(sine)*w+abs(cosine)*h
        let scale=min(max(1,bounds.width-32)/width,max(1,bounds.height-32)/height)
        imageSize=CGSize(width:w*scale,height:h*scale)
    }
    func display(x:Double,y:Double) -> CGPoint {
        let dx=(x-0.5)*imageSize.width*flip, dy=(y-0.5)*imageSize.height
        return CGPoint(x:center.x+dx*cosine-dy*sine,y:center.y+dx*sine+dy*cosine)
    }
    func source(_ point:CGPoint) -> CGPoint {
        let dx=point.x-center.x,dy=point.y-center.y
        let x=0.5+flip*(dx*cosine+dy*sine)/imageSize.width
        let y=0.5+(dy*cosine-dx*sine)/imageSize.height
        return CGPoint(x:min(1,max(0,x)),y:min(1,max(0,y)))
    }
}

enum PNGStore {
    enum Failure:LocalizedError {
        case invalid, tooLarge, blank, write
        var errorDescription:String? {
            switch self {
            case .invalid:return "Choose a readable PNG file."
            case .tooLarge:return "Choose a PNG up to 32 MB, 8,192 pixels per side and 32 megapixels in total."
            case .blank:return "This PNG is fully transparent. Choose an image with visible pixels."
            case .write:return "Pointly couldn’t save a local copy of this PNG."
            }
        }
    }
    private static func location(_ directory:URL?) throws -> URL {
        let folder=try directory ?? FileManager.default.url(for:.applicationSupportDirectory,in:.userDomainMask,
                                                            appropriateFor:nil,create:true)
            .appendingPathComponent("Pointly/Pointers",isDirectory:true)
        return folder.appendingPathComponent("Custom.png")
    }
    static func load(under directory:URL?=nil) throws -> CGImage {
        try decode(location(directory))
    }
    static func remove(under directory:URL?=nil) throws {
        let url=try location(directory)
        if FileManager.default.fileExists(atPath:url.path) {try FileManager.default.removeItem(at:url)}
    }
    static func store(_ url:URL,under directory:URL?=nil) throws -> CGImage {
        let image=try decode(url)
        // Store just the decoded, bounded pixel data. Never retain a link to
        // the user's file or overwrite an existing copy on a failed import.
        let output=NSMutableData()
        guard let destination=CGImageDestinationCreateWithData(output,UTType.png.identifier as CFString,1,nil)
            else {throw Failure.write}
        CGImageDestinationAddImage(destination,image,nil)
        guard CGImageDestinationFinalize(destination) else {throw Failure.write}
        let file=try location(directory)
        try FileManager.default.createDirectory(at:file.deletingLastPathComponent(),withIntermediateDirectories:true)
        try (output as Data).write(to:file,options:.atomic)
        return image
    }
    private static func decode(_ url:URL) throws -> CGImage {
        guard url.isFileURL else {throw Failure.invalid}
        let info=try url.resourceValues(forKeys:[.isRegularFileKey,.fileSizeKey])
        guard info.isRegularFile==true, let bytes=info.fileSize, bytes>0 else {throw Failure.invalid}
        guard bytes<=32*1024*1024 else {throw Failure.tooLarge}
        let options=[kCGImageSourceShouldCache:false] as CFDictionary
        guard let source=CGImageSourceCreateWithURL(url as CFURL,options),
              CGImageSourceGetType(source) as String? == UTType.png.identifier,
              CGImageSourceGetCount(source)>0,
              let metadata=CGImageSourceCopyPropertiesAtIndex(source,0,options) as? [CFString:Any],
              let w=metadata[kCGImagePropertyPixelWidth] as? Int,
              let h=metadata[kCGImagePropertyPixelHeight] as? Int,w>0,h>0 else {throw Failure.invalid}
        guard w<=8192,h<=8192,w*h<=32_000_000 else {throw Failure.tooLarge}
        let thumbnail:[CFString:Any]=[kCGImageSourceCreateThumbnailFromImageAlways:true,
                                       kCGImageSourceCreateThumbnailWithTransform:true,
                                       kCGImageSourceShouldCacheImmediately:true,
                                       kCGImageSourceThumbnailMaxPixelSize:min(max(w,h),1024)]
        guard let image=CGImageSourceCreateThumbnailAtIndex(source,0,thumbnail as CFDictionary),
              CGImageSourceGetStatusAtIndex(source,0) == .statusComplete,
              let context=CGContext(data:nil,width:image.width,height:image.height,bitsPerComponent:8,
                                    bytesPerRow:image.width*4,space:CGColorSpace(name:CGColorSpace.sRGB)!,
                                    bitmapInfo:CGImageAlphaInfo.premultipliedLast.rawValue | CGBitmapInfo.byteOrder32Big.rawValue)
            else {throw Failure.invalid}
        context.draw(image,in:CGRect(x:0,y:0,width:image.width,height:image.height))
        guard let data=context.data?.assumingMemoryBound(to:UInt8.self),let result=context.makeImage() else {throw Failure.invalid}
        guard stride(from:3,to:image.width*image.height*4,by:4).contains(where:{data[$0] != 0}) else {throw Failure.blank}
        return result
    }
}

extension State {
    func choosePNG() {
        let panel=NSOpenPanel()
        panel.allowedContentTypes=[.png]
        panel.allowsMultipleSelection=false
        panel.canChooseDirectories=false
        panel.prompt=artwork==nil ? "Use PNG" : "Replace PNG"
        guard panel.runModal() == .OK,let url=panel.url else {return}
        importPNG(url)
    }
    func importPNG(_ url:URL) {
        guard !importing else {return}
        importing=true
        DispatchQueue.global(qos:.userInitiated).async {
            let result=Result {try PNGStore.store(url)}
            DispatchQueue.main.async {
                self.importing=false
                switch result {
                case .success(let image):self.setArtwork(image,name:url.lastPathComponent)
                case .failure(let error):self.report("Couldn’t import PNG",error.localizedDescription)
                }
            }
        }
    }
    func removePNG() {
        guard !importing else {return}
        do {
            try PNGStore.remove()
            setArtwork(nil,name:"")
        } catch {report("Couldn’t remove PNG",error.localizedDescription)}
    }
    private func setArtwork(_ image:CGImage?,name:String) {
        artwork=image
        PointSetImageIcon(image)
        var next=p.png
        next.name=name
        next.hotX=0.5
        next.hotY=0.5
        p.png=next
        artworkChanged?()
    }
}
