import AppKit
import QuartzCore

// These windows never become key. Only explicit presentation mode places
// a separate input surface under the drawing. No synthetic clicks or event taps.
class FloatingSurface: NSPanel {
    override var canBecomeKey: Bool {false}
    override var canBecomeMain: Bool {false}
    init(_ rect:CGRect,rank:Int) {
        super.init(contentRect:rect,styleMask:[.borderless,.nonactivatingPanel],
                   backing:.buffered,defer:false)
        isReleasedWhenClosed=false
        isOpaque=false
        hasShadow=false
        backgroundColor = .clear
        hidesOnDeactivate=false
        isFloatingPanel=true
        animationBehavior = .none
        collectionBehavior=[.canJoinAllSpaces,.fullScreenAuxiliary,.ignoresCycle,.stationary]
        level = .init(rawValue:NSWindow.Level.screenSaver.rawValue+rank)
    }
}
private final class Shield: NSView {
    override func acceptsFirstMouse(for event:NSEvent?) -> Bool {true}
    override func mouseDown(with event:NSEvent){}
    override func rightMouseDown(with event:NSEvent){}
    override func otherMouseDown(with event:NSEvent){}
    override func scrollWheel(with event:NSEvent){}
}
private final class InkView: NSView {
    var pointer: OpaquePointer?
    override var isFlipped: Bool {true}
    override var isOpaque: Bool {false}
    override func draw(_ dirtyRect:NSRect) {
        guard let pointer,let cg=NSGraphicsContext.current?.cgContext else {return}
        cg.clear(dirtyRect)
        PointDraw(pointer,cg,.zero)
    }
}

final class Overlay: NSObject {
    let state: State
    let pointer = PointCreate()!
    private var screen: NSScreen?
    private var canvas: FloatingSurface?
    private let ink=InkView()
    private var shields=[FloatingSurface]()
    private var monitors=[Any]()
    private var timer: Timer?
    private var cancelDisplayLink: (() -> Void)?
    private var clockScreen: NSScreen?
    private let cursor=SystemCursor()
    private var showing=false
    private var lastBounds=CGRect.null
    private var dirty=true
    private var gate=ClickGate()
    private var rate=0
    private var lastMove=0.0
    private var priorPoint = CGPoint.zero
    var modifiers: ((Double)->Void)?
    var checkPanel: ((CGPoint,Double)->Void)?

    init(_ state: State) {
        self.state=state
        super.init()
        ink.pointer=pointer
        ink.wantsLayer=true
        ink.layer?.isOpaque=false
        configure()
    }
    func start() {
        let workspace=NSWorkspace.shared.notificationCenter
        for name in [NSWorkspace.didActivateApplicationNotification, NSWorkspace.activeSpaceDidChangeNotification,
                     NSWorkspace.didWakeNotification, NSWorkspace.sessionDidBecomeActiveNotification] {
            workspace.addObserver(self, selector:#selector(recheckCursor), name:name, object:nil)
        }
        for name in [NSWorkspace.willSleepNotification,NSWorkspace.sessionDidResignActiveNotification] {
            workspace.addObserver(self,selector:#selector(pause),name:name,object:nil)
        }
        setRate(30)
    }
    @objc private func recheckCursor() {
        guard showing else {return}
        cursor.hide()
        dirty=true
        setRate(120)
    }
    @objc private func pause() {
        cursor.restore()
    }
    private func observeTaps(_ on: Bool) {
        for token in monitors { NSEvent.removeMonitor(token) }
        monitors.removeAll()
        guard on else {return}
        let mask:NSEvent.EventTypeMask=[.leftMouseDown,.rightMouseDown,.otherMouseDown]
        if let token=NSEvent.addGlobalMonitorForEvents(matching:mask,handler:{[weak self] event in self?.tap(event)}) { monitors.append(token) }
        if let token=NSEvent.addLocalMonitorForEvents(matching:mask,handler:{[weak self] event in
            // Pointer settings, preview buttons and the toolbar should never
            // add a second sound to the action they perform.
            if let window=event.window {
                self?.tap(event,sound:window.contentView is Shield)
            }
            return event
        }) { monitors.append(token) }
    }
    func configure() {
        let p=state.p
        PointOptions(pointer,Int32(p.style),p.size,p.stick,p.light,p.flashes)
        let png=p.png
        PointSetImage(pointer,state.artwork,png.size,png.hotX,png.hotY,png.opacity,png.rotation,png.mirror,png.press,png.ring)
        dirty=true
    }
    func sync(rebuild:Bool=false) {
        let now=CACurrentMediaTime()
        if showing != state.visible {
            showing=state.visible
            observeTaps(showing)
            PointShow(pointer,showing,now)
            state.sound.play(state.p,tap:false,hide:!showing)
            gate=ClickGate()
            lastMove=now
            dirty=true
            if showing { cursor.hide() }
        }
        if state.shields != !shields.isEmpty || rebuild {
            shields.forEach{$0.orderOut(nil)}
            shields=[]
            if state.shields {
                for s in NSScreen.screens {
                    let panel=FloatingSurface(s.frame,rank:1)
                    panel.backgroundColor=NSColor.black.withAlphaComponent(0.004)
                    panel.contentView=Shield(frame:NSRect(origin:.zero,size:s.frame.size))
                    panel.orderFrontRegardless()
                    shields.append(panel)
                }
            }
        }
        if rebuild {screen=nil;dirty=true;rate=0;setRate(30);recheckCursor()}
        if showing || PointActive(pointer) {setRate(120)}
    }
    private func setRate(_ fps:Int) {
        let display = fps > 30 ? screen : nil
        guard fps != rate || display != clockScreen else {return}
        timer?.invalidate()
        timer=nil
        cancelDisplayLink?()
        cancelDisplayLink=nil
        clockScreen=display
        rate=fps
        // Use the display that actually owns the pointer. Presenting one
        // update per refresh keeps the hotspot and the drawn hand together.
        if #available(macOS 14.0, *), let display {
            let link=display.displayLink(target:self,selector:#selector(onRefresh(_:)))
            let high=Float(min(fps,max(30,display.maximumFramesPerSecond)))
            link.preferredFrameRateRange=CAFrameRateRange(minimum:min(high,60),maximum:high,preferred:high)
            link.add(to:.main,forMode:.common)
            cancelDisplayLink={ link.invalidate() }
            return
        }
        let t=Timer(timeInterval:1.0/Double(fps),repeats:true) { [weak self] _ in self?.tick() }
        t.tolerance=fps>60 ? 0.0003:0.002
        RunLoop.main.add(t,forMode:.common)
        timer=t
    }
    @objc private func onRefresh(_ sender:AnyObject) {tick()}
    private func attach(to s:NSScreen) {
        if screen != s {
            screen=s
            PointResetDisplay(pointer)
            canvas?.orderOut(nil)
            let panel=FloatingSurface(s.frame,rank:4)
            panel.ignoresMouseEvents=true
            ink.frame=CGRect(origin:.zero,size:s.frame.size)
            panel.contentView=ink
            canvas=panel
            lastBounds = .null
            dirty=true
        }
    }
    private func tap(_ event:NSEvent,sound:Bool=true) {
        let now=CACurrentMediaTime()
        guard showing,gate.take(timestamp:event.timestamp,button:event.buttonNumber) else {return}
        if sound {state.sound.play(state.p,tap:true)}
        let pt:CGPoint
        if let location=event.cgEvent?.location, let top=NSScreen.screens.first?.frame.maxY {
            pt=CGPoint(x:location.x,y:top-location.y)
        } else {pt=event.window?.convertPoint(toScreen:event.locationInWindow) ?? NSEvent.mouseLocation}
        if let destination=NSScreen.screens.first(where:{$0.frame.contains(pt)}) {
            // A tap may arrive before the first display link tick on this screen.
            attach(to:destination)
            let frame=destination.frame
            PointClickAt(pointer,now,CGPoint(x:pt.x-frame.minX,y:frame.maxY-pt.y))
        } else {PointClick(pointer,now)}
        lastMove=now
        setRate(120)
    }
    private func tick() {
        let now=CACurrentMediaTime()
        modifiers?(now)
        let mouse=NSEvent.mouseLocation
        checkPanel?(mouse,now)
        guard showing || PointActive(pointer) || canvas?.isVisible == true || cursor.active else {
            setRate(30);return
        }
        if showing,!state.shields,state.p.style==Command.pngIndex,
           let editor=state.editorView,let window=editor.window,window.isKeyWindow,window.isVisible,
           editor.visibleRect.contains(editor.convert(window.convertPoint(fromScreen:mouse),from:nil)) {
            canvas?.orderOut(nil)
            if cursor.active {cursor.restore()}
            dirty=true
            return
        }
        if showing && !cursor.active {cursor.hide()}
        let buttons=NSEvent.pressedMouseButtons
        // Button state affects the drawing only. Mouse-down events are
        // the sole source of taps, so a delayed frame cannot play one twice.
        cursor.validate(now:now)
        guard let s = (screen?.frame.contains(mouse) == true ? screen : NSScreen.screens.first(where:{$0.frame.contains(mouse)})) ?? NSScreen.main else {
            cursor.restore();return
        }
        attach(to:s)
        let xy=CGPoint(x:mouse.x-s.frame.minX,y:s.frame.maxY-mouse.y)
        let changed=PointStep(pointer,now,xy,s.frame.size,buttons != 0)
        if !PointActive(pointer) {
            canvas?.orderOut(nil)
            cursor.restore()
            setRate(30)
            return
        }
        if priorPoint != mouse {
            priorPoint=mouse
            lastMove=now
        }
        setRate(now-lastMove>1 ? 60 : min(120,max(60,s.maximumFramesPerSecond)))
        if dirty || changed {
            let b=PointBounds(pointer).intersection(ink.bounds)
            if !lastBounds.isNull {ink.setNeedsDisplay(lastBounds)}
            if !b.isNull {ink.setNeedsDisplay(b)}
            lastBounds=b
            dirty=false
        }
        if canvas?.isVisible != true {canvas?.orderFrontRegardless()}
    }
    func stop() {
        NSWorkspace.shared.notificationCenter.removeObserver(self)
        timer?.invalidate()
        cancelDisplayLink?()
        cancelDisplayLink=nil
        observeTaps(false)
        canvas?.orderOut(nil)
        shields.forEach{$0.orderOut(nil)}
        cursor.restore()
    }
    deinit { stop();PointFree(pointer) }
}
