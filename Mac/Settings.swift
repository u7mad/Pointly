import AppKit
import SwiftUI
import UniformTypeIdentifiers

enum PointlyTheme {
    static let inkNS=NSColor(srgbRed:17/255,green:25/255,blue:43/255,alpha:1)
    static let mintNS=NSColor(srgbRed:67/255,green:226/255,blue:197/255,alpha:1)
    static let ink=Color(nsColor:inkNS), mint=Color(nsColor:mintNS)
    static let panel=Color(red:32/255,green:45/255,blue:68/255)
    static let quiet=Color(red:184/255,green:201/255,blue:222/255)
}
struct PrimaryAction:ButtonStyle {
    func makeBody(configuration:Configuration) -> some View {
        configuration.label.font(.system(size:12,weight:.semibold))
            .foregroundStyle(PointlyTheme.ink)
            .padding(.horizontal,13).frame(height:30)
            .background(PointlyTheme.mint.opacity(configuration.isPressed ? 0.78:1),in:RoundedRectangle(cornerRadius:9))
            .contentShape(Rectangle())
    }
}

struct SizePicker: View {
    @Binding var size: Double
    var compact = false
    var body: some View {
        if compact {
            VStack(spacing:1) {
                slider
                HStack { end(false); Spacer(); end(true) }
            }
        } else {
            HStack(spacing:5) { end(false); slider.frame(width:166); end(true) }
        }
    }
    var slider: some View {
        Slider(value:$size,in:0...1,step:0.25).accessibilityLabel("Size")
            .accessibilityValue("\(Int(size*4)+1) of 5")
    }
    func end(_ high: Bool) -> some View {
        Button(high ? "In your face" : "Shy finger") {size=high ? 1:0}
            .buttonStyle(.plain).foregroundStyle(.secondary).font(.system(size:10))
    }
}
struct ColorPickerRow: View {
    @Binding var light: Bool
    var body: some View {
        Picker("Color",selection:$light) {
            Text("Dark").tag(false)
            Text("Light").tag(true)
        }.pickerStyle(.segmented).labelsHidden().frame(width:110)
    }
}
struct Row<Content: View>: View {
    let title: String, hint: String?
    let content: Content
    init(_ title: String,_ hint: String?=nil,@ViewBuilder content: ()->Content){
        self.title=title; self.hint=hint; self.content=content()
    }
    var body: some View {
        HStack(spacing:16) {
            VStack(alignment:.leading,spacing:3) {
                Text(title)
                if let hint {
                    Text(hint).font(.system(size:12)).foregroundStyle(.secondary).fixedSize(horizontal:false,vertical:true)
                }
            }
            Spacer(minLength:0)
            content
        }.frame(minHeight:44).padding(.vertical,hint==nil ? 0:9)
    }
}
struct GroupRows<Content: View>: View {
    let title: String
    let content: Content
    init(_ title: String="", @ViewBuilder content: ()->Content) {
        self.title=title; self.content=content()
    }
    var body: some View {
        VStack(alignment:.leading,spacing:10) {
            if !title.isEmpty { Text(title).fontWeight(.semibold).padding(.leading,4) }
            VStack(alignment:.leading,spacing:0) { content }
                .padding(.horizontal,14).frame(maxWidth:.infinity)
                .background(PointlyTheme.panel,in:RoundedRectangle(cornerRadius:14))
        }
    }
}

@MainActor
struct Settings: View {
    @ObservedObject var updates=UpdateCenter.shared
    @ObservedObject var state: State
    let tabs = ["General","Sound","Shortcuts","License","About","Updates"]
    let icons = ["slider.horizontal.3","speaker.wave.2","command","key","info.circle","arrow.triangle.2.circlepath"]
    func tabButton(_ i:Int) -> some View {
        Button {
            state.edit?(nil)
            state.tab=i
        } label: {
            HStack(spacing:10) {
                Image(systemName:icons[i]).font(.system(size:14,weight:.medium))
                    .frame(width:20,height:22)
                Text(tabs[i]).font(.system(size:13,weight:state.tab==i ? .semibold:.regular))
                Spacer(minLength:1)
                if i==5 && updates.available {
                    Circle().fill(PointlyTheme.mint).frame(width:7,height:7)
                        .accessibilityLabel(updates.ready ? "Ready to install":"Update available")
                }
            }.padding(.horizontal,10).frame(height:38).contentShape(Rectangle())
                .foregroundStyle(state.tab==i ? PointlyTheme.mint:PointlyTheme.quiet)
                .background(state.tab==i ? PointlyTheme.mint.opacity(0.13):Color.clear,in:RoundedRectangle(cornerRadius:10))
        }.buttonStyle(.plain)
    }
    var body: some View {
        HStack(spacing:0) {
            VStack(alignment:.leading,spacing:4) {
                HStack(spacing:6) {
                    Image(nsImage:NSApp.applicationIconImage).resizable().frame(width:36,height:36)
                    Text("Pointly").font(.system(size:19,weight:.semibold,design:.rounded))
                }.padding(.leading,4).padding(.bottom,18)
                ForEach(0..<4,id:\.self,content:tabButton)
                tabButton(5)
                Spacer()
                tabButton(4)
                Text("made by a7mad").font(.system(size:11,weight:.medium))
                    .foregroundStyle(PointlyTheme.quiet.opacity(0.85)).padding(.leading,12).padding(.top,5)
            }.padding(.horizontal,11).padding(.top,46).padding(.bottom,18)
                .frame(width:148).background(Color.black.opacity(0.19))
            VStack(alignment:.leading,spacing:0) {
                HStack {
                    Text(tabs[state.tab]).font(.system(size:21,weight:.semibold,design:.rounded))
                    Spacer()
                    if state.tab == 0 || state.tab == 1 {
                        Button {
                            state.action?(.toggle)
                        } label: {
                            Label(state.visible ? "Hide pointer" : "Show pointer",
                                  systemImage:state.visible ? "eye.slash" : "cursorarrow.rays")
                        }.buttonStyle(PrimaryAction())
                        .help(state.p.shortcuts[Command.toggle.rawValue]?.label ?? "Toggle pointer")
                    }
                }.frame(height:62)
                Divider()
                ScrollView {
                    VStack(alignment:.leading,spacing:18) {
                        switch state.tab {
                        case 1: sound
                        case 2: shortcuts
                        case 3: license
                        case 4: about
                        case 5: UpdatesPanel(updates:updates)
                        default: general
                        }
                    }.padding(.vertical,16).padding(.horizontal,2).frame(maxWidth:.infinity,alignment:.leading)
                }.id(state.tab)
            }.padding(.horizontal,20)
        }.background(PointlyTheme.ink).ignoresSafeArea().font(.system(size:13))
        .environment(\.colorScheme,.dark).tint(PointlyTheme.mint).accentColor(PointlyTheme.mint)
        .toggleStyle(.switch)
    }
    private func toggle(_ title:String,_ value:Binding<Bool>,_ subtitle:String?=nil)-> some View {
        Row(title,subtitle) {Toggle(title,isOn:value).labelsHidden().controlSize(.regular)}
    }
    @ViewBuilder var general: some View {
        pointerChooser
        if state.p.style==Command.pngIndex {PNGEditor(state:state)}
        GroupRows(state.p.style==Command.pngIndex ? "" : "Appearance") {
            if state.p.style != Command.pngIndex {
                if state.p.style<Command.swordIndex {
                    toggle("Show stick",$state.p.stick)
                    Divider()
                }
                toggle(Command.styles[state.p.style].tapEffectLabel + " on taps",$state.p.flashes)
                Divider()
                Row("Size") {SizePicker(size:$state.p.size)}
                Divider()
                Row("Color") { ColorPickerRow(light:$state.p.light) }
                Divider()
            }
            Row("Sound profile") {
                profileSelector
                Button("Edit…"){state.tab=1}
            }
        }
        GroupRows("App") {
            toggle("Floating panel",$state.p.floating)
            Divider()
            toggle("Launch at login",Binding(get:{state.login},set:state.toggleLogin))
        }
        if !state.conflicts.isEmpty {
            Button { state.tab=2 } label: {
                Label("Some shortcuts are in use. Review shortcuts",systemImage:"exclamationmark.triangle.fill")
            }.buttonStyle(.link)
        }
    }
    var pointerChooser: some View {
        VStack(alignment:.leading,spacing:10) {
            HStack {
                Text("Pointer").fontWeight(.semibold)
                Spacer()
                Text(Command.styles[state.p.style].name).foregroundStyle(PointlyTheme.mint)
                if let key=state.p.shortcuts[state.p.style+Command.hand.rawValue] {
                    Text(key.label).font(.system(size:11,weight:.medium)).foregroundStyle(.secondary)
                        .padding(.horizontal,6).padding(.vertical,3).background(.primary.opacity(0.06),in:RoundedRectangle(cornerRadius:5))
                }
            }.padding(.horizontal,4)
            HStack(spacing:6) {
                ForEach(Command.styles.indices,id:\.self) { i in
                    let selected=i==state.p.style
                    Button { state.p.style=i } label: {
                        Image(nsImage:pointerImage(style:i,light:state.p.light,side:33))
                            .frame(maxWidth:.infinity,minHeight:49)
                            .background(selected ? PointlyTheme.mint.opacity(0.15):PointlyTheme.panel,
                                        in:RoundedRectangle(cornerRadius:11))
                            .overlay(RoundedRectangle(cornerRadius:11).stroke(selected ? PointlyTheme.mint:Color.clear,lineWidth:1.5))
                            .contentShape(Rectangle())
                    }.buttonStyle(.plain).help(Command.styles[i].name)
                        .accessibilityLabel(Command.styles[i].name)
                        .accessibilityAddTraits(selected ? .isSelected:[])
                }
            }.padding(1)
        }
    }
    var profileSelector: some View {
        Picker("Profile",selection:$state.p.profileIndex) {
            ForEach(Array(state.p.profiles.enumerated()),id:\.offset) { index,item in
                Text(item.name).tag(index)
            }
        }.labelsHidden().frame(width:192)
    }
    func soundMenu(_ tap:Bool) -> some View {
        let profile=state.p.profile
        let id=tap ? profile.tap:profile.transition
        let path=tap ? profile.tapFile:profile.transitionFile
        let ids=tap ? SoundProfile.tapIDs:SoundProfile.transitionIDs
        let selection=Binding<Int>(get:{id},set:{ value in
            if value == -3 {DispatchQueue.main.async {state.chooseSound(tap:tap)}; return}
            if tap {state.p.profile.tap=value} else {state.p.profile.transition=value}
            state.sound.play(state.p,tap:tap,preview:true)
        })
        return HStack(spacing:8) {
            Picker(tap ? "Tap sound":"Show / hide sound",selection:selection) {
                ForEach(ids,id:\.self) { i in Text(SoundProfile.effects[i] ?? "").tag(i) }
                Divider()
                if !path.isEmpty {Text(URL(fileURLWithPath:path).lastPathComponent).tag(-2)}
                Text("Choose File…").tag(-3)
                Text("Off").tag(-1)
            }.labelsHidden().frame(width:192)
            Button {
                state.sound.play(state.p,tap:tap,preview:true)
            } label:{Image(systemName:"play.fill").frame(width:14)}
                .disabled(id == -1 || profile.volume==0)
                .help(tap ? "Preview tap":"Preview show sound")
                .accessibilityLabel(tap ? "Preview tap":"Preview show sound")
        }
    }
    var sound: some View {
        VStack(alignment:.leading,spacing:18) {
            pointerChooser
            GroupRows("Sound profiles") {
                Row("Profile") {
                    profileSelector
                    Button("Duplicate…") {state.saveProfile(copy:true)}
                    Button {state.removeProfile()} label:{Image(systemName:"trash")}
                        .help("Delete profile").disabled(state.p.profiles.count==1)
                }
                Divider()
                Row("Changes save automatically","Duplicate this profile before trying a different sound.") {
                    Button("Rename…") {state.saveProfile(copy:false)}.help("Name the current profile")
                }
            }
            GroupRows("Sounds") {
                Row("Tap") {soundMenu(true)}
                Divider()
                toggle("Sound on single taps",$state.p.profile.singles,"When off, only quick repeated taps make a sound.")
                Divider()
                Row("Show / hide") {soundMenu(false)}
                Divider()
                Row("Volume") {
                    HStack(spacing:5) {
                        Button("Off"){state.p.profile.volume=0}
                        Slider(value:$state.p.profile.volume,in:0...1,step:0.1,onEditingChanged:{ editing in
                            if !editing {state.sound.play(state.p,tap:true,preview:true)}
                        }).frame(width:230).accessibilityLabel("Volume")
                        Button("Loud"){state.p.profile.volume=1;state.sound.play(state.p,tap:true,preview:true)}
                    }.font(.system(size:10)).foregroundStyle(.secondary).buttonStyle(.plain)
                }
            }
            Text("Choose File imports a copy of your sound. Include system audio when sharing your screen so viewers can hear the taps.")
                .font(.system(size:12)).foregroundStyle(.secondary).lineSpacing(3).padding(.horizontal,4)
        }
    }
    func keyRows(_ commands: ArraySlice<Command>)->some View {
        ForEach(Array(commands),id:\.self) { cmd in
            let i=cmd.rawValue, key=state.p.shortcuts[i]
            let editing = state.editing == cmd, conflict=state.conflicts.contains(cmd)
            if cmd != commands.first {Divider()}
            Row(cmd.name,cmd.detail) {
                ZStack(alignment:.trailing) {
                    Button {
                        state.edit?(editing ? nil : cmd)
                    } label: {
                        Text(editing ? "Press keys…" : key?.label ?? "Record")
                            .font(.system(size:editing || key == nil ? 12:14))
                            .foregroundStyle(conflict ? Color.orange:Color.primary)
                            .frame(width:130,height:25).contentShape(Capsule())
                            .background(state.testing==cmd ? PointlyTheme.mint.opacity(0.25):PointlyTheme.ink,in:Capsule())
                            .overlay(Capsule().stroke(editing ? Color.accentColor:Color.primary.opacity(0.08),lineWidth:1.5))
                    }.buttonStyle(.plain).accessibilityLabel("Change \(cmd.name) shortcut")
                    if key != nil && !editing {
                        Button {
                            state.p.shortcuts[i]=nil
                            state.edit?(nil)
                        } label: {Image(systemName:"xmark.circle.fill").foregroundStyle(.secondary)}
                            .buttonStyle(.plain).padding(.trailing,6).help("Clear \(cmd.name) shortcut")
                    }
                }
            }
        }
    }
    var shortcuts: some View {
        VStack(alignment:.leading,spacing:20) {
            GroupRows("App") { keyRows(Command.allCases.prefix(4)) }
            GroupRows("Pointer style") { keyRows(Command.allCases.dropFirst(4)) }
            Text(state.status.isEmpty ? "Click a shortcut to change it. Press the shortcut to test it." : state.status)
                .font(.system(size:12)).foregroundStyle(.secondary).padding(.horizontal,4)
            HStack {
                Spacer()
                Button("Restore Defaults") {
                    state.p.shortcuts = Preferences().shortcuts
                    state.edit?(nil)
                }
            }
        }
    }
    var license: some View {
        GroupRows("License") {
            Row("Status") {Label("Personal build",systemImage:"checkmark.seal.fill").foregroundColor(.green)}
            Divider()
            Row("Move to another Mac","Copy Pointly.app to your other Mac. No activation key is required.") {
                Button("Show in Finder") {NSWorkspace.shared.activateFileViewerSelecting([Bundle.main.bundleURL])}
            }
        }
    }
    @ViewBuilder var about: some View {
        GroupRows {
            HStack(spacing:14) {
                Image(nsImage:NSApp.applicationIconImage).resizable().frame(width:54,height:54)
                VStack(alignment:.leading,spacing:4) {
                    Text("Pointly").font(.system(size:17,weight:.semibold))
                    Text("Version \(version)").foregroundStyle(.secondary)
                    Text(verbatim:"Made by A7MAD · @U7MADX").font(.system(size:13,weight:.medium)).textSelection(.enabled)
                }
                Spacer()
            }.padding(.vertical,14)
            Divider()
            HStack(spacing:16) {
                VStack(alignment:.leading,spacing:3) {
                    Text("Developer").font(.system(size:12)).foregroundStyle(.secondary)
                    Text(verbatim:"Ahmad (a7mad)").fontWeight(.medium).textSelection(.enabled)
                }
                Spacer()
                Link("GitHub @u7mad",destination:URL(string:"https://github.com/u7mad")!)
                Link("X @u7madx",destination:URL(string:"https://x.com/u7madx")!)
            }.padding(.vertical,12)
        }
        GroupRows {
            Row("Updates","Check GitHub for new versions of Pointly.") {
                Button("Update Settings…") {state.tab=5}
            }
            Divider()
            Row("Compare versions","Choose another copy of Pointly on this Mac.") {
                Button("Check Local Build…",action:compare)
            }
            Divider()
            Row("Feedback","Copy version details to include in a bug report.") {
                Button(state.copied ? "Copied" : "Copy App Information") {
                    let pb=NSPasteboard.general
                    pb.clearContents()
                    pb.setString("Pointly \(version) • macOS \(ProcessInfo.processInfo.operatingSystemVersionString)",forType:.string)
                    state.copied=true
                    DispatchQueue.main.asyncAfter(deadline:.now()+2) {state.copied=false}
                }
            }
        }
    }
    var version:String { UpdateCenter.version }
    func compare() {
        let dialog=NSOpenPanel()
        dialog.allowedContentTypes=[.applicationBundle]
        dialog.prompt="Compare"
        guard dialog.runModal() == .OK,let url=dialog.url else {return}
        guard let b=Bundle(url:url),b.bundleIdentifier==Bundle.main.bundleIdentifier,
              let other=b.object(forInfoDictionaryKey:"CFBundleShortVersionString") as? String else {
            state.report("Choose Pointly.app","This application has a different identifier.");return
        }
        let newer=other.compare(version,options:.numeric) == .orderedDescending
        state.report(newer ? "Newer version available":"No newer version selected","Running \(version) • Selected \(other)")
    }
}

private struct UpdatesPanel: View {
    @ObservedObject var updates:UpdateCenter

    private var caption:String {
        if updates.ready {return "Open the disk image, quit Pointly and drag it to Applications."}
        if updates.available {return "Universal Mac installer  ·  \(updates.size)"}
        if let latest=updates.latest {return "Latest stable version on GitHub  ·  \(latest)"}
        return "Get stable releases directly from GitHub."
    }

    var body:some View {
        VStack(alignment:.leading, spacing:18) {
            VStack(alignment:.leading,spacing:15) {
                HStack(spacing:14) {
                    Image(nsImage:NSApp.applicationIconImage)
                        .resizable().frame(width:62,height:62)
                    VStack(alignment:.leading,spacing:4) {
                        Text("Pointly \(UpdateCenter.version)  ·  macOS")
                            .font(.system(size:12,weight:.medium)).foregroundStyle(PointlyTheme.quiet)
                        Text(updates.status).font(.system(size:19,weight:.semibold,design:.rounded))
                        if updates.available, let version=updates.latest {
                            Text("Version \(version)").foregroundStyle(PointlyTheme.mint)
                        }
                    }
                    Spacer()
                    if updates.activity != nil {
                        ProgressView().controlSize(.small)
                    } else if updates.problem==nil && updates.latest != nil {
                        Image(systemName:updates.available && !updates.ready ? "arrow.down.circle.fill":"checkmark.circle.fill")
                            .font(.system(size:24)).foregroundStyle(PointlyTheme.mint)
                    }
                }
                if let problem=updates.problem {
                    Label(problem,systemImage:"exclamationmark.triangle").foregroundStyle(.orange)
                        .fixedSize(horizontal:false,vertical:true)
                } else {
                    Text(caption).foregroundStyle(PointlyTheme.quiet).fixedSize(horizontal:false,vertical:true)
                }
                HStack(spacing:12) {
                    if updates.ready {
                        Button("Open installer") {updates.open()}.buttonStyle(PrimaryAction())
                        Button("Show in Finder") {updates.open(reveal:true)}
                    } else if updates.available {
                        Button("Download",action:updates.download).buttonStyle(PrimaryAction())
                    }
                    if updates.available {
                        Spacer()
                        Button("Check now",action:updates.check)
                    } else {
                        Button("Check now",action:updates.check).buttonStyle(PrimaryAction())
                    }
                }.disabled(updates.activity != nil)
            }
            .padding(18).frame(maxWidth:.infinity,alignment:.leading)
            .background(LinearGradient(colors:[PointlyTheme.mint.opacity(0.12),PointlyTheme.panel],
                                        startPoint:.topLeading,endPoint:.bottomTrailing),in:RoundedRectangle(cornerRadius:16))
            .overlay(RoundedRectangle(cornerRadius:16).stroke(PointlyTheme.mint.opacity(0.15)))
            GroupRows("Automatic updates") {
                Row("Check for updates","At launch and every six hours while Pointly is running.") {
                    Toggle("Check for updates",isOn:$updates.automatic).labelsHidden()
                }
                Divider()
                Row("Download new versions","Save the verified installer. You decide when to install it.") {
                    Toggle("Download new versions",isOn:$updates.downloads).labelsHidden()
                }
            }
            HStack {
                if let date=updates.lastCheck {
                    Text("Last checked \(date.formatted(date:.abbreviated,time:.shortened))")
                } else {
                    Text("No completed checks yet")
                }
                Spacer()
                Link(destination:URL(string:PointlyRelease.page)!) {
                    Label("GitHub releases",systemImage:"arrow.up.right.square")
                }
            }.font(.system(size:12)).foregroundStyle(PointlyTheme.quiet).padding(.horizontal,4)
        }
    }
}
