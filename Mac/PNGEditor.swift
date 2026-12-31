import SwiftUI
import UniformTypeIdentifiers

// Provide a precision cursor just over the editor. The large pointer on the
// desktop must not cover the artwork while the user is positioning its tip.
struct EditorCursor:NSViewRepresentable {
    let state:State
    final class Crosshair:NSView {
        override func resetCursorRects() {addCursorRect(visibleRect,cursor:.crosshair)}
        override func hitTest(_ point:NSPoint) -> NSView? {nil}
    }
    func makeNSView(context:Context)->Crosshair {
        let view=Crosshair()
        state.editorView=view
        return view
    }
    func updateNSView(_ view:Crosshair,context:Context) {}
}

private struct HotspotEditor: View {
    @ObservedObject var state:State
    let image:CGImage
    var body: some View {
        GeometryReader { geometry in
            let png=state.p.png
            let layout=PNGLayout(image:image,bounds:geometry.size,settings:png)
            let marker=layout.display(x:png.hotX,y:png.hotY)
            ZStack(alignment:.topLeading) {
                Canvas { context,size in
                    var squares=Path()
                    for y in 0...Int(size.height/12) {
                        for x in stride(from:y%2,through:Int(size.width/12),by:2) {
                            squares.addRect(CGRect(x:x*12,y:y*12,width:12,height:12))
                        }
                    }
                    context.fill(squares,with:.color(.white.opacity(0.065)))
                }
                Image(decorative:image,scale:1)
                    .resizable().interpolation(.high)
                    .frame(width:layout.imageSize.width,height:layout.imageSize.height)
                    .scaleEffect(x:layout.flip,y:1)
                    .rotationEffect(.degrees(png.rotation))
                    .opacity(png.opacity)
                    .position(layout.center)
                ZStack {
                    Circle().stroke(.black.opacity(0.75),lineWidth:4).frame(width:17,height:17)
                    Circle().stroke(PointlyTheme.mint,lineWidth:2).frame(width:17,height:17)
                    Circle().fill(PointlyTheme.mint).frame(width:5,height:5)
                        .overlay(Circle().stroke(.black,lineWidth:1))
                }.position(marker)
            }
            .background(PointlyTheme.ink)
            .clipShape(RoundedRectangle(cornerRadius:10))
            .overlay(RoundedRectangle(cornerRadius:10).stroke(.white.opacity(0.12)))
            .contentShape(Rectangle())
            .overlay(EditorCursor(state:state).allowsHitTesting(false))
            .gesture(DragGesture(minimumDistance:0,coordinateSpace:.local).onChanged { drag in
                let target=layout.source(drag.location)
                var next=state.p.png
                next.hotX=target.x
                next.hotY=target.y
                state.p.png=next
            })
            .help("Click or drag to move the click point")
        }
    }
}

struct PNGEditor:View {
    @ObservedObject var state:State
    private var png: PNGSettings {state.p.png}
    private var reset:some View {
        Button {
            state.p.png=PNGSettings(name:png.name)
        } label:{
            Label("Reset adjustments",systemImage:"arrow.counterclockwise")
        }.buttonStyle(.plain).font(.system(size:12,weight:.medium))
            .foregroundStyle(PointlyTheme.mint).disabled(png==PNGSettings(name:png.name))
    }
    var body:some View {
        VStack(alignment:.leading,spacing:10) {
            HStack {
                Text("Custom PNG").fontWeight(.semibold)
                Spacer()
                if state.artwork != nil {reset}
            }.padding(.horizontal,4)
            VStack(spacing:12) {
                if let image=state.artwork {
                    HStack(spacing:16) {
                        HotspotEditor(state:state,image:image)
                            .frame(maxWidth:.infinity).frame(height:156)
                        fileDetails.frame(width:198,alignment:.leading)
                    }
                    Divider()
                    VStack(spacing:6) {
                        adjustment("Size",$state.p.png.size,24...320,1,"\(Int(png.size)) pt")
                        adjustment("Opacity",$state.p.png.opacity,0.2...1,0.01,"\(Int((png.opacity*100).rounded()))%")
                        adjustment("Rotation",$state.p.png.rotation,-180...180,1,"\(Int(png.rotation))°")
                    }
                    Divider()
                    HStack {
                        Toggle("Mirror",isOn:$state.p.png.mirror).help("Flip horizontally")
                        Spacer()
                        Toggle("Press animation",isOn:$state.p.png.press)
                        Spacer()
                        Toggle("Click ring",isOn:$state.p.png.ring)
                    }.controlSize(.small)
                } else {
                    empty
                }
            }
            .padding(14)
            .background(PointlyTheme.panel,in:RoundedRectangle(cornerRadius:15))
            .overlay {
                if state.dropTarget {
                    RoundedRectangle(cornerRadius:15)
                        .fill(PointlyTheme.mint.opacity(0.1))
                        .overlay(RoundedRectangle(cornerRadius:15).stroke(PointlyTheme.mint,lineWidth:2))
                        .allowsHitTesting(false)
                }
            }
            .onDrop(of:[UTType.fileURL],isTargeted:$state.dropTarget,perform:drop)
            .disabled(state.importing)
        }
    }
    private var empty:some View {
        VStack(spacing:9) {
            Image(systemName:"photo.badge.plus")
                .font(.system(size:29,weight:.medium)).foregroundStyle(PointlyTheme.mint)
            Text(state.dropTarget ? "Release to import" : "Drop a PNG here")
                .font(.system(size:16,weight:.semibold))
            Text(png.name.isEmpty ? "Add an image to replace the mint arrow." :
                    "The saved copy is missing. Choose your PNG again.")
                .font(.system(size:12)).foregroundStyle(PointlyTheme.quiet)
            Button(state.importing ? "Importing…" : "Choose PNG…",action:state.choosePNG)
                .buttonStyle(PrimaryAction()).padding(.top,3)
            Text("Up to 32 MB  ·  8,192 px per side  ·  32 MP")
                .font(.system(size:11)).foregroundStyle(PointlyTheme.quiet)
        }.padding(.vertical,20).frame(maxWidth:.infinity)
            .background(PointlyTheme.ink.opacity(0.6),in:RoundedRectangle(cornerRadius:11))
            .overlay(RoundedRectangle(cornerRadius:11).strokeBorder(PointlyTheme.mint.opacity(0.48),
                                                                        style:StrokeStyle(lineWidth:1,dash:[6,4])))
    }
    private var fileDetails:some View {
        VStack(alignment:.leading,spacing:9) {
            Text(png.name).fontWeight(.medium).lineLimit(1).truncationMode(.middle).help(png.name)
            HStack(spacing:10) {
                Button(state.importing ? "Importing…" : "Replace…",action:state.choosePNG)
                Button("Remove",action:state.removePNG)
                    .help("Remove the local copy and use the mint arrow")
            }
            Text("Drag the marker to set where the pointer clicks.")
                .font(.system(size:12)).foregroundStyle(PointlyTheme.quiet)
                .fixedSize(horizontal:false,vertical:true)
            HStack {
                Text("X \(Int((png.hotX*100).rounded()))%   Y \(Int((png.hotY*100).rounded()))%")
                    .font(.system(size:11,design:.monospaced))
                Spacer()
                Button("Center") {
                    var next=png
                    next.hotX=0.5
                    next.hotY=0.5
                    state.p.png=next
                }.buttonStyle(.plain).foregroundStyle(PointlyTheme.mint).font(.system(size:12,weight:.medium))
            }
        }
    }
    private func adjustment(_ title:String,_ value:Binding<Double>,_ bounds:ClosedRange<Double>,
                            _ step:Double,_ label:String)->some View {
        HStack(spacing:10) {
            Text(title).frame(width:62,alignment:.leading)
            Slider(value:Binding(get:{value.wrappedValue},set:{value.wrappedValue=($0/step).rounded()*step}),in:bounds)
                .accessibilityLabel(title).accessibilityValue(label)
            Text(label).font(.system(size:12,weight:.medium,design:.monospaced))
                .frame(width:64,height:24)
                .background(PointlyTheme.ink.opacity(0.7),in:RoundedRectangle(cornerRadius:7))
        }
    }
    private func drop(_ providers:[NSItemProvider]) -> Bool {
        guard providers.count==1,let item=providers.first,!state.importing else {return false}
        item.loadDataRepresentation(forTypeIdentifier:UTType.fileURL.identifier) { data,_ in
            DispatchQueue.main.async {
                guard let data,let url=URL(dataRepresentation:data,relativeTo:nil),url.isFileURL else {
                    state.report("Couldn’t import PNG","Drop a PNG file from Finder.");return
                }
                state.importPNG(url)
            }
        }
        return true
    }
}
