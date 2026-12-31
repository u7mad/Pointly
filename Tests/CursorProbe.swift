import AppKit
@main struct Probe {
    static func main() {
        _=NSApplication.shared
        let c=SystemCursor()
        let before=c.isVisible
        print("Initial",before as Any, "foreground", NSApp.isActive)
        guard before==true else {return}
        c.hide()
        Thread.sleep(forTimeInterval:0.07)
        let hidden=c.isVisible==false
        for _ in 0..<4 {c.validate(now:CACurrentMediaTime(),force:true)}
        c.restore()
        Thread.sleep(forTimeInterval:0.05)
        print("Hidden",hidden,"Restored",c.isVisible==true)
        precondition(hidden && c.isVisible==true)
    }
}
