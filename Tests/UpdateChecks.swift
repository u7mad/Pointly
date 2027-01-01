import Foundation
import CryptoKit

@main enum CheckUpdates {
    static func fixture(_ tag:String="v1.4.0", name:String=PointlyRelease.filename,
                        state:String="uploaded", draft:Bool=false, preview:Bool=false,
                        source:String=PointlyRelease.page, size:Int=9,
                        digest:String="sha256:"+String(repeating:"f", count:64)) throws -> Data {
        let asset:[String:Any]=["name":name,"size":size,"state":state,"digest":digest,
            "browser_download_url":"\(source)/download/\(tag)/\(name)"]
        let release:[String:Any]=["tag_name":tag,"html_url":"\(PointlyRelease.page)/tag/\(tag)",
                                 "draft":draft,"prerelease":preview,"published_at":"2026-12-31T22:38:00Z",
                                 "assets":[asset]]
        return try JSONSerialization.data(withJSONObject:release)
    }
    static func reject(_ input:Data) {
        precondition((try? PointlyRelease.parse(input,installed:"1.3.0"))==nil)
    }
    @MainActor static func main() async throws {
        let defaultsID="net.a7mad.Pointly.tests.\(UUID().uuidString)"
        let defaults=UserDefaults(suiteName:defaultsID)!
        defer {defaults.removePersistentDomain(forName:defaultsID)}
        let center=UpdateCenter(defaults:defaults)
        precondition(center.automatic && center.downloads)
        center.automatic=false
        center.downloads=false
        let saved=UpdateCenter(defaults:defaults)
        saved.start()
        precondition(!saved.automatic && !saved.downloads && saved.activity==nil)

        let metadata=try fixture()
        for installed in ["1.4.0","1.4.1","1.10.0","2.0.0"] {
            let release=try PointlyRelease.parse(metadata,installed:installed)
            precondition(release.asset==nil)
        }
        let newer=try PointlyRelease.parse(fixture("v1.10.0"),installed:"1.9.99")
        precondition(newer.asset != nil)
        for tag in ["1.4.0","v1.4", "v1.04.0","v1.4.0-beta","v2.-1.0","v2.0.0/../fake","v2.0.0.2"] {
            reject(try fixture(tag))
        }
        reject(try fixture(draft:true))
        reject(try fixture(preview:true))
        reject(try fixture(name:"Pointly-Setup-x64.exe"))
        reject(try fixture(state:"uploading"))
        reject(try fixture(source:"https://github.com/other/Pointly/releases"))
        reject(try fixture(size:128*1024*1024+1))
        reject(try fixture(size:0))
        reject(try fixture(digest:"sha256:"+String(repeating:"g",count:64)))
        reject(Data("{}".utf8))

        let dir=FileManager.default.temporaryDirectory.appendingPathComponent(UUID().uuidString)
        try FileManager.default.createDirectory(at:dir,withIntermediateDirectories:false)
        defer {try? FileManager.default.removeItem(at:dir)}
        let store=UpdateStore(directory:dir)
        let file=dir.appendingPathComponent(PointlyRelease.filename)
        let bytes=Data("test file".utf8)
        let digest="sha256:"+SHA256.hash(data:bytes).map{String(format:"%02x",$0)}.joined()
        let package=try PointlyRelease.parse(fixture(digest:digest),installed:"1.3.0").asset!
        try bytes.write(to:file)
        _=try await store.cached(package)
        let marked=try file.resourceValues(forKeys:[.quarantinePropertiesKey]).quarantineProperties
        precondition(marked != nil)
        try Data("bad bytes".utf8).write(to:file)
        let corrupt=try? await store.cached(package)
        precondition(corrupt==nil)
        try FileManager.default.removeItem(at:file)
        let sibling=dir.appendingPathComponent("another.dmg")
        try bytes.write(to:sibling)
        try FileManager.default.createSymbolicLink(at:file,withDestinationURL:sibling)
        let link=try? await store.cached(package)
        precondition(link==nil)
        try FileManager.default.removeItem(at:file)
        print("Updates: preferences, stable version order, asset selection, integrity, quarantine and symlink checks passed.")
        if ProcessInfo.processInfo.environment["TEST_GITHUB"]=="1" {
            let release=try await PointlyRelease.latest(installed:"0.0.0")
            let path=try await store.download(release.asset!)
            let cached=try await store.cached(release.asset!)
            precondition(path==cached)
            print("Verified GitHub public download for Pointly \(release.version) in temporary storage.")
        }
    }
}
