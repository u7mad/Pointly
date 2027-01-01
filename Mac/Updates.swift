import AppKit
import CoreServices
import CryptoKit

enum UpdateFailure: LocalizedError {
    case release, package, limited, changed, open, network
    var errorDescription: String? {
        switch self {
        case .release: return "GitHub did not return a stable Pointly release. Try again later."
        case .package: return "The Mac installer is missing or incomplete. Try again later."
        case .limited: return "GitHub is limiting requests. Please check again later."
        case .changed: return "The installer failed verification. Download a fresh copy."
        case .open: return "Couldn’t open the disk image. Check the file in Finder."
        case .network: return "Couldn’t reach GitHub. Check your connection and try again."
        }
    }
}

struct PointlyRelease {
    static let page = "https://github.com/u7mad/Pointly/releases"
    static let endpoint = URL(string:"https://api.github.com/repos/u7mad/Pointly/releases/latest")!
    static let filename = "Pointly-macOS.dmg"
    let version: String
    let asset: Asset?

    struct Asset: Decodable {
        let name, state, browser_download_url: String
        let size: Int
        let digest: String?
    }
    private struct Metadata: Decodable {
        let draft, prerelease: Bool
        let tag_name, html_url, published_at: String
        let assets: [Asset]
    }

    static func components(_ version:String) throws -> [Int] {
        let fields = version.split(separator:".", omittingEmptySubsequences:false)
        guard fields.count == 3 else {throw UpdateFailure.release}
        return try fields.map {
            guard let n=Int($0), n >= 0, String(n) == $0 else {throw UpdateFailure.release}
            return n
        }
    }

    // Never use a URL, filename or version supplied by a release without
    // validating it against this specific repository and distribution channel.
    static func parse(_ data:Data, installed:String) throws -> Self {
        guard let info=try? JSONDecoder().decode(Metadata.self,from:data),
              !info.draft, !info.prerelease, !info.published_at.isEmpty, info.tag_name.first == "v",
              info.html_url == "\(page)/tag/\(info.tag_name)" else {throw UpdateFailure.release}
        let version=String(info.tag_name.dropFirst())
        let current=try components(installed), remote=try components(version)
        guard current.lexicographicallyPrecedes(remote) else {return Self(version:version,asset:nil)}
        let matches=info.assets.filter {$0.name == filename}
        guard matches.count==1, let asset=matches.first, asset.state=="uploaded",
              (1...128*1024*1024).contains(asset.size),
              asset.browser_download_url == "\(page)/download/\(info.tag_name)/\(filename)",
              let digest=asset.digest, digest.hasPrefix("sha256:"), digest.utf8.count==71,
              digest.dropFirst(7).utf8.allSatisfy({(48...57).contains($0) || (97...102).contains($0)})
              else {throw UpdateFailure.package}
        return Self(version:version,asset:asset)
    }

    static func latest(installed:String) async throws -> Self {
        var request=URLRequest(url:endpoint)
        request.setValue("application/vnd.github+json",forHTTPHeaderField:"Accept")
        request.setValue("Pointly/\(installed) (macOS)",forHTTPHeaderField:"User-Agent")
        let session=UpdateTransfer.session()
        defer {session.finishTasksAndInvalidate()}
        let (bytes,response)=try await session.bytes(for:request,delegate:UpdateTransfer())
        defer {bytes.task.cancel()}
        guard let http=response as? HTTPURLResponse, http.url==endpoint else {throw UpdateFailure.release}
        if [403,429].contains(http.statusCode) {throw UpdateFailure.limited}
        guard http.statusCode==200 else {throw UpdateFailure.release}
        var json=Data()
        for try await byte in bytes {
            guard json.count < 2*1024*1024 else {throw UpdateFailure.release}
            json.append(byte)
        }
        return try parse(json,installed:installed)
    }
}

private final class UpdateTransfer: NSObject, URLSessionDownloadDelegate {
    let limit:Int64
    init(limit:Int=0) {self.limit=Int64(limit)}
    static func session() -> URLSession {
        let config=URLSessionConfiguration.ephemeral
        config.requestCachePolicy = .reloadIgnoringLocalCacheData
        config.httpCookieStorage=nil
        config.urlCredentialStorage=nil
        config.timeoutIntervalForRequest=25
        config.timeoutIntervalForResource=300
        return URLSession(configuration:config)
    }
    static func allows(_ url:URL?) -> Bool {
        guard let url, url.scheme=="https", url.port==nil, url.user==nil, url.password==nil,
              let host=url.host else {return false}
        return ["release-assets.githubusercontent.com","objects.githubusercontent.com"].contains(host)
    }
    func urlSession(_ session:URLSession, task:URLSessionTask, willPerformHTTPRedirection response:HTTPURLResponse,
                    newRequest request:URLRequest, completionHandler:@escaping (URLRequest?)->Void) {
        completionHandler(limit>0 && Self.allows(request.url) ? request:nil)
    }
    func urlSession(_ session:URLSession, downloadTask:URLSessionDownloadTask, didWriteData bytesWritten:Int64,
                    totalBytesWritten:Int64, totalBytesExpectedToWrite:Int64) {
        if totalBytesWritten>limit || totalBytesExpectedToWrite>limit {downloadTask.cancel()}
    }
    // The asynchronous URLSession API supplies the temporary file to its caller.
    func urlSession(_ session:URLSession, downloadTask:URLSessionDownloadTask, didFinishDownloadingTo location:URL) {}
}

// Disk I/O and verification run outside the main actor, even when the DMG is cached.
actor UpdateStore {
    private let directory:URL
    init(directory:URL?=nil) {
        self.directory=directory ?? FileManager.default.urls(for:.cachesDirectory,in:.userDomainMask)[0]
            .appendingPathComponent("net.a7mad.Pointly/Updates",isDirectory:true)
    }
    private func verified(_ file:URL, for asset:PointlyRelease.Asset) throws {
        let info=try file.resourceValues(forKeys:[.isRegularFileKey,.isSymbolicLinkKey,.fileSizeKey])
        guard info.isRegularFile==true, info.isSymbolicLink != true, info.fileSize==asset.size
            else {throw UpdateFailure.changed}
        let handle=try FileHandle(forReadingFrom:file)
        defer {try? handle.close()}
        var hasher=SHA256(), count=0
        while let block=try handle.read(upToCount:262144), !block.isEmpty {
            try Task.checkCancellation()
            count += block.count
            guard count<=asset.size else {throw UpdateFailure.changed}
            hasher.update(data:block)
        }
        let digest=hasher.finalize().map {String(format:"%02x",$0)}.joined()
        guard count==asset.size, asset.digest=="sha256:"+digest else {throw UpdateFailure.changed}
    }
    private func quarantine(_ path:URL, source:URL) throws {
        var file=path, values=URLResourceValues()
        values.quarantineProperties=[
            kLSQuarantineTypeKey as String:kLSQuarantineTypeWebDownload,
            kLSQuarantineDataURLKey as String:source,
            kLSQuarantineOriginURLKey as String:URL(string:PointlyRelease.page)!
        ]
        try file.setResourceValues(values)
    }
    func cached(_ asset:PointlyRelease.Asset) throws -> URL {
        let file=directory.appendingPathComponent(PointlyRelease.filename)
        try verified(file,for:asset)
        try quarantine(file,source:URL(string:asset.browser_download_url)!)
        return file
    }
    func download(_ asset:PointlyRelease.Asset) async throws -> URL {
        let url=URL(string:asset.browser_download_url)!
        let session=UpdateTransfer.session()
        defer {session.finishTasksAndInvalidate()}
        let (temporary,response)=try await session.download(from:url,delegate:UpdateTransfer(limit:asset.size))
        let fm=FileManager.default
        defer {try? fm.removeItem(at:temporary)}
        guard let http=response as? HTTPURLResponse, http.statusCode==200,
              http.url==url || UpdateTransfer.allows(http.url) else {throw UpdateFailure.package}
        try verified(temporary,for:asset)
        try fm.createDirectory(at:directory,withIntermediateDirectories:true,attributes:[.posixPermissions:0o700])
        let file=directory.appendingPathComponent(PointlyRelease.filename)
        // Only replace the previous Pointly download after verification.
        try quarantine(temporary,source:url)
        try Task.checkCancellation()
        if rename(temporary.path,file.path) != 0 {throw CocoaError(.fileWriteUnknown)}
        return file
    }
}

@MainActor
final class UpdateCenter: ObservableObject {
    static let shared=UpdateCenter()
    static let version=Bundle.main.object(forInfoDictionaryKey:"CFBundleShortVersionString") as? String ?? "1.4.0"
    private let defaults:UserDefaults
    private let store:UpdateStore
    private var timer:Timer?
    private var asset:PointlyRelease.Asset?
    @Published var automatic:Bool {
        didSet {
            defaults.set(automatic,forKey:"updates.check")
            if automatic && !oldValue {check()}
        }
    }
    @Published var downloads:Bool {
        didSet {
            defaults.set(downloads,forKey:"updates.download")
            if downloads && !oldValue && asset != nil && !ready {download()}
        }
    }
    @Published private(set) var lastCheck:Date?
    @Published private(set) var latest:String?
    @Published private(set) var ready=false
    @Published private(set) var activity:String?
    @Published private(set) var problem:String?
    var available:Bool {asset != nil}
    var size:String {ByteCountFormatter.string(fromByteCount:Int64(asset?.size ?? 0),countStyle:.file)}
    var status:String {
        if let activity {return activity}
        if ready {return "Ready to install"}
        if available {return "Update available"}
        if problem != nil {return "Check unsuccessful"}
        return latest==nil ? "Software updates" : "You’re up to date"
    }

    init(defaults:UserDefaults = .standard, store:UpdateStore=UpdateStore()) {
        self.defaults=defaults
        self.store=store
        automatic=defaults.object(forKey:"updates.check") as? Bool ?? true
        downloads=defaults.object(forKey:"updates.download") as? Bool ?? true
        lastCheck=defaults.object(forKey:"updates.lastCheck") as? Date
    }
    func start() {
        guard timer==nil else {return}
        if automatic {check()}
        timer=Timer.scheduledTimer(withTimeInterval:6*3600,repeats:true) { [weak self] _ in
            Task { @MainActor in
                if let self, self.automatic {self.check()}
            }
        }
        timer?.tolerance=60
    }
    private func run(_ title:String, _ operation:@escaping @MainActor () async throws -> Void) {
        guard activity==nil else {return}
        activity=title
        problem=nil
        Task {
            defer {activity=nil}
            do {try await operation()}
            catch let failure as UpdateFailure {problem=failure.localizedDescription}
            catch is URLError {problem=UpdateFailure.network.localizedDescription}
            catch {problem="Couldn’t save the installer. Check free space and permissions."}
        }
    }
    func check() {
        run("Checking GitHub…") { [self] in
            let release=try await PointlyRelease.latest(installed:Self.version)
            latest=release.version
            asset=release.asset
            lastCheck=Date()
            defaults.set(lastCheck,forKey:"updates.lastCheck")
            ready=false
            guard let asset else {return}
            if (try? await store.cached(asset)) != nil {ready=true}
            else if downloads {try await fetch(asset)}
        }
    }
    func download() {
        guard let asset else {return}
        run("Downloading…") { [self] in try await fetch(asset) }
    }
    private func fetch(_ asset:PointlyRelease.Asset) async throws {
        activity="Downloading \(size)…"
        _=try await store.download(asset)
        ready=true
    }
    func open(reveal:Bool=false) {
        guard ready, let asset else {return}
        run("Verifying installer…") { [self] in
            guard let file=try? await store.cached(asset) else {
                ready=false
                throw UpdateFailure.changed
            }
            if reveal {NSWorkspace.shared.activateFileViewerSelecting([file])}
            else if !NSWorkspace.shared.open(file) {throw UpdateFailure.open}
        }
    }
}
