import AppKit
import Carbon.HIToolbox

// Carbon registers just the chosen shortcuts. Modifiers-only push-to-poke
// reads current flags, without installing a global keyboard event monitor.
private let hotkeySignature: OSType = 0x504E544C
private let escapeID: UInt32 = 80
final class Hotkeys {
    let state: State
    var refs = [EventHotKeyRef]()
    var escape: EventHotKeyRef?
    var handler: EventHandlerRef?
    var monitor: Any?
    private var holdFlags: NSEvent.ModifierFlags = []
    var exitPresentation: (()->Void)?
    var suppressHold = false
    init(_ state: State) {
        self.state = state
        var type = EventTypeSpec(eventClass: OSType(kEventClassKeyboard),eventKind: UInt32(kEventHotKeyPressed))
        InstallEventHandler(GetApplicationEventTarget(), { _, event, ptr -> OSStatus in
            guard let ptr, let event else { return OSStatus(eventNotHandledErr) }
            var identifier = EventHotKeyID()
            let result = GetEventParameter(event, EventParamName(kEventParamDirectObject),EventParamType(typeEventHotKeyID),nil,
                                           MemoryLayout<EventHotKeyID>.size,nil,&identifier)
            guard result == noErr && identifier.signature == hotkeySignature else { return OSStatus(eventNotHandledErr) }
            let keys = Unmanaged<Hotkeys>.fromOpaque(ptr).takeUnretainedValue()
            keys.suppressHold = true
            if identifier.id == escapeID { keys.exitPresentation?() }
            else if let command = Command(rawValue:Int(identifier.id)) { keys.run(command) }
            return noErr
        },1,&type,Unmanaged.passUnretained(self).toOpaque(),&handler)
        monitor = NSEvent.addLocalMonitorForEvents(matching: [.keyDown,.flagsChanged]) { [weak self] event in
            guard let self else {return event}
            if let cmd=self.state.editing {
                self.record(cmd,event)
                return nil
            }
            // Key events sent directly to the settings window can bypass
            // system hotkey dispatch. Handle them only within this app.
            guard event.type == .keyDown else {return event}
            if event.keyCode == kVK_Escape && self.state.shields {
                self.exitPresentation?()
                return nil
            }
            let key = BindingKey(code:Int(event.keyCode),flags:event.modifierFlags)
            if let index=self.state.p.shortcuts.firstIndex(of:key),let cmd=Command(rawValue:index) {
                if !event.isARepeat { self.run(cmd) }
                return nil
            }
            return event
        }
        refresh()
    }
    private func run(_ cmd: Command) {
        guard state.editing == nil else {return}
        if state.tab == 2 && NSApp.keyWindow != nil {
            state.testing = cmd
            DispatchQueue.main.asyncAfter(deadline:.now()+0.32) { [weak self] in self?.state.testing=nil }
            if !state.shields {return}
        }
        state.action?(cmd)
    }
    func setEscape(_ on: Bool) {
        if on && escape == nil {
            RegisterEventHotKey(UInt32(kVK_Escape),0,.init(signature:hotkeySignature,id:escapeID),
                                GetApplicationEventTarget(),0,&escape)
        } else if !on, let key=escape { UnregisterEventHotKey(key); escape=nil }
    }
    func refresh() {
        for ref in refs { UnregisterEventHotKey(ref) }
        refs.removeAll()
        state.conflicts.removeAll()
        guard state.editing == nil else {return}
        for cmd in Command.allCases where cmd != .hold {
            guard let key=state.p.shortcuts[cmd.rawValue],key.code >= 0, key.code <= 126 else {continue}
            var ref: EventHotKeyRef?
            let status=RegisterEventHotKey(UInt32(key.code),key.carbon,
                .init(signature:hotkeySignature,id:UInt32(cmd.rawValue)),GetApplicationEventTarget(),0,&ref)
            if status == noErr, let ref { refs.append(ref) }
            else { state.conflicts.insert(cmd) }
        }
        state.status = state.conflicts.isEmpty ? "" : "Orange shortcuts are in use. Quit the other app or choose a different combination."
    }
    func edit(_ cmd: Command?) {
        holdFlags = []
        state.editing=cmd
        suppressHold=true
        refresh()
        if let cmd { state.status = cmd == .hold ? "Press and release at least two modifiers. Esc cancels." : "Press a shortcut. Esc cancels. Delete clears it." }
    }
    private func record(_ cmd: Command,_ event: NSEvent) {
        let flags = event.modifierFlags.intersection(BindingKey.allowed)
        var key: BindingKey
        if event.type == .keyDown && event.keyCode == kVK_Escape { edit(nil); return }
        if event.type == .keyDown && event.keyCode == kVK_Delete {
            state.p.shortcuts[cmd.rawValue]=nil
            edit(nil);return
        }
        if cmd == .hold {
            if event.type == .flagsChanged && !flags.isEmpty { holdFlags.formUnion(flags);return }
            guard flags.isEmpty,holdFlags.rawValue.nonzeroBitCount >= 2 else {return}
            key = BindingKey(code:-1,flags:holdFlags)
        } else {
            guard event.type == .keyDown else {return}
            guard !flags.intersection([.control,.command,.option]).isEmpty, BindingKey.names[Int(event.keyCode)] != nil else {
                state.status = "Include Control, Option or Command and a letter, number or function key."
                return
            }
            key = BindingKey(code:Int(event.keyCode),flags:flags)
        }
        if let other=state.p.shortcuts.firstIndex(of:key),other != cmd.rawValue {
            state.status = "Already assigned to \(Command.allCases[other].name). Try another shortcut."
            return
        }
        state.p.shortcuts[cmd.rawValue]=key
        edit(nil)
    }
    deinit {
        if let monitor { NSEvent.removeMonitor(monitor) }
        if let handler { RemoveEventHandler(handler) }
        for ref in refs { UnregisterEventHotKey(ref) }
        setEscape(false)
    }
}
