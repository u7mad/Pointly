import AppKit
import Darwin

/// A single, balanced hide on Pointly's WindowServer connection. A successful
/// CGDisplayHideCursor alone is NOT evidence the cursor is hidden in other apps.
final class SystemCursor {
    private typealias Connection = @convention(c) () -> Int32
    private typealias Property = @convention(c) (Int32,Int32,CFString,CFBoolean) -> Int32
    private typealias Visibility = @convention(c) () -> Int32
    private let connection:Connection?
    private let property:Property?
    private let visibility:Visibility?
    private var connectionID:Int32?
    private var owned = false
    private var wanted = false
    private var nextCheck = 0.0

    init() {
        let handle = dlopen(nil,RTLD_NOW)
        func symbol<T>(_ names:[String],_ type:T.Type) -> T? {
            for name in names {
                if let p=dlsym(handle,name) {return unsafeBitCast(p,to:type)}
            }
            return nil
        }
        // Optional connection property. Scope is this process, never system
        // preferences. Keep the foreground-only API usable on future systems.
        connection=symbol(["CGSMainConnectionID","SLSMainConnectionID","_CGSDefaultConnection"],Connection.self)
        property=symbol(["CGSSetConnectionProperty","SLSSetConnectionProperty"],Property.self)
        visibility=symbol(["CGCursorIsVisible","SLSCursorIsVisible"],Visibility.self)
        if let handle { dlclose(handle) }
    }
    var isVisible: Bool? { visibility.map { $0() != 0 } }
    var active: Bool {wanted}
    func hide() {
        wanted=true
        validate(now:CACurrentMediaTime(),force:true)
    }
    func validate(now:Double,force:Bool=false) {
        guard wanted,force || now>=nextCheck else {return}
        nextCheck=now+0.05
        // A display wake or another app may reassert its own cursor.
        guard force || !owned || isVisible == true else {return}
        if let id=connection?(),id != 0,let put=property,connectionID != id || force {
            if put(id,id,"SetsCursorInBackground" as CFString,kCFBooleanTrue)==0 {connectionID=id}
        }
        if owned && isVisible != true {return}
        if owned {releaseHide()}
        if !owned {owned=CGDisplayHideCursor(CGMainDisplayID()) == .success}
        if isVisible == true {nextCheck=now+0.2}
    }
    private func releaseHide() {
        if owned && CGDisplayShowCursor(CGMainDisplayID()) == .success {owned=false}
    }
    func restore() {
        wanted=false
        releaseHide()
        if !owned, let id=connectionID {
            _=property?(id,id,"SetsCursorInBackground" as CFString,kCFBooleanFalse)
            connectionID=nil
        }
    }
    deinit {restore()}
}

/// Local and global monitors have complementary scopes. Event identity is
/// stable even if delivery on the main thread stalls during window tracking.
struct ClickGate {
    private var lastStamp = -1.0
    private var lastButton = -1
    mutating func take(timestamp:Double,button:Int) -> Bool {
        guard timestamp >= lastStamp else {return false}
        guard button != lastButton || timestamp-lastStamp >= 0.025 else {return false}
        lastStamp=timestamp
        lastButton=button
        return true
    }
}
