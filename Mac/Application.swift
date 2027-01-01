import AppKit
import SwiftUI
import ServiceManagement

final class AppDelegate: NSObject, NSApplicationDelegate, NSWindowDelegate {
    let state=State()
    private var tray: Tray!
    private var palette: Palette!
    private var keys: Hotkeys!
    private var overlay: Overlay!
    private var window: NSWindow?
    private var holdStart:Double?

    func applicationDidFinishLaunching(_ notification:Notification) {
        let mainMenu=NSMenu(), application=NSMenuItem()
        let actions=NSMenu()
        actions.addItem(withTitle:"Pointly Settings…",action:#selector(openSettings),keyEquivalent:",").target=self
        actions.addItem(.separator())
        actions.addItem(withTitle:"Quit Pointly",action:#selector(NSApplication.terminate(_:)),keyEquivalent:"q")
        mainMenu.addItem(application)
        application.submenu=actions
        let edit=NSMenuItem()
        let editMenu=NSMenu(title:"Edit")
        for (label,key,action) in [("Cut","x",#selector(NSText.cut(_:))),("Copy","c",#selector(NSText.copy(_:))),
                                   ("Paste","v",#selector(NSText.paste(_:))),("Select All","a",#selector(NSText.selectAll(_:)))] {
            editMenu.addItem(withTitle:label,action:action,keyEquivalent:key)
        }
        mainMenu.addItem(edit)
        edit.submenu=editMenu
        let windows=NSMenuItem()
        let windowMenu=NSMenu(title:"Window")
        windowMenu.addItem(withTitle:"Close",action:#selector(NSWindow.performClose(_:)),keyEquivalent:"w")
        mainMenu.addItem(windows)
        windows.submenu=windowMenu
        NSApp.mainMenu=mainMenu
        if let id=Bundle.main.bundleIdentifier {
            DistributedNotificationCenter.default().addObserver(self,selector:#selector(requestSettings(_:)),
                                                                name:.init(id+".showSettings"),object:nil)
        }
        state.sound.prepare()
        keys=Hotkeys(state)
        overlay=Overlay(state)
        palette=Palette(state)
        tray=Tray(state)
        tray.settings={ [weak self] in self?.openSettings() }
        keys.exitPresentation={ [weak self] in self?.exitPresentation() }
        overlay.modifiers={ [weak self] now in self?.checkHold(now) }
        overlay.checkPanel={ [weak self] point,now in self?.palette.check(point,now) }
        state.edit={ [weak self] cmd in self?.keys.edit(cmd) }
        state.changed={ [weak self] old in
            guard let self else {return}
            if old.shortcuts != self.state.p.shortcuts {self.keys.refresh()}
            self.overlay.configure()
            if old.style != self.state.p.style || old.size != self.state.p.size ||
               old.png.size != self.state.p.png.size || old.png.mirror != self.state.p.png.mirror ||
               old.light != self.state.p.light || old.floating != self.state.p.floating {
                self.palette.update()
            }
            if old.style != self.state.p.style || old.light != self.state.p.light ||
               old.floating != self.state.p.floating || old.shortcuts != self.state.p.shortcuts {
                self.tray.update()
            }
        }
        state.artworkChanged={ [weak self] in
            self?.overlay.configure()
            self?.palette.update()
            self?.tray.update()
        }
        state.action={ [weak self] cmd in self?.perform(cmd) }
        UpdateCenter.shared.start()
        overlay.start()
        sync()
        // The startup item opens quietly. Manual launches expose the controls.
        let event=NSAppleEventManager.shared().currentAppleEvent
        let login=event?.paramDescriptor(forKeyword:keyAEPropData)?.enumCodeValue == keyAELaunchedAsLogInItem
        if !login {openSettings()}
    }
    private func checkHold(_ now:Double) {
        let flags=NSEvent.modifierFlags.intersection(BindingKey.allowed)
        let key=state.p.shortcuts[Command.hold.rawValue]
        let matches=key != nil && !flags.isEmpty && key?.flags == flags
        if !matches {
            if flags.isEmpty { keys.suppressHold=false }
            holdStart=nil
        } else if holdStart == nil {holdStart=now}
        // Distinguish a modifier chord from a normal shortcut using the
        // same modifiers. The registered hotkeys cancel the pending hold.
        let ready=matches && now-(holdStart ?? now)>=0.135
        let held=ready && !keys.suppressHold && state.editing == nil && !state.presenting
        if held != state.holding {
            state.holding=held
            sync()
        }
    }
    private func exitPresentation() {
        keys.suppressHold=true
        state.holding=false
        state.presenting=false
        sync()
    }
    private func perform(_ command:Command) {
        // A shortcut sharing the hold modifiers must not leave a shield.
        let prior=state.presenting || state.enabled
        let shielded=state.presenting
        state.holding=false
        keys.suppressHold=true
        switch command {
        case .toggle:
            state.enabled = !prior
            state.presenting=false
        case .present: state.presenting = !shielded
        case .hold: break
        case .quit: NSApp.terminate(nil);return
        default:
            state.p.style=command.rawValue-Command.hand.rawValue
            if !state.presenting {state.enabled=true}
        }
        sync()
    }
    private func sync(rebuild:Bool=false) {
        keys.setEscape(state.shields)
        overlay.sync(rebuild:rebuild)
        tray.update()
        palette.update()
    }
    @objc private func requestSettings(_ event: Notification) { openSettings() }
    @objc func openSettings() {
        if state.shields { exitPresentation() }
        if window==nil {
            let h=CGFloat(min(700,(NSScreen.main?.visibleFrame.height ?? 750)-20))
            let w=NSWindow(contentRect:NSRect(x:0,y:0,width:700,height:h),
                           styleMask:[.titled,.closable,.miniaturizable,.fullSizeContentView],
                           backing:.buffered,defer:false)
            w.appearance=NSAppearance(named:.darkAqua)
            w.backgroundColor=PointlyTheme.inkNS
            w.titleVisibility = .hidden
            w.titlebarAppearsTransparent=true
            w.title="Pointly Settings"
            w.isReleasedWhenClosed=false
            w.isMovableByWindowBackground=true
            w.delegate=self
            let host=NSHostingView(rootView:Settings(state:state))
            host.sizingOptions=[]
            w.contentView=host
            w.setContentSize(NSSize(width:700,height:h))
            w.center()
            w.setFrameAutosaveName("PointlySettings")
            window=w
        }
        state.login=SMAppService.mainApp.status == .enabled
        keys.refresh()
        NSApp.activate(ignoringOtherApps:true)
        window?.makeKeyAndOrderFront(nil)
    }
    func windowDidResignKey(_ notification:Notification) {
        if state.editing != nil { keys.edit(nil) }
    }
    func applicationShouldHandleReopen(_ sender:NSApplication,hasVisibleWindows flag:Bool)->Bool {
        openSettings();return true
    }
    func applicationDidChangeScreenParameters(_ notification:Notification) {
        if overlay != nil {sync(rebuild:true)}
    }
    func applicationWillTerminate(_ notification:Notification) {
        overlay?.stop()
        if let tray { NSStatusBar.system.removeStatusItem(tray.item) }
    }
}

@main
struct PointlyApplication {
    static func main() {
        let app=NSApplication.shared
        // A second copy launched from Downloads must not subscribe to the
        // same desktop clicks or contend for the cursor and hotkeys.
        if let id=Bundle.main.bundleIdentifier,
           let first=NSRunningApplication.runningApplications(withBundleIdentifier:id)
            .first(where:{$0.processIdentifier != ProcessInfo.processInfo.processIdentifier && $0.isFinishedLaunching && !$0.isTerminated}) {
            if let url=first.bundleURL, url != Bundle.main.bundleURL {
                NSWorkspace.shared.openApplication(at:url,configuration:.init(),completionHandler:nil)
            } else {
                first.activate(options:[])
                DistributedNotificationCenter.default().postNotificationName(.init(id+".showSettings"),object:nil,userInfo:nil,deliverImmediately:true)
            }
            return
        }
        app.setActivationPolicy(.accessory)
        let delegate=AppDelegate()
        app.delegate=delegate
        withExtendedLifetime(delegate) { app.run() }
    }
}
