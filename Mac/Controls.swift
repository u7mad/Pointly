import AppKit
import SwiftUI

func pointerImage(style:Int,light:Bool=false,side:CGFloat=25) -> NSImage {
    NSImage(size:NSSize(width:side,height:side),flipped:true) { rect in
        guard let context=NSGraphicsContext.current?.cgContext else {return false}
        PointIcon(context,Int32(style),light,CGPoint(x:rect.midX-0.6,y:rect.midY),side*(style==3 ? 1.06:0.94))
        return true
    }
}

private final class Grip: NSView {
    var finished: (()->Void)?
    override func acceptsFirstMouse(for event:NSEvent?)->Bool {true}
    override func mouseDown(with event:NSEvent) {
        window?.performDrag(with:event)
        finished?()
    }
    override func resetCursorRects() {addCursorRect(bounds,cursor:.openHand)}
    override func draw(_ dirtyRect:NSRect) {
        NSColor.white.withAlphaComponent(0.52).setFill()
        for i in -1...1 { for j in [CGFloat(-3),CGFloat(3)] {
            NSBezierPath(ovalIn:CGRect(x:bounds.midX+CGFloat(i)*6-1.4,y:bounds.midY+j-1.4,width:2.8,height:2.8)).fill()
        }}
    }
}
private final class ToolButton: NSButton {
    var hover=false {didSet{needsDisplay=true}}
    var selected=false {didSet{needsDisplay=true}}
    var area:NSTrackingArea?
    override func acceptsFirstMouse(for event:NSEvent?)->Bool {true}
    override func updateTrackingAreas(){
        if let area {removeTrackingArea(area)}
        let tracking=NSTrackingArea(rect:bounds,options:[.activeAlways,.mouseEnteredAndExited,.inVisibleRect],owner:self)
        addTrackingArea(tracking)
        area=tracking
        super.updateTrackingAreas()
    }
    override func mouseEntered(with event:NSEvent){hover=true}
    override func mouseExited(with event:NSEvent){hover=false}
    override func draw(_ rect:NSRect){
        let alpha:CGFloat = isHighlighted ? 0.34 : (selected ? 0.21:(hover ? 0.12:0))
        (selected ? PointlyTheme.mintNS : NSColor.white).withAlphaComponent(alpha).setFill()
        NSBezierPath(roundedRect:bounds,xRadius:8,yRadius:8).fill()
        if let image {
            let f=CGRect(x:(bounds.width-image.size.width)/2,y:(bounds.height-image.size.height)/2,
                         width:image.size.width,height:image.size.height)
            image.draw(in:f,from:.zero,operation:.sourceOver,fraction:isEnabled ? 1:0.3,respectFlipped:true,hints:nil)
        }
    }
}

final class Palette {
    let state: State
    let panel = FloatingSurface(CGRect(x:0,y:0,width:46,height:146),rank:3)
    private let glass=NSView()
    private var expanded=false
    private var overSince=0.0, awaySince=0.0
    private var anchor=CGPoint.zero
    private var moving=false
    private var rowStep:CGFloat=36
    private var styleDivider:CGFloat {70 + CGFloat(Command.styles.count)*rowStep}
    private var bottomDivider:CGFloat {styleDivider + 8 + 3*rowStep}
    init(_ state: State) {
        self.state=state
        panel.hasShadow=true
        panel.appearance=NSAppearance(named:.darkAqua)
        glass.wantsLayer=true
        glass.layer?.backgroundColor=PointlyTheme.inkNS.withAlphaComponent(0.96).cgColor
        glass.layer?.cornerRadius=15
        glass.layer?.masksToBounds=true
        glass.layer?.borderWidth=1
        glass.layer?.borderColor=PointlyTheme.mintNS.withAlphaComponent(0.24).cgColor
        panel.contentView=glass
        if let saved=UserDefaults.standard.string(forKey:"toolLocation") {anchor=NSPointFromString(saved)}
        else if let screen=NSScreen.main {
            anchor=CGPoint(x:screen.visibleFrame.maxX-58,y:screen.visibleFrame.midY+73)
        }
        update()
    }
    func check(_ mouse: CGPoint,_ time:Double) {
        guard panel.isVisible else {return}
        if moving {
            if (NSEvent.pressedMouseButtons & 1) == 0 {
                moving=false
                anchor=CGPoint(x:panel.frame.minX,y:panel.frame.maxY)
                place()
                UserDefaults.standard.set(NSStringFromPoint(anchor),forKey:"toolLocation")
            }
            return
        }
        if panel.frame.insetBy(dx:-2,dy:-2).contains(mouse) {
            awaySince=0
            if overSince==0 {overSince=time}
            if !expanded && time-overSince>0.15 {expanded=true;update()}
        } else {
            overSince=0
            if awaySince==0 {awaySince=time}
            if expanded && time-awaySince>0.35 {expanded=false;update()}
        }
    }
    private func place() {
        guard let screen=NSScreen.screens.first(where:{$0.frame.contains(anchor)}) ?? NSScreen.main else {return}
        let f=screen.visibleFrame
        // Keep every style and the bottom controls reachable on short displays.
        rowStep=min(36,max(20,floor((f.height-136)/CGFloat(Command.styles.count+3))))
        let h:CGFloat=expanded ? bottomDivider+50:146
        let x=min(max(f.minX+4,anchor.x),f.maxX-50)
        let y=min(f.maxY-4,max(f.minY+h+4,anchor.y))
        panel.setFrame(NSRect(x:x,y:y-h,width:46,height:h),display:true)
    }
    private func divider(_ y: CGFloat) {
        let v=NSView(frame:CGRect(x:9,y:glass.bounds.height-y,width:28,height:1))
        v.wantsLayer=true
        v.layer?.backgroundColor=NSColor.white.withAlphaComponent(0.14).cgColor
        glass.addSubview(v)
    }
    private func add(_ tag:Int,_ top:CGFloat,_ label:String,_ symbol:String?,selected:Bool=false,enabled:Bool=true,height:CGFloat=34) {
        let b=ToolButton(frame:NSRect(x:6,y:glass.bounds.height-top-height,width:34,height:height))
        b.setButtonType(.momentaryChange)
        b.tag=tag
        b.isBordered=false
        b.imagePosition = .imageOnly
        b.selected=selected
        b.toolTip=label
        b.setAccessibilityLabel(label)
        b.isEnabled=enabled
        if let symbol {
            let config=NSImage.SymbolConfiguration(pointSize:16,weight:.medium).applying(.init(paletteColors:[.white]))
            b.image=NSImage(systemSymbolName:symbol,accessibilityDescription:label)?.withSymbolConfiguration(config)
        } else { b.image=pointerImage(style:tag,light:state.p.light,side:min(25,height)) }
        b.target=self
        b.action = #selector(choose(_:))
        glass.addSubview(b)
    }
    func update() {
        guard state.p.floating else {panel.orderOut(nil);expanded=false;return}
        place()
        glass.subviews.forEach{$0.removeFromSuperview()}
        let grip=Grip(frame:NSRect(x:2,y:glass.bounds.height-22,width:42,height:20))
        grip.toolTip="Drag to move"
        grip.finished={ [weak self] in self?.moving=true }
        glass.addSubview(grip)
        divider(22)
        add(-1,26,"Presentation mode","play.rectangle",selected:state.shields)
        divider(63)
        if expanded {
            for i in Command.styles.indices {
                let label=state.visible && state.p.style==i ? "Hide pointer" : Command.styles[i].name
                add(i,67+CGFloat(i)*rowStep,label,nil,selected:state.p.style==i && state.visible,height:rowStep-2)
            }
            divider(styleDivider)
            let base=styleDivider+4
            let custom=state.p.style==Command.pngIndex
            add(-2,base,"Bigger","plus",enabled:custom ? state.p.png.size<320 : state.p.size<1,height:rowStep-2)
            add(-3,base+rowStep,"Smaller","minus",enabled:custom ? state.p.png.size>24 : state.p.size>0,height:rowStep-2)
            if custom {
                add(-4,base+2*rowStep,"Mirror horizontally","arrow.left.and.right",
                    selected:state.p.png.mirror,enabled:state.artwork != nil,height:rowStep-2)
            } else {
                add(-4,base+2*rowStep,"Switch color","circle.lefthalf.filled",selected:state.p.light,height:rowStep-2)
            }
            divider(bottomDivider)
        } else {
            add(state.p.style,67,state.visible ? "Hide pointer":"Show pointer",nil,selected:state.visible)
            divider(104)
        }
        add(-5,expanded ? bottomDivider+8:107,"Close floating panel","xmark")
        if !panel.isVisible {panel.orderFrontRegardless()}
    }
    @objc private func choose(_ sender:NSButton) {
        switch sender.tag {
        case Command.styles.indices:
            if state.p.style==sender.tag {state.action?(.toggle)}
            else {state.action?(Command.styles[sender.tag])}
        case -1:state.action?(.present)
        case -2:state.resize(1)
        case -3:state.resize(-1)
        case -4:
            if state.p.style==Command.pngIndex {state.p.png.mirror.toggle()}
            else {state.p.light.toggle()}
        case -5:state.p.floating=false
        default:break
        }
    }
}

private struct MenuMood: View {
    @ObservedObject var state:State
    var body: some View {
        VStack(alignment:.leading,spacing:6){
            if state.p.style==Command.pngIndex {
                Text("Custom PNG").foregroundStyle(.secondary)
                Toggle("Click ring",isOn:$state.p.png.ring).toggleStyle(.switch)
                HStack {
                    Slider(value:Binding(get:{state.p.png.size},set:{state.p.png.size=$0.rounded()}),in:24...320)
                        .accessibilityLabel("Size")
                    Text("\(Int(state.p.png.size)) pt").font(.system(size:11)).monospacedDigit()
                }
            } else {
                Text("Appearance").foregroundStyle(.secondary)
                if state.p.style<Command.swordIndex {
                    Toggle("Show stick",isOn:$state.p.stick).toggleStyle(.switch)
                } else {
                    Toggle(Command.styles[state.p.style].tapEffectLabel,isOn:$state.p.flashes).toggleStyle(.switch)
                }
                SizePicker(size:$state.p.size,compact:true)
            }
        }.padding(.leading,26).padding(.trailing,14).frame(width:224,height:100)
    }
}
private struct MenuColor: View {
    @ObservedObject var state:State
    var body: some View {
        HStack {
            if state.p.style==Command.pngIndex {
                Toggle("Press animation",isOn:$state.p.png.press).toggleStyle(.switch)
                Spacer()
            } else {
                Text("Color")
                Spacer()
                ColorPickerRow(light:$state.p.light)
            }
        }.padding(.leading,26).padding(.trailing,14).frame(width:224,height:34)
    }
}
final class Tray: NSObject, NSMenuDelegate {
    let state:State
    let item=NSStatusBar.system.statusItem(withLength:NSStatusItem.variableLength)
    let menu=NSMenu()
    var settings: (()->Void)?
    private var toggle:NSMenuItem!,present:NSMenuItem!,floating:NSMenuItem!
    private var styles:[NSMenuItem]=[]
    private let sounds=NSMenuItem(title:"Sound profile",action:nil,keyEquivalent:"")
    init(_ state: State) {
        self.state=state
        super.init()
        menu.appearance=NSAppearance(named:.darkAqua)
        menu.autoenablesItems=false
        menu.delegate=self
        item.button?.toolTip="Pointly"
        item.menu=menu
        toggle=add("Show pointer",cmd:.toggle)
        present=add("Presentation mode",cmd:.present)
        floating=add("Floating panel",tag:30)
        menu.addItem(.separator())
        embedded(MenuMood(state:state))
        styles=Command.styles.map{add($0.name,cmd:$0)}
        menu.addItem(.separator())
        embedded(MenuColor(state:state))
        menu.addItem(sounds)
        menu.addItem(.separator())
        _=add("Settings…",tag:31)
        _=add("Updates…",tag:32)
        _=add("Quit Pointly",cmd:.quit)
        update()
    }
    @MainActor func menuWillOpen(_ menu:NSMenu) {
        let updates=UpdateCenter.shared
        menu.item(withTag:32)?.title=updates.ready ? "Update Ready…" : updates.available ? "Update Available…" : "Updates…"
        update()
        let choices=NSMenu()
        choices.autoenablesItems=false
        for (index,entry) in state.p.profiles.enumerated() {
            let row=choices.addItem(withTitle:entry.name,action:#selector(pickSound(_:)),keyEquivalent:"")
            row.target=self
            row.tag=index
            row.state=state.p.profileIndex==index ? .on : .off
        }
        choices.addItem(.separator())
        let manage=choices.addItem(withTitle:"Manage Profiles…",action:#selector(pickSound(_:)),keyEquivalent:"")
        manage.tag = -1
        manage.target=self
        sounds.submenu=choices
    }
    @objc private func pickSound(_ item:NSMenuItem) {
        if item.tag == -1 {state.tab=1; settings?()}
        else {state.p.profileIndex=item.tag}
    }
    private func embedded<V:View>(_ view:V) {
        let host=NSHostingView(rootView:view.environment(\.colorScheme,.dark).tint(PointlyTheme.mint))
        host.frame.size=host.fittingSize
        let row=NSMenuItem()
        row.view=host
        menu.addItem(row)
    }
    private func add(_ title:String,cmd:Command?=nil,tag:Int=0)->NSMenuItem {
        let row=NSMenuItem(title:title,action:#selector(choose(_:)),keyEquivalent:"")
        row.target=self
        row.tag=cmd?.rawValue ?? tag
        menu.addItem(row)
        return row
    }
    @objc private func choose(_ sender:NSMenuItem) {
        if sender.tag==30 { state.p.floating.toggle() }
        else if sender.tag==31 { settings?() }
        else if sender.tag==32 { state.tab=5; settings?() }
        else if let cmd=Command(rawValue:sender.tag) {state.action?(cmd)}
    }
    func update() {
        item.button?.image=pointerImage(style:state.p.style,side:19)
        toggle.title=state.visible ? "Hide pointer":"Show pointer"
        present.state=state.shields ? .on:.off
        floating.state=state.p.floating ? .on:.off
        for (i,row) in styles.enumerated(){
            row.state=state.p.style==i ? .on:.off
            row.image=pointerImage(style:i,light:state.p.light,side:19)
        }
        for row in menu.items where row.action != nil {
            guard let cmd=Command(rawValue:row.tag) else {continue}
            let key=state.p.shortcuts[cmd.rawValue]
            row.keyEquivalent=key.flatMap{BindingKey.names[$0.code]}?.lowercased() ?? ""
            row.keyEquivalentModifierMask=key?.flags ?? []
        }
    }
}
